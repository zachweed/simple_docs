/* 
 * Source for screen, representing the dimensions of the ncurses window
 */

#include <ncurses.h>
#include "screen.h"

/* init_screen - initializes a window into whiteboard from client
 *   purp: from an initialized screen we build the dimensions of the screen
 *   args: screen - screen being initialized
 *   outp: none
 *   errs: none
 *   rets: nothing
 */
void init_screen(struct Screen *screen) {
  getmaxyx(stdscr, screen->rows, screen->cols); // builds struct with proper dimensions
}
