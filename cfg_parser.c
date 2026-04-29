/* cfg_parser.c — CFG parser
 *
 * Parses lines of the form:
 *   S -> 0BB
 *   B -> 0S | 1S | 0
 *
 * Terminals: lowercase letters and digits.
 * Non-terminals: uppercase letters.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>
#include "cfg_parser.h"

/* ── Internal helpers ── */

static void trim(char *s) {
    /* Left trim */
    int start = 0;
    while (s[start] && isspace((unsigned char)s[start])) start++;
    if (start) memmove(s, s + start, strlen(s) - start + 1);
    /* Right trim */
    int end = (int)strlen(s) - 1;
    while (end >= 0 && isspace((unsigned char)s[end])) s[end--] = '\0';
}

static bool addNT(CFG *cfg, const char *sym) {
    for (int i = 0; i < cfg->nonTerminalCount; i++)
        if (strcmp(cfg->nonTerminals[i], sym) == 0) return true;
    if (cfg->nonTerminalCount >= MAX_SYMBOLS) return false;
    strncpy(cfg->nonTerminals[cfg->nonTerminalCount++], sym, MAX_SYM_LEN - 1);
    return true;
}

static bool addTerm(CFG *cfg, char c) {
    char sym[2] = {c, '\0'};
    for (int i = 0; i < cfg->terminalCount; i++)
        if (cfg->terminals[i][0] == c) return true;
    if (cfg->terminalCount >= MAX_SYMBOLS) return false;
    strncpy(cfg->terminals[cfg->terminalCount++], sym, MAX_SYM_LEN - 1);
    return true;
}

/* ── Public: parse raw grammar text ── */

bool cfg_parse(CFG *cfg, const char *rawText, const char *startSym) {
    memset(cfg, 0, sizeof(*cfg));
    strncpy(cfg->startSymbol, startSym, MAX_SYM_LEN - 1);

    /* Work on a mutable copy */
    char buf[4096];
    strncpy(buf, rawText, sizeof(buf) - 1);

    char *line = strtok(buf, "\n");
    while (line) {
        trim(line);
        if (strlen(line) == 0) { line = strtok(NULL, "\n"); continue; }

        /* Split at "->" */
        char *arrow = strstr(line, "->");
        if (!arrow) {
            fprintf(stderr, "ERROR: Missing '->' in rule: \"%s\"\n", line);
            return false;
        }

        /* Extract LHS */
        char lhs[MAX_SYM_LEN] = {0};
        int lhsLen = (int)(arrow - line);
        strncpy(lhs, line, (lhsLen < MAX_SYM_LEN - 1) ? lhsLen : MAX_SYM_LEN - 1);
        trim(lhs);

        if (!isupper((unsigned char)lhs[0])) {
            fprintf(stderr, "ERROR: LHS must start with uppercase: \"%s\"\n", lhs);
            return false;
        }
        addNT(cfg, lhs);

        /* Extract RHS — split by '|' */
        char *rhs = arrow + 2;
        char *alt = strtok(rhs, "|");
        while (alt) {
            trim(alt);
            if (cfg->productionCount >= MAX_PRODUCTIONS) {
                fprintf(stderr, "ERROR: Too many productions (max %d)\n", MAX_PRODUCTIONS);
                return false;
            }
            Production *p = &cfg->productions[cfg->productionCount++];
            strncpy(p->left, lhs, MAX_SYM_LEN - 1);

            if (strlen(alt) == 0 || strcmp(alt, "ε") == 0 || strcmp(alt, "eps") == 0) {
                strcpy(p->right, "ε");
            } else {
                strncpy(p->right, alt, MAX_RHS_LEN - 1);
                /* Collect terminals and non-terminals from RHS */
                for (int i = 0; alt[i]; i++) {
                    if (isupper((unsigned char)alt[i])) {
                        char ntSym[2] = {alt[i], '\0'};
                        addNT(cfg, ntSym);
                    } else if (islower((unsigned char)alt[i]) || isdigit((unsigned char)alt[i])) {
                        addTerm(cfg, alt[i]);
                    }
                }
            }
            alt = strtok(NULL, "|");
        }
        line = strtok(NULL, "\n");
    }

    if (!cfg_hasNT(cfg, startSym)) {
        fprintf(stderr, "ERROR: Start symbol '%s' not in grammar\n", startSym);
        return false;
    }
    return true;
}

/* ── Lookup helpers ── */

bool cfg_hasNT(const CFG *cfg, const char *sym) {
    for (int i = 0; i < cfg->nonTerminalCount; i++)
        if (strcmp(cfg->nonTerminals[i], sym) == 0) return true;
    return false;
}

bool cfg_hasTerm(const CFG *cfg, char c) {
    for (int i = 0; i < cfg->terminalCount; i++)
        if (cfg->terminals[i][0] == c) return true;
    return false;
}

/* ── Print ── */
void cfg_print(const CFG *cfg) {
    printf("\n=== Context-Free Grammar ===\n");
    printf("Start Symbol : %s\n", cfg->startSymbol);
    printf("Non-Terminals:");
    for (int i = 0; i < cfg->nonTerminalCount; i++) printf(" %s", cfg->nonTerminals[i]);
    printf("\nTerminals    :");
    for (int i = 0; i < cfg->terminalCount; i++) printf(" %s", cfg->terminals[i]);
    printf("\nProductions  :\n");
    for (int i = 0; i < cfg->productionCount; i++)
        printf("  (%d) %s → %s\n", i+1, cfg->productions[i].left, cfg->productions[i].right);
    printf("============================\n\n");
}
