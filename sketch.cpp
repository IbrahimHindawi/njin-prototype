struct archetype {       struct archetype {       struct archetype {       struct archetype {       
    archetype_info info;     archetype_info info;     archetype_info info;     archetype_info info;
    array<T> component;      array<T> component;      array<T> component;      array<T> component;
    array<T> component;      array<T> component;      array<T> component;      array<T> component;
    array<T> component;      array<T> component;      array<T> component;      array<T> component;
    array<T> component;      array<T> component;      array<T> component;      array<T> component;
    // ...                   // ...                   // ...                   // ...
};                       };                       };                       };

#define archetype_registry_size 1024
void *archetype_registry[archetype_registry_size];
u32 archetype_registry_length = 0;

fn main(i32 argc, c8 *argv[]) -> i32 {
    for (i32 i = 0; i < 16; i++) {
        archetype arch = {
            .archetype_info.bit_pattern = POS | VEL,
            .components = allocate_components(vec3:pos, vec3:vel)
        };
        archetype_allocate(&arch, 1024);
        archetype_initialize(&arch);
        archetype_registry[i] = arch;
        archetype_registry_length += 1;
    }
    while (simulation_is_running) {
        for (i32 i = 0; i < archetype_registry_length; ++i) {
            if (archetype_query_bitfield(POS | VEL)) {
                arch.component.pos[i] = component_update(arch.component[i].pos, arch.component[i].vel);
            }
        }
    }
    return 0;
}
