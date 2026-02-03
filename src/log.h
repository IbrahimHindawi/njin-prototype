#pragma once
#define WIN_LEAN_AND_MEAN
#include <windows.h>
#include <core.h>
#include "strops.h"
#include "njin_globals.h"


#define clearcodebuffersize 128
typedef struct njin_log njin_log;
struct njin_log {
    char clearcodebuffer[clearcodebuffersize];
    const char *prologue;
    i32 newlinecount;
};

void logInit(njin_log *log);
void logClear(njin_log *log);

#define lognln(gamelog) printf("\n"); gamelog->newlinecount += 1
#ifdef LOG
#define log(gamelog, ...) printf(__VA_ARGS__); lognln(gamelog);
#else
#define log(gamelog, ...)
#endif

#define prologue_len_constant 2

// #define LOGTIMING
#ifdef LOGTIMING
// timing
// extern u64 njin_log_now, njin_log_after;
#define printTimingStart() njin_log_now = GetTickCount64();
#define printTimingEnd(message) njin_log_after = GetTickCount64(); printf("njin::Executed " #message " in: %f seconds.\n", cast(f32, (njin_log_after - njin_log_now) / 1000.f));
// logtiming
#define logTimingStart() njin_log_now = GetTickCount64();
#define logTimingEnd(gamelog, message) njin_log_after = GetTickCount64(); log(gamelog, "njin::Executed " #message " in: %f seconds.", cast(f32, (njin_log_after - njin_log_now) / 1000.f));
#else
// timing
// u64 njin_log_now, njin_log_after;
#define printTimingStart()
#define printTimingEnd(message)
// logtiming
#define logTimingStart()
#define logTimingEnd(gamelog, message)
#endif
