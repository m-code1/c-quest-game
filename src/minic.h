// A tiny C interpreter for quest answers (minic.c)
#ifndef MINIC_H
#define MINIC_H
typedef enum { RUN_OK, RUN_BAD_CODE, RUN_CRASH, RUN_ENDLESS } RunStatus;
typedef struct {
    RunStatus status;
    char out[320];             // what the program printed
    char msg[200];             // what went wrong, in plain words
    int line, leaks;           // where it went wrong; malloc blocks that were never freed
} RunResult;
// Runs a small C program, or just a few lines of one. input = what the user types for scanf
RunResult run_c(const char *source, const char *input);
#endif
