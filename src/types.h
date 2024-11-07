//--------------------------------------------------------------------------------------------------- 
// this needs to be automated somehow for the sake of free gen'd data composition:
//
// struct T { ... };
// struct hkArray_T { T *data; ... }; OR #include <hkArray_T.h>
//
// struct S { hkArray_T t; ... };
//
// seems like it will be order dependent, check out nikki's code gen and maybe compile into separate .c files...
//--------------------------------------------------------------------------------------------------- 
// #pragma once
// #include <cglm/struct.h>
// #include <hkArray_vec3s.h>
// #include <hkArray_versors.h>
// #include <hkArray_f32.h>
// #include <hkArray_i8.h>
// #include <hkArray_u32.h>
// #include <hkArray_i32.h>
// #include <hkArray_mat4s.h>
