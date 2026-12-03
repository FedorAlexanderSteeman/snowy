#ifndef INPUT_H
#define INPUT_H

/* Each returns nonzero while the key is held down. Reads the keyboard matrix directly (PIA0). */
unsigned char input_left(void);    /* Left arrow  */
unsigned char input_right(void);   /* Right arrow */

#endif
