/* 
 * Main source for instantiaing the client
 */

#include <errno.h>
#include <ctype.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ncurses.h>

#include "client.h"
#include "colorlib.h"
#include "cursor.h"
#include "server.h"
#include "screen.h"
#include "socklib.h"
#include "whiteboard.h"

// given ctrl-c generates a SIGINT, we have flag and handler
static volatile sig_atomic_t ctrl_c = 0;

/* sigint_handler - handles if sigint is thrown
 *   purp: allows us to kill program if ctrl c
 *   args: signum - signal to handle
 *   outp: none
 *   errs: none (yet)
 *   rets: nothing
 */
void sigint_handler(int signum) {
  (void)signum; // not needed
  ctrl_c = 1; // flip flag on control-c
}

/* attach_signal_handler - handles killing if ctrl-c
 *   purp: attaches a signal handler
 *   args: sa - sigaction struct for handling
 *   outp: none
 *   errs: none (yet)
 *   rets: nothing
 */
void attach_signal_handler(struct sigaction *sa) {
  if (sigaction(SIGINT, sa, NULL) == -1) { // if signal was SIGINT, print error and restore terminal
    fprintf(stderr, "sigaction");
    endwin();
    return;
  }
}

/* handle_status_code - handles the status code from a response
 *   purp: provides a way of returning a proper message based on status code
 *   args: sock_id - socket_identifer
 *         status_code - code of status
 *   outp: none
 *   errs: none
 *   rets: 1 if fatal (resulting in client termination), nothing if not, and 0 if successful
 */
int handle_status_code(int sock_id, int status_code) {
  char *message; // message returned to standard error if needed
  switch(status_code) { // handles status code with proper return
    case -2:
      message = "DIMS";
      break;
    case -3:
      message = "FULL";
      break;
    case -4:
      message = "SYTX";
      break;
    case -1:
      message = "request rejected by server";
      break;
    default:
      return 0;
  }
  client_destroy(sock_id); // closes connection
  endwin(); // restores terminal
  fprintf(stderr, "%s\n", message); // writes the error message into buffer
  return 1; // indicates terminate client
}

/* init_window - initializes a window into whiteboard from client
 *   purp: provides a visual interface into our program
 *   args: none
 *   outp: none
 *   errs: none (yet)
 *   rets: nothing
 */
void init_window() {
  initscr(); // initializes screen
  cbreak();
  noecho(); // disables echo
  curs_set(1); // initializes cursor
  start_color(); // enables colors
  keypad(stdscr, TRUE);
  nodelay(stdscr, TRUE);
}

/* handle_keypress - handles the user entering some key
 *   purp: provides a way of handling key presses
 *   args: cursor - cursor on screen
 *         whiteboard - whiteboard of process
 *         key - key pressed
 *         sock_id - identifer of socket
 *   outp: none
 *   errs: none
 *   rets: 1 if successful, -1 if not, and 0 if disconnecting
 */
int handle_keypress(struct Cursor *cursor, struct Whiteboard *whiteboard, int key, int sock_id) {
  switch(key) {
    case KEY_UP: // up arrow
      if (cursor->y > 0) {
        cursor->y--; // move cursor up
      }
      break;
    case KEY_DOWN: // down arrow
      if (cursor->y < whiteboard->rows -1) {
        cursor->y++; // move cursor down
      }
      break;
    case KEY_BACKSPACE: // backspace
    case '\b':
    case KEY_LEFT:
    case 127:
      if (cursor->x > 0) {
        cursor->x--; // move character to left (per original code)
      }
      break;
    case KEY_RIGHT: // right arrow
      if (cursor->x < whiteboard->cols - 1) {
        cursor->x++; // move cursor right
      }
      break;
    case '\r': // return
    case '\n': // line break
      if (cursor->y < whiteboard->rows - 1) {
        cursor->y++; // move cursor down
        cursor->x = 0; // move cursor to beginning of line
      }
      break;
    case 29: // ctrl-c
      write(sock_id, "DONE\r\n", 6); // closes client
      return 0;
    default:
      if (isascii(key) && !iscntrl(key)) {
        char request[128]; // a buffer for the request we are sending
        build_client_draw_request(request, sizeof(request), key, cursor->y, cursor->x); // builds the join request into the request buffer
        write(sock_id, request, strlen(request)); // writes the request to the file descriptor the client has opened
        if (cursor->x < whiteboard->cols - 1) { // moves cursor to next position
          cursor->x++;
        }
      }
      break;
  }
  move(cursor->y, cursor->x);
  refresh();
  return 1;
}

