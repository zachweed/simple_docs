/*
 * Provides a client that we can use to connect with a server
 */

#include "client.h"
#include "server.h"
#include "colorlib.h"

#include <unistd.h>
#include <string.h>
#include <ncurses.h>

/* client_init - initializes client
 *   purp: builds the client struct
 *   args: client - client to initialize
 *         sock_id - file descriptor of socket
 *   outp: none
 *   errs: none
 *   rets: none
 *   notes:
 */
void client_init(struct Client *client, int sock_id) {
  client->color.background = NULL; // initializes background color
  client->color.foreground = NULL; // initializes foreground color
  client->request_stream[0] = '\0'; // terminates request stream
  client->request_stream_length = 0; // and emepty length
  client->joined = 0; // indicating it has joined nothing
  client->sock_id = sock_id; // and has a socket file descriptor 
}

/* client_emit_message - sends a message to the client
 *   purp: allows a client to receive a message
 *   args: client - client to emit message to
 *         message - what message to send
 *   outp: none
 *   errs: none
 *   rets: nothing
 *   notes:
 */
void client_emit_message(struct Client *client, const char *message) {
  char response[1024]; // response buffer
  snprintf(response, sizeof(response), "%s\r\n", message); // builds return and newline into string per request
  write(client->sock_id, response, strlen(response)); // writes the message to the file descriptor for the client
}

/* client_destroy - destroys the client
 *   purp: currently this purely closes the socket
 *   args: sock_id - file descriptor of socket
 *   outp: none
 *   errs: none
 *   rets: nothing
 *   notes:
 */
void client_destroy(int sock_id) {
  close(sock_id); // closes the socket
}

/* handle_client_response - handles a response from the server
 *   purp: given a response from the server, handles it properly, including extracting arguments
 *   args: whiteboard - whiteboard in process
 *         response - response received
 *         joined - flag if joined
 *   outp: none
 *   errs: none
 *   rets: 1 if successful, -1 if unknown, -2 if DIMS, -3, if FULL, and -4 if SYTX
 *   notes:
 */
int handle_client_response(struct Whiteboard *whiteboard, char *response, int *joined) {
  if (strncasecmp(response, WELCOME, 4) == 0) { // if WELCOME, extract arguments and mark as joined
    if (extract_client_welcome_arguments(whiteboard, response) == 1) {
      *joined = 1;
      return 1;  
    }
  } else if (strncasecmp(response, DRAW, 4) == 0 && *joined) { // if draw, extract arguments
    return extract_client_draw_arguments(response);
  } else if (strncasecmp(response, DIMS, 4) == 0) { // if DIMS return code
    return -2;
  } else if (strncasecmp(response, FULL, 4) == 0) { // if FULL return code
    return -3;
  } else if (strncasecmp(response, SYTX, 4) == 0) { // if SYTX return code
    return -4;
  }
  return -1;
}


/* build_client_draw_request - builds a string used for a DRAW request
 *   purp: concatenates DRAW, ascci, row and column size into request
 *   args: request - request buffer
 *         request_size - length of request
 *         ascii - ascii code to draw
 *         row - row count
 *         col - column count
 *   outp: none
 *   errs: none
 *   rets: nothing
 *   notes:
 */
void build_client_draw_request(char *request, size_t request_size, int ascii, int row, int col) {
  snprintf( // prepend DRAW, ascii, rows, and cols into the string
    request, 
    request_size, 
    "DRAW %d %d %d\r\n", 
    row,
    col,
    ascii
  );
}

/* build_join_request - builds a string used for a JOIN request
 *   purp: concatenates JOIN and row and column size into request
 *   args: screen - screen struct
 *         username - username to write into the request
 *         request - request to write into
 *         request_size - size of request
 *   outp: none
 *   errs: none
 *   rets: nothing
 *   notes:
 */
void build_client_join_request(struct Screen *screen, char *username, char *request, size_t request_size) {
  snprintf( // prepend JOIN and rows, cols into the string
    request, 
    request_size, 
    "JOIN %d %d %s\r\n", 
    screen->rows, screen->cols,
    username
  );
}

