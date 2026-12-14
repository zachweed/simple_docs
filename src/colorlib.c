/*
 * colorlib.c : color curses library
 *
 *  Displaying colors in curses is a somewhat complicated.
 *  This library provides some (two) easy to use functions.
 *
 *  mvaddch_color(row, col. chr, char *fg, char *bg, char * bold)
 *  char *next_color( char *colorname )      // successor function
 *  int is_valid_color(char *str);     // a boolean function
 *
 */

#include <curses.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include "colorlib.h"

struct color_code {
  char *name;
  int code;
};

typedef struct color_code Color_code;

static void init_color_pairs(Color_code *tab);
static int  get_table_len(Color_code *tab);
static int  get_color_num(char *str, Color_code *tab);
static char*  get_color_name(int num, Color_code *tab);
static int  get_pair_number(char *fgname, char *bgname, Color_code *tab);

static Color_code color_table[] = {
  { "black",  COLOR_BLACK },
  { "red"  ,  COLOR_RED },
  { "green",  COLOR_GREEN },
  { "blue" ,  COLOR_BLUE },
  { "yellow", COLOR_YELLOW },
  { "magenta",  COLOR_MAGENTA },
  { "cyan", COLOR_CYAN },
  { "white",  COLOR_WHITE },
  { NULL,   0 }
};

static  int pairs_initialized = 0;

#define NUM_COLORS  8

/*
 * mvaddch_color: put a char on the screen with a specified color pair
 *  args: r, c    row and col
 *        chr     the char
 *        fg.bg   the colors (as strings) for foreground and background
 *    bold    a string of the form "0" or "1" to turn off or on bold
 * rets: -1 on error, 0 on ok
 */
int mvaddch_color(int r, int c, int chr, char *fg, char *bg, char *bold) {
  int pair_num;

  if ( !pairs_initialized ){
    init_color_pairs(color_table);
    pairs_initialized = 1;
  }
  pair_num = get_pair_number( fg, bg, color_table );
  if ( pair_num < 0 )
    return -1;
  // init_pair_str(1, fg, bg , color_table);
  int attr = COLOR_PAIR(pair_num);
  if ( *bold != '0' )
    attr |= A_BOLD;
  move(r, c);
  addch(chr | attr);
  return 0;
}

/* return next color in list of valid color names.
 * args: a color name
 * rets: the next color (with wrap around) in color list
 * errs: if arg is not valid, return NULL
 */
char *next_color( char *curr ) {
  int cur_cnum = get_color_num(curr, NULL);
  if ( cur_cnum == -1 ) {
    return NULL;
  }

  cur_cnum = (cur_cnum + 1) % get_table_len(NULL);
  return get_color_name(cur_cnum, NULL);
}

/*
 *  purp: check if a string is a valid color name
 *  args: string
 *  rets: 0 for no, 1 for yes
 */
int is_valid_color( char *str ) {
  return ( get_color_num( str, NULL ) != -1 );
}

/*
 * reverse the process of building all pairs
 * by converting each color name to a number and
 * then combining those numbers
 */
static int get_pair_number(char *fgname, char *bgname, Color_code *tab) {
  int num_colors, fg_num, bg_num;

  if ( tab == NULL )
    tab = color_table;

  num_colors = get_table_len(tab);
  fg_num     = get_color_num(fgname, tab);
  bg_num     = get_color_num(bgname, tab);
  if ( fg_num < 0 || bg_num < 0 )
    return -1;
  return (fg_num * num_colors + bg_num) ;
}

/*
 * get_color_name( int colornum )
 *
 * purp: return string in color table for given color num
 * args: color num, Color_code table ptr or NULL for default
 * rets: str or NULL for error.
 */
static char* get_color_name(int num, Color_code *tab) {
  if ( tab == NULL ) {
    tab = color_table;
  }

  if ( num >= get_table_len( tab ) ) {
    return NULL;
  }
  return tab[num].name ;
}
/*
 * purp: return index in color table of given string
 * args: color name, Color_code table ptr or NULL for default
 * rets: index in array or -1 for not found
 */
static int get_color_num(char *str, Color_code *tab) {
  int i;

  if ( tab == NULL ) {
    tab = color_table;
  }
  for ( i = 0 ; tab[i].name ; i++ ) { 
    if ( strcmp(str, tab[i].name) == 0 ) {
      return i;
    }
  }
  return -1;
}

static int get_table_len(Color_code *tab) {
  int i;

  if ( tab == NULL ) {
    tab = color_table;
  }
  for( i = 0 ; tab[i].name != NULL ; i++ );
  return i;
}

/*
 * define all color pair combinations indexed by fg bg
 * this allows us to use COLOR_PAIR(n) later
 */
static void init_color_pairs(Color_code *tab) {
  int n_colors;
  int fg, bg;

  if ( tab == NULL ) {
    tab = color_table;
  }
  for ( n_colors = 0 ; tab[n_colors].name != NULL ; n_colors++ );
  for ( fg = 0 ; fg < n_colors ; fg++ ) {
    for( bg = 0 ; bg < n_colors ; bg++ ) {
      init_pair(fg*n_colors + bg, tab[fg].code, tab[bg].code);
    }
  }
}