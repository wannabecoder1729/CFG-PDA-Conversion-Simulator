/* simulator.c — PDA simulation engine
 *
 * Uses iterative deepening DFS to handle nondeterminism.
 * Records the first accepting computation path, or builds
 * a greedy rejection trace if no accepting path exists.
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include "simulator.h"
#include "stack.h"

/* ── Internal search node ── */
#define MAX_NODES   512

typedef struct SearchNode {
    char  state[MAX_STATE_LEN];
    int   inputPos;
    Stack stack;
    /* History of steps taken to reach this node */
    SimStep history[MAX_SIM_STEPS];
    int     historyLen;
} SearchNode;

/* ── Forward declarations ── */
static bool dfs(const PDA *pda, const char *input, int inputLen,
                SearchNode *node, SimResult *result, int depth, int maxDepth);
static void buildRejectionTrace(const PDA *pda, const char *input, SimResult *result);

/* ── Public: run simulation ── */
void sim_run(SimResult *result, const PDA *pda, const char *inputStr) {
    memset(result, 0, sizeof(*result));
    result->accepted  = false;
    result->stepCount = 0;

    int inputLen = (int)strlen(inputStr);

    /* Initialise root search node */
    SearchNode *root = (SearchNode*)calloc(1, sizeof(SearchNode));
    if (!root) {
        snprintf(result->errorMsg, sizeof(result->errorMsg), "Memory allocation failed");
        return;
    }

    strncpy(root->state, pda->initialState, MAX_STATE_LEN - 1);
    root->inputPos   = 0;
    root->historyLen = 0;
    stack_init(&root->stack);
    stack_push(&root->stack, '$'); /* bottom-of-stack marker */

    /* Iterative deepening: try depths 1..MAX_SIM_STEPS */
    bool found = false;
    for (int maxD = 1; maxD <= MAX_SIM_STEPS && !found; maxD++) {
        /* Reset root for each IDDFS iteration */
        strncpy(root->state, pda->initialState, MAX_STATE_LEN - 1);
        root->inputPos   = 0;
        root->historyLen = 0;
        stack_init(&root->stack);
        stack_push(&root->stack, '$');
        found = dfs(pda, inputStr, inputLen, root, result, 0, maxD);
    }

    free(root);

    if (!found) {
        buildRejectionTrace(pda, inputStr, result);
        result->accepted = false;
    }
}

/* ── DFS with depth limit ── */
static bool dfs(const PDA *pda, const char *input, int inputLen,
                SearchNode *node, SimResult *result, int depth, int maxDepth) {

    /* Check acceptance */
    if (strcmp(node->state, pda->acceptState) == 0 && node->inputPos == inputLen) {
        /* Build result from history */
        result->stepCount = node->historyLen;
        memcpy(result->steps, node->history, sizeof(SimStep) * node->historyLen);
        result->accepted  = true;
        return true;
    }

    if (depth >= maxDepth) return false;

    char stackTop = stack_peek(&node->stack);
    if (stackTop == '\0') return false; /* empty stack, not accepted */

    /* Try each applicable transition */
    for (int i = 0; i < pda->transitionCount; i++) {
        const Transition *t = &pda->transitions[i];

        if (strcmp(t->fromState, node->state) != 0) continue;

        /* Input symbol check */
        bool inputOk = (strcmp(t->inputSym, "ε") == 0) ||
                       (node->inputPos < inputLen && input[node->inputPos] == t->inputSym[0]);
        if (!inputOk) continue;

        /* Stack top check */
        if (t->stackTop[0] != stackTop) continue;

        /* Save state before applying transition */
        char savedState[MAX_STATE_LEN];
        int  savedInputPos;
        Stack savedStack;
        strncpy(savedState, node->state, MAX_STATE_LEN - 1);
        savedInputPos = node->inputPos;
        stack_copy(&savedStack, &node->stack);

        /* Build step record */
        SimStep step;
        memset(&step, 0, sizeof(step));
        step.stepNum       = depth + 1;
        step.transitionIdx = i;
        strncpy(step.state, node->state, MAX_STATE_LEN - 1);
        strncpy(step.remainingInput, input + node->inputPos, MAX_INPUT_LEN - 1);
        strncpy(step.ruleApplied, t->rule, 127);
        stack_snapshot(&node->stack, step.stackSnapshot, STACK_CAPACITY);

        /* Apply transition */
        stack_pop(&node->stack);  /* pop stackTop */

        if (strcmp(t->pushSymbols, "ε") != 0 && strlen(t->pushSymbols) > 0) {
            /* Push right-to-left so first char ends up on top */
            int pLen = (int)strlen(t->pushSymbols);
            for (int j = pLen - 1; j >= 0; j--) {
                stack_push(&node->stack, t->pushSymbols[j]);
            }
        }

        if (strcmp(t->inputSym, "ε") != 0) node->inputPos++;
        strncpy(node->state, t->toState, MAX_STATE_LEN - 1);

        /* Record step in history */
        if (node->historyLen < MAX_SIM_STEPS) {
            node->history[node->historyLen++] = step;
        }

        /* Recurse */
        if (dfs(pda, input, inputLen, node, result, depth + 1, maxDepth)) {
            return true;
        }

        /* Backtrack */
        strncpy(node->state, savedState, MAX_STATE_LEN - 1);
        node->inputPos = savedInputPos;
        stack_copy(&node->stack, &savedStack);
        node->historyLen--;
    }

    return false;
}

