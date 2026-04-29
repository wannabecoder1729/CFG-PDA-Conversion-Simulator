/* utils.c — Utility functions for CFG→PDA Simulator */

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>
#include "utils.h"

/* ── String utilities ── */

void util_trim(char *s) {
    int start = 0;
    while (s[start] && isspace((unsigned char)s[start])) start++;
    if (start) memmove(s, s + start, strlen(s) - start + 1);
    int end = (int)strlen(s) - 1;
    while (end >= 0 && isspace((unsigned char)s[end])) s[end--] = '\0';
}

bool util_isUppercase(const char *s) {
    if (!s || !*s) return false;
    return (bool)isupper((unsigned char)*s);
}

bool util_isValidTerminal(char c) {
    return islower((unsigned char)c) || isdigit((unsigned char)c);
}

/* ── Print banner ── */
void util_printBanner(void) {
    printf("\n");
    printf("╔══════════════════════════════════════════════════╗\n");
    printf("║       CFG → PDA Conversion Simulator             ║\n");
    printf("║       Automata Theory — Academic Project         ║\n");
    printf("╚══════════════════════════════════════════════════╝\n\n");
}

/* ── Read multiline input until blank line ── */
void util_readMultiline(char *buf, int maxLen) {
    memset(buf, 0, maxLen);
    int pos = 0;
    char line[256];
    while (fgets(line, sizeof(line), stdin)) {
        if (strcmp(line, "\n") == 0 || strcmp(line, "\r\n") == 0) break;
        int llen = (int)strlen(line);
        if (pos + llen < maxLen - 1) {
            memcpy(buf + pos, line, llen);
            pos += llen;
        }
    }
    buf[pos] = '\0';
}
