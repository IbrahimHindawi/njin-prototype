#define WIN_LEAN_AND_MEAN
#include <windows.h>
#include <core.h>
#include "strops.h"

#define clearcodebuffersize 128
typedef struct Log Log;
struct Log {
    char clearcodebuffer[clearcodebuffersize];
    const char *prologue;
    i32 newlinecount;
};

void logInit(Log *log);
void logClear(Log *log);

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
extern u64 now, after;
#define printTimingStart() now = GetTickCount64();
#define printTimingEnd(message) after = GetTickCount64(); printf("njin::Executed " #message " in: %f seconds.\n", cast(f32, (after - now) / 1000.f));
// logtiming
#define logTimingStart() now = GetTickCount64();
#define logTimingEnd(gamelog, message) after = GetTickCount64(); log(gamelog, "njin::Executed " #message " in: %f seconds.", cast(f32, (after - now) / 1000.f));
#else
// timing
u64 now, after;
#define printTimingStart()
#define printTimingEnd(message)
// logtiming
#define logTimingStart()
#define logTimingEnd(gamelog, message)
#endif
