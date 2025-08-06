#include "primitives.h"

#define f32_ep 1e-5

#define def_eq_body(T) bool T##_eq(T a, T b) { return a == b; }
def_eq_body(f32);
def_eq_body(f64);
def_eq_body(u8);
def_eq_body(u16);
def_eq_body(u32);
def_eq_body(u64);
def_eq_body(i8);
def_eq_body(i16);
def_eq_body(i32);
def_eq_body(i64);
def_eq_body(usize);

bool f32_ep_eq(f32 x, f32 y) { return fabs(x - y) < f32_ep; }
