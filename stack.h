/* stack.h — Stack data structure for PDA simulation */
#ifndef STACK_H
#define STACK_H

#include <stdbool.h>

#define STACK_CAPACITY 512

typedef struct {
    char  array[STACK_CAPACITY];
    int   top;
    int   capacity;
} Stack;

/* Lifecycle */
void  stack_init    (Stack *s);

/* Core operations */
bool  stack_push    (Stack *s, char sym);
char  stack_pop     (Stack *s);
char  stack_peek    (const Stack *s);
bool  stack_isEmpty (const Stack *s);
int   stack_size    (const Stack *s);

/* Utility */
void  stack_display (const Stack *s);
void  stack_copy    (Stack *dst, const Stack *src);
char *stack_snapshot(const Stack *s, char *buf, int bufLen);

#endif /* STACK_H */
