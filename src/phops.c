#include "phops.h"
#include "sops.h"

void phops_collide_circles(gops_game_component *gamestate, i32 entity_a, i32 entity_b) {
    // collisions
    f32 r0 = gamestate->scales.data[entity_a].x;
    vec4s p0 = gamestate->positions.data[entity_a];

    f32 r1 = gamestate->scales.data[entity_b].x;
    vec4s p1 = gamestate->positions.data[entity_b];

    vec4s p0p1 = glms_vec4_sub(p0, p1);
    f32 dist = glms_vec4_norm(p0p1);
    f32 r0r1 = r0 + r1;

    static_local bool coll = false;
    if (dist < r0r1 && dist != 0.f) {
        coll = true;
        f32 impulse = r0r1 - dist;
        vec4s np0p1 = glms_vec4_normalize(p0p1);
        vec4s impulse_vec = glms_vec4_scale(np0p1, impulse);
        // gamestate->positions.data[entity_a] = glms_vec3_add(gamestate->positions.data[entity_a], impulse_vec);
        gamestate->velocities.data[entity_a] = glms_vec4_add(gamestate->velocities.data[entity_a], impulse_vec);

        impulse_vec = glms_vec4_scale(impulse_vec, -1.f);
        gamestate->velocities.data[entity_b] = glms_vec4_add(gamestate->velocities.data[entity_b], impulse_vec);
        printf("%d, %f\n", coll, dist);
    } else {
        coll = false;
        printf("%d, %f\n", coll, dist);
    }
}

void phops_collide_circles_single(gops_game_component *gamestate, i32 entity_a, i32 entity_b) {
    // collisions
    f32 r0 = gamestate->scales.data[entity_a].x;
    vec4s p0 = gamestate->positions.data[entity_a];

    f32 r1 = gamestate->scales.data[entity_b].x;
    vec4s p1 = gamestate->positions.data[entity_b];

    vec4s p0p1 = glms_vec4_sub(p0, p1);
    f32 dist = glms_vec4_norm(p0p1);
    f32 r0r1 = r0 + r1;

    static_local bool coll = false;
    if (dist < r0r1 && dist != 0.f && entity_a != entity_b) {
        coll = true;
        f32 impulse = r0r1 - dist;
        vec4s np0p1 = glms_vec4_normalize(p0p1);
        vec4s impulse_vec = glms_vec4_scale(np0p1, impulse);
        // update pos vs vel
        // gamestate->velocities.data[entity_a] = glms_vec3_add(gamestate->velocities.data[entity_a], impulse_vec);
        gamestate->positions.data[entity_a] = glms_vec4_add(gamestate->positions.data[entity_a], impulse_vec);

        // push vector
        impulse_vec = glms_vec4_scale(impulse_vec, -1.f);
        impulse_vec = glms_vec4_scale(impulse_vec, gamestate->speeds.data[entity_b]);
        gamestate->positions.data[entity_b] = glms_vec4_add(gamestate->positions.data[entity_b], impulse_vec);
        // printf("%d, %f\n", coll, dist);
    } else {
        coll = false;
        // printf("%d, %f\n", coll, dist);
    }
}

void phops_collideBoxesSystem(gops_game_component *gamestate, i32 entity_a, i32 entity_b) {
    // AABB
}

