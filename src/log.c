#include "log.h"


u64 now, after;

#ifdef LOG
void logInit(Log *log) {
    log->prologue = "\033[";
}
void logClear(Log *log) {
    printf("\r");
    i32 const prologue_len = prologue_len_constant;
    log->clearcodebuffer[0] = log->prologue[0];
    log->clearcodebuffer[1] = log->prologue[1];
    i32 len = itos(log->newlinecount, log->clearcodebuffer + prologue_len);
    log->clearcodebuffer[prologue_len + len] = 'A';
    // printf("newlinecount = %d.\n", log->newlinecount);
    printf("%s", log->clearcodebuffer);
    log->newlinecount = 0;
    log->clearcodebuffer[0] = 0;
}
#else
void logInit(Log *log) {
}
void logClear(Log *log) {
}
#endif

