#pragma once
#include <core.h>
#include <stdio.h>

// compilation vars
#define FPS 60
// #define VSYNC
// #define LOG
// #define LOGTIMING
// #define COOK
#define DEBUGRENDER

#define fops_buffer_size 1024 * 1024
char fops_buffer[fops_buffer_size];

void platformReadFile(const char *file_path);
#include "strops.h"

#define ropsCheckError_() ropsCheckError(__FILE__, __LINE__)
GLenum ropsCheckError(const char *file, int line);

//---------------------------------------------------------------------------------------------------
// console debug
//---------------------------------------------------------------------------------------------------
#define lognln() printf("\n"); newlinecount += 1

#ifdef LOG
#define log(...) printf(__VA_ARGS__); lognln();
#else
#define log(...)
#endif
// #define logvar(varname) printf(varname, #varname); lognln();

i32 newlinecount = 0;
#define clearcodebuffersize 128
char clearcodebuffer[clearcodebuffersize];
const char *prologue = "\033[";
#define prologue_len_constant 2

#ifdef LOG
void logClear() {
    printf("\r");
    // i32 prologue_len = strlen(prologue);
    i32 const prologue_len = prologue_len_constant;
    // printf("prologue len = %d\n", prologue_len);
    clearcodebuffer[0] = prologue[0];
    clearcodebuffer[1] = prologue[1];
    // memcpy(clearcodebuffer, prologue, prologue_len);
    // i32 len = sprintf(clearcodebuffer + prologue_len, "%d", newlinecount);
    // printf("sprintflen = %d", len);
    // i32 len = itos(newlinecount, intbuffer);
    i32 len = itos(newlinecount, clearcodebuffer + prologue_len);
    // printf("itoslen = %d", len);
    // i32 len = itos(newlinecount, clearcodebuffer + prologue_len);
    // printf("len = %d\n", len);
    // i32 len = itos(clearcodebuffer + prologue_len, "%d", newlinecount);
    clearcodebuffer[prologue_len + len] = 'A';
    // printf("%d\n", newlinecount);
    // printf("%d\n", prologue_len + len + 1);
    printf("%s", clearcodebuffer);
    // printf("\033[3A");  // Move up 3 lines
    newlinecount = 0;
    clearcodebuffer[0] = 0;
    // memset(clearcodebuffer, 0, clearcodebuffersize);
    // printf("\033[u");
    // printf("\033[0J");  // Clear from cursor to end of screen
}
#else
void logClear() {}
#endif

#ifdef LOGTIMING
// timing
u64 now, after;
#define printTimingStart() now = GetTickCount64();
#define printTimingEnd(message) after = GetTickCount64(); printf("njin::Executed " #message " in: %f seconds.\n", cast(f32, (after - now) / 1000.f));
// logtiming
#define logTimingStart() now = GetTickCount64();
#define logTimingEnd(message) after = GetTickCount64(); log("njin::Executed " #message " in: %f seconds.", cast(f32, (after - now) / 1000.f));
#else
// timing
u64 now, after;
#define printTimingStart()
#define printTimingEnd(message)
// logtiming
#define logTimingStart()
#define logTimingEnd(message)
#endif
