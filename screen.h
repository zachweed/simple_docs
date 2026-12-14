/*
 * Provides header for Screen, as is used by ncurses
*/

#ifndef SCREEN_H
#define SCREEN_H

struct Screen {
  int rows; // establishes the number of rows of the screen
  int cols; // while also providing the number of columns
};

void init_screen(struct Screen *screen);

#endif