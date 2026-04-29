/* stack.c — Stack implementation for PDA simulation
 *
 * The stack stores single characters (grammar symbols).
 * Top of stack is at array[top]; bottom of stack is array[0].
 */

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "stack.h"

/* ── Initialise stack ── */
void stack_init(Stack *s) {
    s->top      = -1;
    s->capacity = STACK_CAPACITY;
    memset(s->array, 0, sizeof(s->array));
}

/* ── Push a single symbol ── */
bool stack_push(Stack *s, char sym) {
    if (s->top >= s->capacity - 1) {
        fprintf(stderr, "ERROR: Stack overflow (capacity %d)\n", s->capacity);
        return false;
    }
    s->array[++(s->top)] = sym;
    return true;
}

/* ── Pop top symbol; returns '\0' on underflow ── */
char stack_pop(Stack *s) {
    if (s->top < 0) {
        fprintf(stderr, "ERROR: Stack underflow\n");
        return '\0';
    }
    return s->array[(s->top)--];
}

/* ── Peek at top without removing; returns '\0' if empty ── */
char stack_peek(const Stack *s) {
    if (s->top < 0) return '\0';
    return s->array[s->top];
}

bool stack_isEmpty(const Stack *s) { return s->top < 0; }
int  stack_size(const Stack *s)    { return s->top + 1; }

/* ── Display stack contents (top → bottom) ── */
void stack_display(const Stack *s) {
    if (stack_isEmpty(s)) {
        printf("  [ EMPTY ]\n");
        return;
    }
    printf("  TOP\n");
    for (int i = s->top; i >= 0; i--) {
        printf("  | %c |\n", s->array[i]);
    }
    printf("  BOTTOM\n");
}

/* ── Copy src into dst ── */
void stack_copy(Stack *dst, const Stack *src) {
    dst->top      = src->top;
    dst->capacity = src->capacity;
    memcpy(dst->array, src->array, sizeof(src->array));
}

/* ── Produce snapshot string "top..bottom\0", returns buf ── */
char *stack_snapshot(const Stack *s, char *buf, int bufLen) {
    int pos = 0;
    for (int i = s->top; i >= 0 && pos < bufLen - 1; i--) {
        buf[pos++] = s->array[i];
    }
    buf[pos] = '\0';
    return buf;
}
