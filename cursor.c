/*
 * Main source for cursor that we use to interact with ncurses screen
*/

#include "cursor.h"

/* cursor_init - initializes a cursor
 *   purp: provides the current cursor location of the user in the client
 *   args: cursor - cursor being initialized
 *   outp: none
 *   errs: none
 *   rets: nothing
 */
void cursor_init(struct Cursor *cursor) {
  cursor->x = 0; // x coordinate is 0
  cursor->y = 0; // y coordinate is also 0
}