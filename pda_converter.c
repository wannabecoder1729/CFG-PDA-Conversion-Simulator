/* pda_converter.c — Convert CFG to PDA
 *
 * Standard algorithm (Sipser / Linz):
 *
 *  States: q_start, q, q_accept
 *
 *  1. δ(q_start, ε, $) → (q, S$)       push start symbol + bottom marker
 *  2. For each production A → α:
 *       δ(q, ε, A) → (q, α)
 *  3. For each terminal a:
 *       δ(q, a, a) → (q, ε)
 *  4. δ(q, ε, $) → (q_accept, ε)       accept: stack empty
 */

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "pda_converter.h"

/* ── Internal helpers ── */

static void addState(PDA *pda, const char *name) {
    for (int i = 0; i < pda->stateCount; i++)
        if (strcmp(pda->states[i], name) == 0) return;
    strncpy(pda->states[pda->stateCount++], name, MAX_STATE_LEN - 1);
}

static void addStackSym(PDA *pda, const char *sym) {
    for (int i = 0; i < pda->stackSymCount; i++)
        if (strcmp(pda->stackSymbols[i], sym) == 0) return;
    strncpy(pda->stackSymbols[pda->stackSymCount++], sym, MAX_SYM_LEN - 1);
}

static void addTransition(PDA *pda,
                          const char *from, const char *in, const char *top,
                          const char *to,   const char *push, const char *rule) {
    if (pda->transitionCount >= MAX_TRANSITIONS) {
        fprintf(stderr, "ERROR: Too many transitions (max %d)\n", MAX_TRANSITIONS);
        return;
    }
    Transition *t = &pda->transitions[pda->transitionCount++];
    strncpy(t->fromState,   from,  MAX_STATE_LEN - 1);
    strncpy(t->inputSym,    in,    3);
    strncpy(t->stackTop,    top,   MAX_SYM_LEN - 1);
    strncpy(t->toState,     to,    MAX_STATE_LEN - 1);
    strncpy(t->pushSymbols, push,  MAX_PUSH_LEN - 1);
    strncpy(t->rule,        rule,  127);
}

/* ── Public: convert CFG → PDA ── */

bool pda_convertFromCFG(PDA *pda, const CFG *cfg) {
    memset(pda, 0, sizeof(*pda));

    /* States */
    addState(pda, "q_start");
    addState(pda, "q");
    addState(pda, "q_accept");
    strncpy(pda->initialState, "q_start", MAX_STATE_LEN - 1);
    strncpy(pda->acceptState,  "q_accept", MAX_STATE_LEN - 1);
    strcpy(pda->initialStack, "$");

    /* Stack symbols */
    addStackSym(pda, "$");
    for (int i = 0; i < cfg->nonTerminalCount; i++)
        addStackSym(pda, cfg->nonTerminals[i]);
    for (int i = 0; i < cfg->terminalCount; i++)
        addStackSym(pda, cfg->terminals[i]);

    /* 1. Initialisation transition */
    char initPush[MAX_PUSH_LEN];
    snprintf(initPush, sizeof(initPush), "%s$", cfg->startSymbol);
    char initRule[128];
    snprintf(initRule, sizeof(initRule), "INIT: push %s$ (start symbol + bottom marker)", cfg->startSymbol);
    addTransition(pda, "q_start", "ε", "$", "q", initPush, initRule);

    /* 2. Production transitions: δ(q, ε, A) → (q, α) */
    for (int i = 0; i < cfg->productionCount; i++) {
        const Production *p = &cfg->productions[i];
        const char *push = (strcmp(p->right, "ε") == 0) ? "ε" : p->right;
        char rule[128];
        snprintf(rule, sizeof(rule), "%s → %s", p->left, p->right);
        addTransition(pda, "q", "ε", p->left, "q", push, rule);
    }

    /* 3. Terminal scan transitions: δ(q, a, a) → (q, ε) */
    for (int i = 0; i < cfg->terminalCount; i++) {
        char sym[2] = {cfg->terminals[i][0], '\0'};
        char rule[128];
        snprintf(rule, sizeof(rule), "MATCH: consume '%s', pop '%s'", sym, sym);
        addTransition(pda, "q", sym, sym, "q", "ε", rule);
    }

    /* 4. Accept transition */
    addTransition(pda, "q", "ε", "$", "q_accept", "ε",
                  "ACCEPT: input consumed and stack empty");

    return true;
}

/* ── Print transition table ── */
void pda_print(const PDA *pda) {
    printf("\n=== PDA Transition Table ===\n");
    printf("%-3s  %-10s  %-6s  %-8s  %-10s  %s\n",
           "#", "FROM", "INPUT", "STKTOP", "TO", "PUSH");
    printf("%-3s  %-10s  %-6s  %-8s  %-10s  %s\n",
           "---","----------","------","--------","----------","----");

    for (int i = 0; i < pda->transitionCount; i++) {
        const Transition *t = &pda->transitions[i];
        printf("%-3d  %-10s  %-6s  %-8s  %-10s  %s\n",
               i+1, t->fromState, t->inputSym,
               t->stackTop, t->toState, t->pushSymbols);
    }
    printf("============================\n\n");
}
