/* pda_converter.h — PDA data structures and CFG→PDA converter */
#ifndef PDA_CONVERTER_H
#define PDA_CONVERTER_H

#include "cfg_parser.h"

#define MAX_TRANSITIONS 256
#define MAX_PUSH_LEN    64
#define MAX_STATE_LEN   16

/* ── Single PDA Transition ── */
typedef struct {
    char fromState  [MAX_STATE_LEN];
    char inputSym   [4];            /* terminal, 'ε', or 'a' */
    char stackTop   [MAX_SYM_LEN];
    char toState    [MAX_STATE_LEN];
    char pushSymbols[MAX_PUSH_LEN]; /* symbols to push (top-first), or "ε" */
    char rule       [128];          /* human-readable rule description */
} Transition;

/* ── Pushdown Automaton ── */
typedef struct {
    char        states[8][MAX_STATE_LEN];
    int         stateCount;

    char        stackSymbols[MAX_SYMBOLS + 2][MAX_SYM_LEN];
    int         stackSymCount;

    Transition  transitions[MAX_TRANSITIONS];
    int         transitionCount;

    char        initialState[MAX_STATE_LEN];
    char        acceptState [MAX_STATE_LEN];
    char        initialStack[MAX_SYM_LEN];  /* '$' = bottom-of-stack marker */
} PDA;

/* ── Public API ── */
bool pda_convertFromCFG(PDA *pda, const CFG *cfg);
void pda_print         (const PDA *pda);

#endif /* PDA_CONVERTER_H */
