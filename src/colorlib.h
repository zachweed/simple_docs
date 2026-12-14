#ifndef COLORLIB_H
#define COLORLIB_H

/* ******************************************************************** *
 * colorlib               *
 *                  *
 *  Functions for displaying colors on a curses screen    *
 *                  *
 *  Curses has a lot of functions for displaying text in various  *
 *  colors.  There is no simple function to put a character with  *
 *  a specified color at a specified location on the screen.  *
 *
 *  To address that need, this library contains a function called *
 *      mvaddch_color(row, col, thechar, fgcolor, bgcolor, bold)  *
 *  to do all the lower-level work to make that happen    *
 *
 *  the color names are plain strings with the values:
 *    "black", "red", "green", "blue",
 *    "yellow", "magenta", "cyan", "white"
 *  The library coverts these strings to the internal codes that
 *  curses uses.
 *
 *  to loop through the colors, the successor function
 *
 *    char *next_color(char *curr_color)
 *
 *  returns the name of the next color after curr_color.
 *  and wraps around at end of list.
 *  if curr_color is not valid, the next_color returns NULL
 *
 *  to check if a color name is valid, call
 *
 *    is_valid_color( char * )
 *
 *  2024-04-16 (c) Bruce Molay
 *
 */


int mvaddch_color(int r, int c, int chr, char *fg, char *bg, char *bold);
char *next_color( char *color );
int is_valid_color( char *str );


#endif