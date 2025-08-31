# njinn
## Resources
Resource load:
- textures -> stb image
- meshes -> h2o
- skelmesh -> assimp
assets are added to enum accessed compiletime arrays
```c
slash_archetype->vaos.data[0] = MeshDataArray[resource_mesh_slash].vao;
slash_archetype->idxcounts.data[0] = MeshDataArray[resource_mesh_slash].indices_count;
slash_archetype->shaders.data[0] = ShaderDataArray[resource_shader_fx_slash];
slash_archetype->textures.data[0] = TexDataArray[resource_tex_slash];
```

## Render Pipeline
- load mesh
- load tex
- load shader
- init
- update matrix
- render

## Entities
Entities are integer indices into arrays.

## Components
Components are arrays of data.
```c
// components
typedef struct State State;
struct State {
    hkArray_mat4s models;
    hkArray_u32 vaos;
    hkArray_u32 idxcounts;
    hkArray_u32 shaderPrograms;
    hkArray_u32 textures;
    hkArray_vec3s positions;
    hkArray_vec3s velocities;
};
```
## Archetypes
Archetypes are collections of components.
```c
// archetypes
typedef struct Archetype Archetype;
struct Archetype {
    EntityData entity_data;
    GameState game_state;
    GfxState gfx_state;
    DebugState dbg_state;
};
```
## Systems
Systems are allocated & initialized on level load but may be initialized indefinitely afterwards.
Systems mutate data along time.

### Initialization:
```c
void alloc() {
    archetype = archetypeAlloc(max_count);
    // or...
    archetype = archetypePopulateFromFile("level_01.bin");
}
void initialize() {
    archetype->state.property.data[handle] = value;
}
```
### Runtime Transformation:
```c
while (game_is_running) {
    inputUpdate();
    // update
    for (i32 i = 0; i < archetype->entity_data.length; i++) {
        archetype->state.property.data[handle] += value;
    }
    // render
    for (i32 i = 0; i < archetype->entity_data.length; i++) {
        rendererUniform(archetype->state.shader.data[handle], "uniform", archetype->state.model.data[handle])
        rendererDraw(archetype->state.render.data[handle]);
    }
    // deinitialize
    archetypeDealloc(archetype);
}
```
