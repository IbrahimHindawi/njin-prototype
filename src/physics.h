#include "core.h"
#include "primitives.h"
#include "gamestate.h"

typedef enum Shape Shape;
enum Shape {
    shape_circle,
    shape_box,
    shape_count
};

typedef struct Triangle3 Triangle3;
struct Triangle3 {
    vec3s p0;
    vec3s p1;
    vec3s p2;
};

typedef struct Triangle4 Triangle4;
struct Triangle4 {
    vec4s p0;
    vec4s p1;
    vec4s p2;
};

void collideCircles(GameState *gamestate, i32 entity_a, i32 entity_b);
void collide_circles_single(GameState *gamestate, i32 entity_a, i32 entity_b);
void collideBoxesSystem(GameState *gamestate, i32 entity_a, i32 entity_b);
void collide_circles_boxes_single(GameState *gamestate, i32 entity_a, i32 entity_b);
void collideCirclesSystem(GameState *gamestate_a, i32 entity_a, GameState *gamestate_b, i32 entity_b);
void collide(GameState *gamestate_a, i32 entity_a, GameState *gamestate_b, i32 entity_b);
void collideCircleBoxesSystem(GameState *gamestate_a, i32 entity_a, GameState *gamestate_b, i32 entity_b);

bool isFacing(GameState *gamestate, i32 entity_a, i32 entity_b, f32 range);
bool isInsideRadius(GameState *gamestate, i32 entity_a, i32 entity_b, f32 radius);

Triangle3 buildVisibilityTriangle3(f32 depth, f32 width, f32 height);
Triangle4 buildVisibilityTriangle4(f32 depth, f32 width, f32 height);
Triangle4 buildVisibilityTriangle4FromTriangle3(Triangle3 triangle);
bool isInsideTriangle(GameState *gamestate, i32 entity_a, i32 entity_b, Triangle4 triangle);