/* client_run - sets the client to run
 *   purp: joins a a server, initializing, ncurses window into the program
 *   args: sock_id - identifier of socket
 *         username - username of client
 *   outp: none
 *   errs: none (yet)
 *   rets: nothing
 */
void client_run(int sock_id, char *username) {
  struct Whiteboard whiteboard; // struct encapsulating whiteboard
  struct Screen screen; // initializes a screen struct, encapsulating the ncurses window
  struct Cursor cursor; // initializes a cursor that we shall represent in the screen
  struct timeval timeout = {.tv_sec = 5, .tv_usec = 0}; // timeval for timeout
  char request[128], response[1024]; // a buffer for the request and response we are sending and receiving
  char response_stream[1024] = {0}; // a response stream
  int response_stream_length = 0, status_code = 0, joined = 0; // the length of the response stream, status_code, and joined flag
  struct sigaction sa = {.sa_handler = sigint_handler, .sa_flags = 0}; // signal handler

  sigemptyset(&sa.sa_mask); // zero the masks
  init_window(); // initializes ncurses window
  init_screen(&screen); // initializes screen
  attach_signal_handler(&sa); //attaches event handler
  build_client_join_request(&screen, username, request, sizeof(request)); // builds the join request into the request buffer
  write(sock_id, request, strlen(request)); // writes the request to the file descriptor the client has opened
  
  cursor_init(&cursor); // initializes our cursor in the ncurses screen

  while(!ctrl_c) {
    fd_set read_fds; // builds a set of file descriptors we can read into
    FD_ZERO(&read_fds); // initializes the file descriptors we read into
    FD_SET(STDIN_FILENO, &read_fds); // adds standard input into the set
    FD_SET(sock_id, &read_fds); // adds the client socket_fd into the set
    int ready = select(sock_id + 1, &read_fds, NULL, NULL, joined ? NULL : &timeout); // uses select to find the next 'ready' socket, with timeout if currently joining
    if (ready == -1) { // if select returned an error, then indicate so
      if (errno == EINTR) { // interruped system call (like resizing a window)
        continue;
      }
      fprintf(stderr, "error selecting ready file descriptor");
      return;
    }

    if (ready > 0) { // if any of the sockets are available
      if (FD_ISSET(sock_id, &read_fds)) { // determine if it is the client socket / standard input
        ssize_t bytes_read = read(sock_id, response, sizeof(response)); // reads the response from the server into a buffer
        if (bytes_read > 0) { // null terminates the response
          if (response_stream_length + bytes_read < 1024) { // if there is room in the response stream
            memcpy(response_stream + response_stream_length, response, bytes_read); // then we write into the response after the last string termination
            response_stream_length += bytes_read; // and increment the length of the response stream
            response_stream[response_stream_length] = '\0'; // and then null terminate the response
            process_client_response_stream(&whiteboard, response_stream, &response_stream_length, &status_code, &joined); // process what was received
            if (handle_status_code(sock_id, status_code)) { // if status code handled properly then return
              return;
            }
            move(cursor.y, cursor.x); // brings cursor to updated state 
            refresh();
          }
        } else if (bytes_read == 0) {
          client_destroy(sock_id); // handles removing client
          endwin(); // restores from ncurses
          return;
        }
      }
      if (FD_ISSET(STDIN_FILENO, &read_fds)) { // if it is standard input, then acquire what was typed
        int key = getch();
        if (handle_keypress(&cursor, &whiteboard, key, sock_id) == 0) { // disconnect if user attempted a quit
          client_destroy(sock_id);
          endwin();
          return;
        }
      }
    } else if (ready == 0) {
      client_destroy(sock_id);
      endwin();
      fprintf(stderr, "timeout on JOIN\n");
      return;
    }
  }
}

int main(int argc, char *argv[]) {
  int sock_id;
  if (argc < 4) { // determine the arguments provides and return an error code if incorrect
    fprintf(stderr, "Usage: %s <host_name> <port_number> <user_name>\n", argv[0]);
    return -1;
  }
  sock_id = connect_to_server(argv[1], atoi(argv[2])); // establish a connection to the server and acquire the socket id
  if (sock_id < 0) { // handle error if the socket_id was not established
    fprintf(stderr, "error establising connection");
    return -1;
  }
  client_run(sock_id, argv[3]); // initializes the client with the socket ID
  return 0;
}