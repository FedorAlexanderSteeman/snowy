/*
 * input.h - which keys are held down right now.
 */
#ifndef INPUT_H
#define INPUT_H

typedef struct {
    unsigned char left;     /* Left arrow  held? (nonzero = yes) */
    unsigned char right;    /* Right arrow held? */
    unsigned char up;       /* Up arrow held? (jump) */
} Input;

/* The keys as they were when input_update() was last called. Entities read this. */
extern Input input;

/* Scan the keyboard (once per frame, from main) and refresh 'input'. */
void input_update(void);

#endif
