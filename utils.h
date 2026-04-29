/* utils.h — Utility function declarations */
#ifndef UTILS_H
#define UTILS_H

#include <stdbool.h>

void util_trim         (char *s);
bool util_isUppercase  (const char *s);
bool util_isValidTerminal(char c);
void util_printBanner  (void);
void util_readMultiline(char *buf, int maxLen);

#endif /* UTILS_H */