/* extract_client_welcome_arguments - extracts arguments from a message sent from the server
 *   purp: as we receive a welcome response from the server, we can parse the dimensions into variables
 *   args: whiteboard - whiteboard in process
 *         response - response to extract from
 *   outp: none
 *   errs: none
 *   rets: 1 if successful, -1 if not
 *   notes:
 */
int extract_client_welcome_arguments(struct Whiteboard *whiteboard, char *response) {
  if (sscanf(response, "%*s %d %d", &whiteboard->rows, &whiteboard->cols) == 2) { // if rows and cols are found
    refresh(); // re-render screen
    return 1; // and return
  }
  return -1;
}

/* extract_client_draw_arguments - extracts draw arguments from a message sent from the server
 *   purp: as we receive a response from the server (from other client), we can identify what to draw
 *   args: response - response to extract from
 *   outp: none
 *   errs: none
 *   rets: 1 if successful, -1 if not
 *   notes:
 */
int extract_client_draw_arguments(char *response) {
  int row; // row of where to draw
  int col; // column of where to draw
  int ascii; // character to draw;
  char foreground[16]; // foreground color
  char background[16]; // background color
  char bold[2]; // if bold

  if (sscanf(response, "%*s %d %d %d %15s %15s %1s", &row, &col, &ascii, foreground, background, bold) == 6) { // if we can acquire proper ascii character and dimensions from request
    mvaddch_color(row, col, ascii, foreground, background, bold); // draw the character on the screen
    refresh(); // and refresh the page
    return 1;
  }
  return -1;
}

/* null_terminate_return - swaps line break with line terminator
 *   purp: if the client sends \r\n it works and also works with \n via replacing both with string terminator
 *   args: response_stream - stream of response
 *         message_delimiter - how message is delimited
 *   outp: none
 *   errs: none
 *   rets: nothing
 *   notes:
 */
void null_terminate_return(char *response_stream, char *message_delimiter) {
  if (message_delimiter != NULL) { // if there is a delimiter
    *message_delimiter = '\0'; // null-terminate it
    if (message_delimiter > response_stream && *(message_delimiter-1) == '\r') { // if there was a carriage return
      *(message_delimiter - 1) = '\0'; // then terminate at that return
    }
  }
}

/* process_client_response_stream - processes a response stream from the server
 *   purp: given a response from the server, we process it and store it in a response_stream
 *   args: whiteboard - whiteboard in process
 *         response_stream - stream of responses
 *         response_stream_length - length of stream
 *         status_code - status code from most recent response
 *         joined - if client has joined
 *   outp: none
 *   errs: none
 *   rets: nothing
 *   notes:
 */
void process_client_response_stream(struct Whiteboard *whiteboard, char *response_stream, int *response_stream_length, int *status_code, int *joined) {
  char *message_delimiter = strstr(response_stream, "\n"); // finds the initial instance of the message delimiter
  refresh(); // re-render
  while (message_delimiter != NULL) { // as long as there is a present of the message delimiter
    null_terminate_return(response_stream, message_delimiter); // converts line break to string terminater
    *status_code = handle_client_response(whiteboard, response_stream, joined); // handles what was in the response
    if (*status_code < 0) { // if there was an error
      return; // then nothing to process
    }
    size_t message_bytes = message_delimiter - response_stream + 1; // determines memory boundaries of message
    size_t remaining_bytes = *response_stream_length - message_bytes; // determines bytes remaining in stream
    memmove(response_stream, message_delimiter + 1, remaining_bytes); // shifts characters left after null-terminator in string, like a cursor on the request
    *response_stream_length = remaining_bytes; // updates the length of the request stream as minus the remaining bytes
    response_stream[*response_stream_length] = '\0'; // null terminates the updated request stream
    message_delimiter = strstr(response_stream, "\n"); // finds next message, based on the delimiter
  }
}