// a = circle, b = box
void phops_collide_circles_boxes_single(gops_game_component *gamestate, i32 entity_a, i32 entity_b) {
    // printf("CB\n");
    f32 cx = gamestate->positions.data[entity_a].x;
    f32 cy = gamestate->positions.data[entity_a].y;
    f32 testx = cx;
    f32 testy = cy;
    f32 rx = gamestate->positions.data[entity_b].x - gamestate->scales.data[entity_b].x;
    f32 ry = gamestate->positions.data[entity_b].y - gamestate->scales.data[entity_b].y;
    f32 rw = gamestate->scales.data[entity_b].x * 2.f;
    f32 rh = gamestate->scales.data[entity_b].y * 2.f;
    if (cx < rx) {
        testx = rx;
    } else if (cx > rx + rw) {
        testx = rx + rw;
    }
    if (cy < ry) {
        testy = ry;
    } else if (cy > ry + rh) {
        testy = ry + rh;
    }
    f32 distx = cx - testx;
    f32 disty = cy - testy;
    f32 dist = (f32)sqrt((distx * distx) + (disty * disty));
    // printf("dist = %f\n", dist);
    f32 r0r1 = gamestate->scales.data[entity_a].x * .5f + gamestate->scales.data[entity_b].x * .5f;
    // printf("r0r1 = %f\n", r0r1);
    static_local bool bccoll = false;
    if (dist <= gamestate->scales.data[entity_a].x) {
        bccoll = true;
        // f32 impulse = r0r1 - dist + gamestate->speeds.data[entity_a] * .5f;
        f32 impulse = r0r1 - dist;
        vec4s p0p1 = glms_vec4_sub(gamestate->positions.data[entity_a], gamestate->positions.data[entity_b]);
        vec4s np0p1 = glms_vec4_normalize(p0p1);
        // vec4s impulse_vec = glms_vec3_scale(np0p1, impulse);
        // printf("np0p1 = {%f, %f, %f}\n", np0p1.x, np0p1.y, np0p1.z);
        vec4s ortho = {0.f};
        const f32 threshold = .85f;
        if (np0p1.x > threshold) {
            ortho.x = 1.f;
        } else if (np0p1.x < -threshold) {
            ortho.x = -1.f;
        } else if (np0p1.y > threshold) {
            ortho.y = 1.f;
        } else if (np0p1.y < -threshold) {
            ortho.y = -1.f;
        } else {
            ortho.x = np0p1.x;
            ortho.y = np0p1.y;
            ortho.z = np0p1.z;
        }
        // printf("ortho = {%f, %f, %f}\n", ortho.x, ortho.y, ortho.z);
        vec4s impulse_vec = glms_vec4_scale(ortho, impulse);
        // update pos vs vel
        // gamestate->velocities.data[entity_a] = glms_vec3_add(gamestate->velocities.data[entity_a], impulse_vec);
        gamestate->positions.data[entity_a] = glms_vec4_add(gamestate->positions.data[entity_a], impulse_vec);
        // printf("bccoll = %d\n", bccoll);
    } else {
        bccoll = false;
        // printf("bccoll = %d\n", bccoll);
    }
}

void phops_collideCirclesSystem(gops_game_component *gamestate_a, i32 entity_a, gops_game_component *gamestate_b, i32 entity_b) {
    // collisions
    // component0
    f32 r0 = gamestate_a->scales.data[entity_a].x;
    vec4s p0 = gamestate_a->positions.data[entity_a];

    // component1
    f32 r1 = gamestate_b->scales.data[entity_b].x;
    vec4s p1 = gamestate_b->positions.data[entity_b];

    vec4s p0p1 = glms_vec4_sub(p0, p1);
    f32 dist = glms_vec4_norm(p0p1);
    f32 r0r1 = r0 + r1;

    static_local bool coll = false;
    // if (dist < r0r1 && dist != 0.f && entity_a != entity_b) {
    if (dist < r0r1 && dist != 0.f) {
        coll = true;
        f32 impulse = r0r1 - dist;
        vec4s np0p1 = glms_vec4_normalize(p0p1);
        // f32 speed = glms_vec3_norm(gamestate_b->velocities.data[entity_b]);
        // vec4s impulse_vec = glms_vec3_scale(np0p1, impulse * speed);
        vec4s impulse_vec = glms_vec4_scale(np0p1, impulse);
        // update pos vs vel
        // gamestate->velocities.data[entity_a] = glms_vec3_add(gamestate->velocities.data[entity_a], impulse_vec);
        gamestate_a->positions.data[entity_a] = glms_vec4_add(gamestate_a->positions.data[entity_a], impulse_vec);
        // note(ibrahim): one way of stopping the pushing is to mult by speed which should be set to zero during execution of action
        // gamestate_a->positions.data[entity_a] = glms_vec3_add(gamestate_a->positions.data[entity_a], glms_vec3_scale(impulse_vec, gamestate_a->speeds.data[entity_a]));

        // push vector
        // impulse_vec = glms_vec3_scale(impulse_vec, -1.f);
        // impulse_vec = glms_vec3_scale(impulse_vec, gamestate_b->speeds.data[entity_b]);
        // gamestate_b->positions.data[entity_b] = glms_vec3_add(gamestate_b->positions.data[entity_b], impulse_vec);
        // printf("%d, %f\n", coll, dist);
    } else {
        coll = false;
        // printf("%d, %f\n", coll, dist);
    }
}

