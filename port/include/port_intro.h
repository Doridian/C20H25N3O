/* C20H25N3O: the introduction passed at a button (port/host/intro.c;
   docs/PORT.md, "The introduction").  The game's C calls these under
   TARGET_PC only. */
#ifndef PORT_INTRO_H
#define PORT_INTRO_H

/* whether the player has passed the introduction: its films end, or don't
   begin */
int port_intro_passed(void);
/* new waits for the player's choice of a language (1), or no longer does (0):
   it is shown at its own pace, and a button is only the choice's */
void port_intro_choice(int waits);
/* n2o has drawn a frame: the title is there */
void port_intro_over(void);

#endif /* PORT_INTRO_H */
