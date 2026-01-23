import argparse
import os
import re
from pathlib import Path

DEFAULT_EXTS = {".c", ".h", ".cpp", ".hpp", ".inl", ".inc"}

def should_skip_dir(dir_path, skip_substrings):
    p = str(dir_path).lower()
    for s in skip_substrings:
        if s in p:
            return True
    return False

def iter_files(root, exts, skip_substrings):
    root = Path(root)
    for dirpath, dirnames, filenames in os.walk(root):
        dpath = Path(dirpath)
        if should_skip_dir(dpath, skip_substrings):
            dirnames[:] = []
            continue
        kept = []
        for dn in dirnames:
            dp = dpath / dn
            if should_skip_dir(dp, skip_substrings):
                continue
            kept.append(dn)
        dirnames[:] = kept
        for fn in filenames:
            p = dpath / fn
            if exts is not None and p.suffix.lower() not in exts:
                continue
            yield p

def compile_token_pattern(old):
    old_esc = re.escape(old)
    return re.compile(rf"(?<![A-Za-z0-9_]){old_esc}(?![A-Za-z0-9_])")

def apply_replacements_in_text(text, replacements):
    total = 0
    for pat, new in replacements:
        text, n = pat.subn(new, text)
        total += n
    return text, total

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("root", nargs="?", default=".", help="Repo root (default: .)")
    ap.add_argument("--dry-run", action="store_true", help="Print changes, do not edit files")
    ap.add_argument("--apply", action="store_true", help="Edit files in place")
    ap.add_argument("--ext", action="append", default=None, help="Extensions to include, e.g. --ext .c --ext .h (default: common C/C++)")
    ap.add_argument("--skip", action="append", default=[".git", "build"], help="Skip directories containing substring (case-insensitive). Default: .git, build")
    args = ap.parse_args()

    if args.apply == args.dry_run:
        print("Pick exactly one: --dry-run or --apply")
        return 2

    exts = None
    if args.ext is None:
        exts = DEFAULT_EXTS
    else:
        exts = {e.lower() if e.startswith(".") else f".{e.lower()}" for e in args.ext}

    rename_pairs = [
        ("Arena", "memops_arena"),
        ("isPowerOfTwo", "memops_is_power_of_two"),
        ("memoryAlignForward", "memops_align_forward"),
        ("arenaInit", "memops_arena_initialize"),
        ("arenaPushZero", "memops_arena_push_zero"),
        ("arenaPush", "memops_arena_push"),
        ("arenaSetPos", "memops_arena_set_pos"),
        ("arenaPop", "memops_arena_pop"),
        ("arenaGetPos", "memops_arena_get_pos"),
        ("arenaClear", "memops_arena_clear"),
        ("arenaRealloc_", "memops_arena_realloc_"),
        ("arenaDestroy", "memops_arena_destroy"),
        ("arenaPrint", "memops_arena_print"),
        ("arenaPushStruct", "memops_arena_push_struct"),
        ("arenaPushArrayZero", "memops_arena_push_array_zero"),
        ("arenaPushArray", "memops_arena_push_array"),
        ("arenaPopArray", "memops_arena_pop_array"),
        ("arenaRealloc", "memops_arena_realloc"),
    ]

    replacements = [(compile_token_pattern(old), new) for old, new in rename_pairs]

    changed_files = 0
    total_repls = 0

    for p in iter_files(args.root, exts, [s.lower() for s in args.skip]):
        try:
            data = p.read_bytes()
        except Exception:
            continue
        try:
            text = data.decode("utf-8")
            encoding = "utf-8"
        except UnicodeDecodeError:
            try:
                text = data.decode("utf-8-sig")
                encoding = "utf-8-sig"
            except UnicodeDecodeError:
                continue

        new_text, n = apply_replacements_in_text(text, replacements)
        if n == 0:
            continue

        changed_files += 1
        total_repls += n

        if args.dry_run:
            print(f"{p}  ({n} replacements)")
            continue

        p.write_text(new_text, encoding=encoding, newline="")
        print(f"updated: {p}  ({n} replacements)")

    print(f"\nfiles changed: {changed_files}")
    print(f"total replacements: {total_repls}")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
