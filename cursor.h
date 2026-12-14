/*
 * Header for cursor that we use to interact with ncurses screen
*/

#ifndef CURSOR_H
#define CURSOR_H

struct Cursor {
  int x; // establishes the x coordinate of the cursor
  int y; // and also establishes a y coordinate
};

void cursor_init(struct Cursor *cursor);

#endif