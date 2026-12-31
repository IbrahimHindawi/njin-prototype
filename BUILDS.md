# Build results for every commit

Every commit on `main` was checked out fresh and built on Windows with MSVC 19.51, CMake 3.31 and Ninja.
**335 of 397 commits build.** The steps depend on the date:

- **From December 2024 on:** `scripts\build.bat -mb`, `-mc`, `-b`, then `-c`.
- **Before that:** haikal is part of the njin build. Configure with `cmake -B build -G Ninja`, build the generator with `cmake --build build --target haikal`, run `build\extern\haikal\haikal.exe` from the repo root, then `cmake --build build`.
- **November 2024 (assimp linked from `extern/assimp/lib/Debug`):** first build `extern/assimp` on its own and copy its `.lib` and `.dll` to `extern/assimp/lib/Debug` and `extern/assimp/bin/Debug` under the names the CMakeLists expects.

## Building with Clang

The project started on MSVC and moved to Clang partway through. The results on this page are for MSVC, except in this section, which was tested with Clang 22.

- **The latest commit** builds with the normal steps in the [README](README.md).
- **From `317ff4b` (2026-01-27) on**, every commit builds with Clang, but the older ones need assimp's warnings-as-errors turned off when you configure:

```
scripts\build.bat -mb
scripts\build.bat -mc
extern\haikal\build\haikal.exe
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DASSIMP_WARNINGS_AS_ERRORS=OFF
cmake --build build
```

- **Before `317ff4b`**, use MSVC. Some commits do build with Clang and that flag, but others have code that only MSVC accepts.

## Commits that don't build with MSVC

| Commits | Dates | Why |
|---|---|---|
| 3–5 | 2024-07-31 – 2024-08-01 | work in progress: unresolved external symbol __imp_wglCreateContext referenced in functi |
| 11–16 | 2024-08-03 – 2024-08-05 | work in progress: unresolved external symbol Megabytes referenced in function main |
| 17–22 | 2024-08-08 – 2024-08-17 | a submodule this commit needs (cglm) isn't pinned |
| 23 | 2024-08-17 | work in progress: 'Pi': undeclared identifier |
| 24 | 2024-08-18 | work in progress: '=': left operand must be l-value |
| 25–30 | 2024-08-18 – 2024-08-31 | haikal doesn't generate hkArray.h with the haikal pinned here |
| 85 | 2024-10-19 | work in progress: use of undefined type 'hkArray_versors' |
| 86–88 | 2024-10-20 | haikal doesn't generate hkArray_versors.h with the haikal pinned here |
| 89–93 | 2024-10-20 – 2024-10-24 | the haikal version pinned here doesn't compile |
| 96–108 | 2024-10-28 – 2024-11-02 | the haikal version pinned here doesn't compile |
| 130–131 | 2024-11-07 | doesn't build |
| 182 | 2024-12-05 | work in progress: l-value specifies const object |
| 351 | 2025-12-07 | compiles; needs files that were never committed |
| 359–371 | 2025-12-15 – 2026-01-19 | haikal doesn't generate Array_gops_action_state_payload.h with the haikal pinned here |

Commit numbers count from the first commit (0) along `main`. `git rev-list --first-parent --reverse main` lists them in order.
