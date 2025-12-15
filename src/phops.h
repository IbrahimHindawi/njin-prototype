#include "core.h"
#include "primitives.h"
#include "gops.h"

typedef enum phops_shape phops_shape;
enum phops_shape {
    shape_circle,
    shape_box,
    shape_count
};

typedef struct phops_tri3 phops_tri3;
struct phops_tri3 {
    vec3s p0;
    vec3s p1;
    vec3s p2;
};

typedef struct phops_tri4 phops_tri4;
struct phops_tri4 {
    vec4s p0;
    vec4s p1;
    vec4s p2;
};

void phops_collide_circles(gops_game_component *gamestate, i32 entity_a, i32 entity_b);
void phops_collide_circles_single(gops_game_component *gamestate, i32 entity_a, i32 entity_b);
void phops_collideBoxesSystem(gops_game_component *gamestate, i32 entity_a, i32 entity_b);
void phops_collide_circles_boxes_single(gops_game_component *gamestate, i32 entity_a, i32 entity_b);
void phops_collideCirclesSystem(gops_game_component *gamestate_a, i32 entity_a, gops_game_component *gamestate_b, i32 entity_b);
void phops_collide(gops_game_component *gamestate_a, i32 entity_a, gops_game_component *gamestate_b, i32 entity_b);
void phops_collideCircleBoxesSystem(gops_game_component *gamestate_a, i32 entity_a, gops_game_component *gamestate_b, i32 entity_b);

bool phops_is_facing(gops_game_component *gamestate, i32 entity_a, i32 entity_b, f32 range);
bool phops_is_inside_radius(gops_game_component *gamestate, i32 entity_a, i32 entity_b, f32 radius);

phops_tri3 phops_triangle3_build(f32 depth, f32 width, f32 height);
phops_tri4 phops_triangle4_build(f32 depth, f32 width, f32 height);
phops_tri4 phops_triangle4_build_from_triangle3(phops_tri3 triangle);
bool phops_is_inside_triangle(gops_game_component *gamestate, i32 entity_a, i32 entity_b, phops_tri4 triangle);
