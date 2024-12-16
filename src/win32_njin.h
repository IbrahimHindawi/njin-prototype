#pragma once
#include <core.h>

#define fops_buffer_size 1024 * 1024
char fops_buffer[fops_buffer_size];

void platformReadFile(const char *file_path);

// compilation vars
#define FPS 60
// #define VSYNC
// #define LOG

GLenum ropsCheckError(const char *file, int line);
#define ropsCheckError_() ropsCheckError(__FILE__, __LINE__)

//---------------------------------------------------------------------------------------------------
// console debug
//---------------------------------------------------------------------------------------------------
#define clearcodebuffersize 128
#define lognln() printf("\n"); newlinecount += 1

#ifdef LOG
#define log(...) printf(__VA_ARGS__); lognln();
#else
#define log(...)
#endif
#define logvar(varname) printf(varname, #varname); lognln();

i32 newlinecount = 0;
char clearcodebuffer[clearcodebuffersize];
const char *prologue = "\033[";

void logClear() {
    printf("\r");
    i32 prologue_len = strlen(prologue);
    memcpy(clearcodebuffer, prologue, prologue_len);
    i32 len = sprintf(clearcodebuffer + prologue_len, "%d", newlinecount);
    clearcodebuffer[prologue_len + len] = 'A';
    // printf("%d\n", newlinecount);
    // printf("%d\n", prologue_len + len + 1);
    printf("%s", clearcodebuffer);
    // printf("\033[3A");  // Move up 3 lines
    newlinecount = 0;
    memset(clearcodebuffer, 0, clearcodebuffersize);
    // printf("\033[u");
    // printf("\033[0J");  // Clear from cursor to end of screen
}

// timing
u64 now, after;
#define printTimingStart() now = GetTickCount64();
#define printTimingEnd(message) after = GetTickCount64(); printf("njin::Executed " #message " in: %f seconds.\n", cast(f32, (after - now) / 1000.f));
// logtiming
#define logTimingStart() now = GetTickCount64();
#define logTimingEnd(message) after = GetTickCount64(); log("njin::Executed " #message " in: %f seconds.", cast(f32, (after - now) / 1000.f));