void phops_collideCircleBoxesSystem(gops_game_component *gamestate_a, i32 entity_a, gops_game_component *gamestate_b, i32 entity_b) {
    f32 cx = gamestate_a->positions.data[entity_a].x;
    f32 cy = gamestate_a->positions.data[entity_a].z;
    f32 testx = cx;
    f32 testy = cy;
    f32 rx = gamestate_b->positions.data[entity_b].x - gamestate_b->scales.data[entity_b].x;
    f32 ry = gamestate_b->positions.data[entity_b].z - gamestate_b->scales.data[entity_b].z;
    f32 rw = gamestate_b->scales.data[entity_b].x * 2.f;
    f32 rh = gamestate_b->scales.data[entity_b].z * 2.f;
    if (cx < rx) {
        testx = rx;
    } else if (cx > rx + rw) {
        testx = rx + rw;
    }
    if (cy < ry) {
        testy = ry;
    } else if (cy > ry + rh) {
        testy = ry + rh;
    }
    f32 distx = cx - testx;
    f32 disty = cy - testy;
    f32 dist2 = (distx * distx) + (disty * disty);
    f32 radius = gamestate_a->scales.data[entity_a].x;
    f32 radius2 = radius * radius;
    // printf("dist = %f\n", dist);
    f32 r0r1 = gamestate_a->scales.data[entity_a].x * .5f + gamestate_b->scales.data[entity_b].x * .5f;
    // printf("r0r1 = %f\n", r0r1);
    static_local bool bccoll = false;
    // if (dist <= gamestate_a->scales.data[entity_a].x) {
    if (dist2 <= radius2) {
        bccoll = true;
        f32 dist = (f32)sqrt(dist2);
        // f32 impulse = r0r1 - dist + gamestate->speeds.data[entity_a] * .5f;
        // fixed bug, investigate why
        // f32 impulse = r0r1 - dist;
        f32 impulse = radius - dist;
        vec4s p0p1 = glms_vec4_sub(gamestate_a->positions.data[entity_a], gamestate_b->positions.data[entity_b]);
        vec4s np0p1 = glms_vec4_normalize(p0p1);
        // vec4s impulse_vec = glms_vec3_scale(np0p1, impulse);
        // printf("np0p1 = {%f, %f, %f}\n", np0p1.x, np0p1.y, np0p1.z);
        vec4s ortho = (vec4s){0.f};
        const f32 threshold = .85f;
        if (fabsf(np0p1.x) > threshold) {
            // ortho = glms_vec3_ortho(np0p1);
            ortho.x = (np0p1.x > 0.f) ? 1.f : -1.f;
        } else if (fabsf(np0p1.y) > threshold) {
            // ortho = glms_vec3_ortho(np0p1);
            ortho.y = (np0p1.y > 0.f) ? 1.f : -1.f;
        } else {
            ortho.x = np0p1.x;
            ortho.y = np0p1.y;
            ortho.z = np0p1.z;
            // glms_vec3_ortho();
        }
        // if (np0p1.x > threshold) {
        //     ortho.x = 1.f;
        // } else if (np0p1.x < -threshold) {
        //     ortho.x = -1.f;
        // } else if (np0p1.z > threshold) {
        //     ortho.z = 1.f;
        // } else if (np0p1.z < -threshold) {
        //     ortho.z = -1.f;
        // } else {
        //     ortho.x = np0p1.x;
        //     ortho.y = np0p1.y;
        //     ortho.z = np0p1.z;
        // }
        // printf("ortho = {%f, %f, %f}\n", ortho.x, ortho.y, ortho.z);
        ortho = glms_vec4_normalize(ortho);
        vec4s impulse_vec = glms_vec4_scale(ortho, impulse);
        // update pos vs vel
        // gamestate->velocities.data[entity_a] = glms_vec3_add(gamestate->velocities.data[entity_a], impulse_vec);
        gamestate_a->positions.data[entity_a] = glms_vec4_add(gamestate_a->positions.data[entity_a], impulse_vec);
        // printf("bccoll = %d\n", bccoll);
    } else {
        bccoll = false;
        // printf("bccoll = %d\n", bccoll);
    }
}

void phops_collide(gops_game_component *gamestate_a, i32 entity_a, gops_game_component *gamestate_b, i32 entity_b) {
    u32 shape_a = gamestate_a->shapes.data[entity_a];
    u32 shape_b = gamestate_b->shapes.data[entity_b];
    if (shape_a == shape_circle && shape_b == shape_circle) {
        phops_collideCirclesSystem(gamestate_a, entity_a, gamestate_b, entity_b);
    // } else if (shape_a == shape_box && shape_b == shape_box) {
        // collideBoxesSystem(gamestate, entity_a, entity_b);
    } else if (shape_a == shape_circle && shape_b == shape_box) {
        phops_collideCircleBoxesSystem(gamestate_a, entity_a, gamestate_b, entity_b);
    } else if (shape_a == shape_box && shape_b == shape_circle) {
        // phops_collideCircleBoxesSystem(gamestate_b, entity_b, gamestate_a, entity_a);
    }
}