/* ── Greedy rejection trace for display ── */
static void buildRejectionTrace(const PDA *pda, const char *input, SimResult *result) {
    Stack   stack;
    char    state[MAX_STATE_LEN];
    int     inputPos = 0;
    int     inputLen = (int)strlen(input);

    stack_init(&stack);
    stack_push(&stack, '$');
    strncpy(state, pda->initialState, MAX_STATE_LEN - 1);

    result->stepCount = 0;

    for (int iter = 0; iter < MAX_SIM_STEPS; iter++) {
        char stackTop = stack_peek(&stack);
        if (stackTop == '\0') break;

        bool applied = false;
        for (int i = 0; i < pda->transitionCount; i++) {
            const Transition *t = &pda->transitions[i];
            if (strcmp(t->fromState, state) != 0) continue;

            bool iOk = (strcmp(t->inputSym,"ε")==0) ||
                       (inputPos < inputLen && input[inputPos] == t->inputSym[0]);
            bool sOk = (t->stackTop[0] == stackTop);
            if (!iOk || !sOk) continue;

            SimStep *step = &result->steps[result->stepCount++];
            memset(step, 0, sizeof(*step));
            step->stepNum       = result->stepCount;
            step->transitionIdx = i;
            strncpy(step->state,          state,           MAX_STATE_LEN - 1);
            strncpy(step->remainingInput, input + inputPos, MAX_INPUT_LEN - 1);
            strncpy(step->ruleApplied,    t->rule,          127);
            stack_snapshot(&stack, step->stackSnapshot, STACK_CAPACITY);

            stack_pop(&stack);
            if (strcmp(t->pushSymbols,"ε") != 0) {
                int pLen = (int)strlen(t->pushSymbols);
                for (int j = pLen - 1; j >= 0; j--)
                    stack_push(&stack, t->pushSymbols[j]);
            }
            if (strcmp(t->inputSym,"ε") != 0) inputPos++;
            strncpy(state, t->toState, MAX_STATE_LEN - 1);
            applied = true;
            break;
        }
        if (!applied) break;
    }

    /* Final rejection step */
    if (result->stepCount < MAX_SIM_STEPS) {
        SimStep *last = &result->steps[result->stepCount++];
        memset(last, 0, sizeof(*last));
        last->stepNum = result->stepCount;
        strncpy(last->state,          state,           MAX_STATE_LEN - 1);
        strncpy(last->remainingInput, input + inputPos, MAX_INPUT_LEN - 1);
        strncpy(last->ruleApplied, "NO VALID TRANSITION → STRING REJECTED", 127);
        stack_snapshot(&stack, last->stackSnapshot, STACK_CAPACITY);
        last->transitionIdx = -1;
    }
}

/* ── Print simulation result ── */
void sim_print(const SimResult *result) {
    printf("\n=== Simulation Trace ===\n");
    for (int i = 0; i < result->stepCount; i++) {
        const SimStep *s = &result->steps[i];
        printf("\nStep %d\n", s->stepNum);
        printf("  State          : %s\n",  s->state);
        printf("  Remaining Input: %s\n",  strlen(s->remainingInput) ? s->remainingInput : "(none)");
        printf("  Stack          : %s\n",  strlen(s->stackSnapshot)  ? s->stackSnapshot  : "(empty)");
        printf("  Rule           : %s\n",  s->ruleApplied);
    }
    printf("\n════════════════════════\n");
    if (result->accepted)
        printf("  ✓  STRING ACCEPTED\n");
    else
        printf("  ✗  STRING REJECTED\n");
    printf("════════════════════════\n\n");
}
