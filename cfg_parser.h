/* cfg_parser.h — Context-Free Grammar data structures and parser */
#ifndef CFG_PARSER_H
#define CFG_PARSER_H

#include <stdbool.h>

#define MAX_SYMBOLS    64
#define MAX_PRODUCTIONS 128
#define MAX_RHS_LEN    32
#define MAX_SYM_LEN    8

/* ── Production: A → α ── */
typedef struct {
    char left[MAX_SYM_LEN];          /* Non-terminal LHS (e.g. "S") */
    char right[MAX_RHS_LEN];         /* RHS string (e.g. "0BB"), or "ε" */
} Production;

/* ── Context-Free Grammar ── */
typedef struct {
    char        nonTerminals[MAX_SYMBOLS][MAX_SYM_LEN];
    int         nonTerminalCount;

    char        terminals[MAX_SYMBOLS][MAX_SYM_LEN];
    int         terminalCount;

    char        startSymbol[MAX_SYM_LEN];

    Production  productions[MAX_PRODUCTIONS];
    int         productionCount;
} CFG;

/* ── Public API ── */
bool cfg_parse      (CFG *cfg, const char *rawText, const char *startSym);
void cfg_print      (const CFG *cfg);
bool cfg_hasNT      (const CFG *cfg, const char *sym);
bool cfg_hasTerm    (const CFG *cfg, char c);

#endif /* CFG_PARSER_H */
