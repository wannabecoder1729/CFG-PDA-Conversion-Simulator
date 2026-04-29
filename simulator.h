/* simulator.h — PDA simulation engine */
#ifndef SIMULATOR_H
#define SIMULATOR_H

#include "pda_converter.h"
#include "stack.h"
#include <stdbool.h>

#define MAX_SIM_STEPS   256
#define MAX_INPUT_LEN   128

/* ── Single simulation step record ── */
typedef struct {
    int  stepNum;
    char state         [MAX_STATE_LEN];
    char remainingInput[MAX_INPUT_LEN];
    char stackSnapshot [STACK_CAPACITY];  /* top-first string */
    char ruleApplied   [128];
    int  transitionIdx;                   /* index into pda->transitions, -1 if none */
} SimStep;

/* ── Simulation result ── */
typedef struct {
    bool    accepted;
    SimStep steps[MAX_SIM_STEPS];
    int     stepCount;
    char    errorMsg[256];
} SimResult;

/* ── Public API ── */
void sim_run  (SimResult *result, const PDA *pda, const char *inputStr);
void sim_print(const SimResult *result);

#endif /* SIMULATOR_H */
