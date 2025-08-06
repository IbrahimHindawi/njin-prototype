#include "core.h"

#define def_eq_prot(T) bool T##_eq(T a, T b);

def_eq_prot(f32);
def_eq_prot(f64);
def_eq_prot(u8);
def_eq_prot(u16);
def_eq_prot(u32);
def_eq_prot(u64);
def_eq_prot(i8);
def_eq_prot(i16);
def_eq_prot(i32);
def_eq_prot(i64);
def_eq_prot(usize);

bool f32_ep_eq(f32 x, f32 y);
