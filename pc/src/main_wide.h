/* The tests of the wide view, in the headless program only: main_wide.c */
#ifndef MAIN_WIDE_H
#define MAIN_WIDE_H
extern int wide_test_no_buttons;                /* a camera goes through the level by itself */
int wide_test_no_shot(void);                    /* no pictures of this frame, please */
void wide_test_init(void);
void wide_test_logic(unsigned long logic_frame);        /* a frame's logic is over */
void wide_test_vblank(void);                    /* a picture is complete */
#endif
