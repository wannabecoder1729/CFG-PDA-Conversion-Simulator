/* main.c — CFG to PDA Conversion Simulator
 *
 * Entry point for the command-line backend.
 * Reads grammar from stdin (or a file), converts to PDA,
 * then simulates each input string the user provides.
 *
 * Compile:
 *   gcc -Wall -Wextra -o cfg_pda_sim \
 *       main.c cfg_parser.c pda_converter.c simulator.c stack.c utils.c
 *
 * Run:
 *   ./cfg_pda_sim
 */

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "cfg_parser.h"
#include "pda_converter.h"
#include "simulator.h"
#include "stack.h"
#include "utils.h"

#define MAX_GRAMMAR_LEN  2048
#define MAX_INPUT_LEN    256

static void runInteractive(void);
static void runTestCase(void);

int main(int argc, char *argv[]) {
    util_printBanner();

    if (argc > 1 && strcmp(argv[1], "--test") == 0) {
        runTestCase();
    } else {
        runInteractive();
    }
    return 0;
}

/* ── Interactive mode ── */
static void runInteractive(void) {
    CFG cfg;
    PDA pda;
    SimResult result;

    char grammarBuf[MAX_GRAMMAR_LEN];
    char startSym[8];
    char inputStr[MAX_INPUT_LEN];

    printf("Enter CFG productions (press ENTER on a blank line when done):\n");
    printf("Format: S -> 0BB\n        B -> 0S | 1S | 0\n\n");
    util_readMultiline(grammarBuf, sizeof(grammarBuf));

    printf("Enter start symbol: ");
    if (!fgets(startSym, sizeof(startSym), stdin)) return;
    util_trim(startSym);

    /* Parse CFG */
    if (!cfg_parse(&cfg, grammarBuf, startSym)) {
        fprintf(stderr, "Failed to parse grammar.\n");
        return;
    }
    cfg_print(&cfg);

    /* Convert to PDA */
    if (!pda_convertFromCFG(&pda, &cfg)) {
        fprintf(stderr, "Failed to convert CFG to PDA.\n");
        return;
    }
    pda_print(&pda);

    /* Simulate strings */
    while (true) {
        printf("Enter input string to simulate (or 'quit' to exit): ");
        if (!fgets(inputStr, sizeof(inputStr), stdin)) break;
        util_trim(inputStr);

        if (strcmp(inputStr, "quit") == 0 || strcmp(inputStr, "q") == 0) break;

        sim_run(&result, &pda, inputStr);
        sim_print(&result);
    }

    printf("\nGoodbye.\n");
}

/* ── Built-in test case ── */
static void runTestCase(void) {
    printf("Running built-in test case:\n");
    printf("Grammar : S -> 0BB\n");
    printf("          B -> 0S | 1S | 0\n");
    printf("Input   : 010100\n");
    printf("Expected: ACCEPTED\n\n");

    const char *grammar =
        "S -> 0BB\n"
        "B -> 0S | 1S | 0\n";

    CFG cfg;
    PDA pda;
    SimResult result;

    if (!cfg_parse(&cfg, grammar, "S")) {
        fprintf(stderr, "Parse failed\n"); return;
    }
    cfg_print(&cfg);

    if (!pda_convertFromCFG(&pda, &cfg)) {
        fprintf(stderr, "Conversion failed\n"); return;
    }
    pda_print(&pda);

    sim_run(&result, &pda, "010100");
    sim_print(&result);

    /* Additional test */
    printf("--- Test 2: input '0' (should REJECT) ---\n");
    sim_run(&result, &pda, "0");
    sim_print(&result);
}
