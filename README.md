# njin-prototype

A prototype 3D game engine in C99, written by hand, for a top-down action roguelike. It was developed from July 2024 to February 2026 as **njin**, which is why the code uses the `njin_` prefix.

> **Work in progress.** This is a prototype I build a game on, not a finished or polished engine. Expect long functions, commented-out experiments and rough edges: the history is kept as it happened, so you can see how it grew.

## What's in it

- **Data-oriented entities.** Archetypes store components as parallel arrays (positions, rotations, scales, bounding radii) and systems walk them in batches.
- **Arenas everywhere.** A permanent and a transient arena own all memory. Containers such as `Array_i32` are generated from templates by [haikal](https://github.com/IbrahimHindawi/haikal), which keeps them type-specific C that debuggers can read.
- **Skeletal animation.** Assimp loads FBX skins and clips, bones are sampled and blended on the CPU, and the bone matrices go to the GPU in a uniform buffer.
- **OpenGL renderer.** Frustum culling, a landscape built from tiles, sprite effects and an immediate-mode GUI from an atlas.
- **Gameplay.** Action states with movement and rotation rules, damage types, and circle and box collision.
- **Two platform layers.** Win32 (`src/win32_njin.c`) and SDL2 (`src/sdl2_njin.c`).

## Build

Windows with the MSVC compiler, CMake 3.28+ and Ninja:

```
git clone --recursive https://github.com/IbrahimHindawi/njin-prototype
cd njin-prototype
scripts\build.bat -mb    :: build haikal, the code generator
scripts\build.bat -mc    :: generate the containers
scripts\build.bat -b     :: configure (Debug); -br for Release
scripts\build.bat -c     :: run haikal, then compile
build\njin.exe           :: run from the repo root
```

`build.bat -cr` runs `build\<folder name>.exe`, so it only works if you clone into a folder named `njin` (`git clone --recursive https://github.com/IbrahimHindawi/njin-prototype njin`).

A fresh recursive clone takes a few minutes (about 170 MB of history plus assimp and cglm). The engine itself compiles in about 15 seconds.

## History

Every commit in the history is kept, so you can check out any point and build it. [BUILDS.md](BUILDS.md) lists the result of building each one.

Some character models and textures in older commits were Mixamo assets. They have been replaced throughout the history by stand-ins with the same file names, skeletons and clip lengths: box figures with simple procedural motion and grey checker textures. The code is unchanged, so those commits still build and load them. The original models were in `resources/G*.fbx`, `resources/D.fbx` and `resources/dancing_vampire.dae`.

The character animations under `assets/Guts` lived outside the repo while they were in use; they have been added to the commits that load them. The `notes/` folder (design notes and reference images) has been removed from the history.

## Licence

The code is under the MIT licence ([LICENSE](LICENSE)). The art made for the engine, the models, animations and textures in `resources/` other than the stand-ins, is under [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/) ([LICENSE-ASSETS](LICENSE-ASSETS)). The libraries in `extern/` and `src/stb_image.h` keep their own licences.
