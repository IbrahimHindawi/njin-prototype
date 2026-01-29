import argparse
import hashlib
import shutil
import sys
from pathlib import Path
import glob

def sha256_file(path: Path, chunk_size: int = 1024 * 1024) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        while True:
            b = f.read(chunk_size)
            if not b:
                break
            h.update(b)
    return h.hexdigest()

def normalize_rel_path(rel: str) -> str:
    rel = rel.strip().replace("\\", "/")
    while rel.startswith("./"):
        rel = rel[2:]
    return rel

def validate_rel_path(rel: str) -> None:
    if not rel:
        raise ValueError("empty path")
    if rel.startswith("/") or rel.startswith(".."):
        raise ValueError(f"must be relative: {rel}")
    if ":/" in rel or ":\\" in rel:
        raise ValueError(f"must not be absolute: {rel}")

def should_copy(src: Path, dst: Path, use_hash: bool) -> bool:
    if not dst.exists():
        return True

    try:
        ss = src.stat()
        ds = dst.stat()
    except OSError:
        return True

    if ss.st_size != ds.st_size:
        return True

    if use_hash:
        return sha256_file(src) != sha256_file(dst)

    return ss.st_mtime > ds.st_mtime + 1e-6

def parse_manifest(path: Path) -> tuple[str, str, list[str]]:
    vault = None
    engine = None
    files: list[str] = []

    with path.open("r", encoding="utf-8") as f:
        for line in f:
            s = line.strip()
            if not s:
                continue
            if s.startswith("#"):
                continue

            if "=" in s:
                k, v = s.split("=", 1)
                k = k.strip()
                v = v.strip().strip('"').strip("'")
                if k == "vault":
                    vault = v
                    continue
                if k == "engine":
                    engine = v
                    continue
                continue

            files.append(s)

    if not vault:
        raise ValueError("missing vault=...")
    if not engine:
        raise ValueError("missing engine=...")
    return vault, engine, files

def expand_glob_rel(vault_root: Path, rel: str) -> list[str]:
    # rel is normalized with forward slashes.
    # Expand only if it contains glob meta.
    if not any(ch in rel for ch in ("*", "?", "[")):
        return [rel]

    pattern = (vault_root / rel).as_posix()
    matches = glob.glob(pattern, recursive=True)

    out: list[str] = []
    for m in matches:
        p = Path(m)
        try:
            r = p.resolve().relative_to(vault_root.resolve())
        except Exception:
            continue
        r = r.as_posix()
        if r:
            out.append(r)

    # Keep deterministic order
    out.sort()
    return out

def build_parser() -> argparse.ArgumentParser:
    ap = argparse.ArgumentParser(
        description="Stage selected resources from vault into engine/resources using a simple manifest."
    )
    ap.add_argument(
        "--manifest",
        help="Path to manifest (vault=..., engine=..., then file lines). Defaults to ./resources.manifest if omitted."
    )
    ap.add_argument("--hash", action="store_true", help="Use sha256 compare instead of size+mtime (slower, safer).")
    ap.add_argument("--dry-run", action="store_true", help="Print actions without copying.")
    return ap

def main(argv: list[str]) -> int:
    ap = build_parser()

    # If user runs with no args, default to ./resources.manifest
    if len(argv) == 0:
        args = ap.parse_args(["--manifest", "resources.manifest"])
    else:
        args = ap.parse_args(argv)
        if not args.manifest:
            args.manifest = "resources.manifest"

    manifest_path = Path(args.manifest).resolve()
    if not manifest_path.exists():
        print(f"ERROR: manifest not found: {manifest_path}", file=sys.stderr)
        return 1

    try:
        vault_str, engine_str, rel_entries = parse_manifest(manifest_path)
    except Exception as e:
        print(f"ERROR: {e}", file=sys.stderr)
        return 1

    if not rel_entries:
        print("ERROR: no files listed in manifest", file=sys.stderr)
        return 1

    vault_root = Path(vault_str).resolve()
    engine_root = Path(engine_str).resolve()

    if not vault_root.exists():
        print(f"ERROR: vault path not found: {vault_root}", file=sys.stderr)
        return 1
    if not engine_root.exists():
        print(f"ERROR: engine path not found: {engine_root}", file=sys.stderr)
        return 1

    # Expand globs into concrete rel paths
    expanded_rel_files: list[str] = []
    for rel in rel_entries:
        rel = normalize_rel_path(rel)
        try:
            validate_rel_path(rel)
        except Exception as e:
            print(f"ERROR: bad path '{rel}': {e}", file=sys.stderr)
            return 1

        matches = expand_glob_rel(vault_root, rel)
        if not matches:
            # keep the original entry for nicer missing reporting
            expanded_rel_files.append(rel)
        else:
            expanded_rel_files.extend(matches)

    # De-dup but keep deterministic order
    expanded_rel_files = sorted(set(expanded_rel_files))

    missing: list[str] = []
    copied = 0
    skipped = 0

    for rel in expanded_rel_files:
        src = vault_root / rel
        dst = engine_root / rel

        if not src.exists():
            missing.append(str(src))
            continue

        if should_copy(src, dst, args.hash):
            if args.dry_run:
                print(f"COPY: {rel}")
            else:
                dst.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(src, dst)
                print(f"COPY: {rel}")
            copied += 1
        else:
            print(f"SKIP: {rel}")
            skipped += 1

    if missing:
        print("\nMISSING FILES:", file=sys.stderr)
        for m in missing:
            print(m, file=sys.stderr)
        return 2

    print(f"\nDone. copied={copied} skipped={skipped} total={len(expanded_rel_files)}")
    return 0

if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