// is a facing b?
bool phops_is_facing(gops_game_component *gamestate, i32 entity_a, i32 entity_b, f32 range) {
    vec4s heropos = gamestate->positions.data[entity_a];
    // log("hero {%f, %f, %f}", heropos.x, heropos.y, heropos.z);
    vec4s enemypos = gamestate->positions.data[entity_b];
    // log("enemy {%f, %f, %f}", enemypos.x, enemypos.y, enemypos.z);
    vec4s hero2enemy = glms_vec4_sub(enemypos, heropos);
    f32 dist = glms_vec4_norm(hero2enemy);
    // printf("distance hero enemy = %f\n", dist);
    vec3s herofacing = {0.f, 0.f, 1.f};
    herofacing = glms_vec3_rotate(herofacing, gamestate->rotations.data[entity_a].y, (vec3s){0.f, 1.f, 0.f});
    // log("herofacing = {%f, %f, %f}", herofacing.x, herofacing.y, herofacing.z);
    f32 dot = glms_dot(glms_vec3_normalize(herofacing), glms_vec3_normalize((vec3s){hero2enemy.x, hero2enemy.y, hero2enemy.z}));
    // log("dot = %f", dot);
    return dist < range && dot > .75f ? true : false;
    // printf("can_attack = %d\n", can_attack);
    // printf("enemy health = %f\n", gamestate->health.data[entity_b]);
}

bool phops_is_inside_radius(gops_game_component *gamestate, i32 entity_a, i32 entity_b, f32 radius) {
    vec4s heropos = gamestate->positions.data[entity_a];
    // log("hero {%f, %f, %f}", heropos.x, heropos.y, heropos.z);
    vec4s enemypos = gamestate->positions.data[entity_b];
    // log("enemy {%f, %f, %f}", enemypos.x, enemypos.y, enemypos.z);
    vec4s hero2enemy = glms_vec4_sub(enemypos, heropos);
    f32 dist = glms_vec4_norm(hero2enemy);
    // printf("distance hero enemy = %f\n", dist);
    // log("herofacing = {%f, %f, %f}", herofacing.x, herofacing.y, herofacing.z);
    return dist < radius ? true : false;
    // printf("can_attack = %d\n", can_attack);
    // printf("enemy health = %f\n", gamestate->health.data[entity_b]);
}

phops_tri3 phops_triangle3_build(f32 depth, f32 width, f32 height) {
    return (phops_tri3) {
        .p1.x = width,
        .p1.y = height,
        .p1.z = depth,
        .p2.x = -width,
        .p2.y = height,
        .p2.z = depth,
    };
}

phops_tri4 phops_triangle4_build(f32 depth, f32 width, f32 height) {
    return (phops_tri4) {
        .p0.w = 1.f,
        .p1.x = width,
        .p1.y = height,
        .p1.z = depth,
        .p1.w = 1.f,
        .p2.x = -width,
        .p2.y = height,
        .p2.z = depth,
        .p2.w = 1.f,
    };
}

phops_tri4 phops_triangle4_build_from_triangle3(phops_tri3 triangle) {
    return (phops_tri4) {
        .p0.x = triangle.p0.x,
        .p0.y = triangle.p0.y,
        .p0.z = triangle.p0.z,
        .p0.w = 1.f,
        .p1.x = triangle.p1.x,
        .p1.y = triangle.p1.y,
        .p1.z = triangle.p1.z,
        .p1.w = 1.f,
        .p2.x = triangle.p2.x,
        .p2.y = triangle.p2.y,
        .p2.z = triangle.p2.z,
        .p2.w = 1.f,
    };
}

// is a facing b?
bool phops_is_inside_triangle(gops_game_component *gamestate, i32 entity_a, i32 entity_b, phops_tri4 triangle) {
    vec4s enemypos = gamestate->positions.data[entity_b];
    vec4s tp0 = triangle.p0;
    vec4s tp1 = triangle.p1;
    vec4s tp2 = triangle.p2;

    f32 areaOrig = fabs((tp1.x-tp0.x) * (tp2.z-tp0.z) - (tp2.x-tp0.x) * (tp1.z-tp0.z));
    f32 area0 = fabs((tp0.x-enemypos.x) * (tp1.z-enemypos.z) - (tp1.x-enemypos.x) * (tp0.z-enemypos.z));
    f32 area1 = fabs((tp1.x-enemypos.x) * (tp2.z-enemypos.z) - (tp2.x-enemypos.x) * (tp1.z-enemypos.z));
    f32 area2 = fabs((tp2.x-enemypos.x) * (tp0.z-enemypos.z) - (tp0.x-enemypos.x) * (tp2.z-enemypos.z));
    f32 areasum = area0 + area1 + area2;
    /*log("[%d]:", entity_b);*/
    /*log("sum = %f", areasum);*/
    /*log("org = %f", areaOrig);*/
    /*log("coll = %d", f32_ep_eq(areasum, areaOrig));*/
    if (f32_ep_eq(areasum, areaOrig)) {
        // log("colliding           ");
        return true;
    } else {
        // log("not colliding       ");
        return false;
    }
}
