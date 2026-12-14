/*
 * Main source for server that has connections established with it from clients
*/

#include "client.h"
#include "client_pool.h"
#include "server.h"
#include "stddef.h"
#include "socklib.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

/* server_init - initializes the server
 *   purp: provides the members of client_pool and sock_id with respective values
 *   args: server - server being initialized
 *         client_pool - client pool of server
 *         sock_id - socket identifier of server
 *         rows - row count of server
 *         cols - columns of server
 *   outp: none
 *   errs: none
 *   rets: nothing
 */
void server_init(struct Server *server, struct ClientPool *client_pool, int sock_id, int rows, int cols) {
  server->rows = rows; // rows of the terminal into the whiteboard
  server->cols = cols; // columns of terminal into whiteboard
  server->client_pool = client_pool; // assigns the client pool
  server->sock_id = sock_id; // assigns the socket_id
}

/* server_join_message - sends a message to join the server
 *   purp: initializes a client, adds client to pool, and emits the welcome message
 *   args: server - server being processed
 *         sock_id - socket identifier of server
 *   outp: none
 *   errs: handles in called methods
 *   rets: nothing
 */
void server_join_message(struct Server *server, int sock_id) {
  if (server->client_pool->count < MAX_CLIENTS) { // if there is room in the client pool
    struct Client client; // initialize the client struct
    client_init(&client, sock_id); // assign proper values to client
    client_pool_add(server->client_pool, client); // add client to the client pool
    client_emit_message(&client, WELCOME); // emit a welcome message to the client
  }
}

/* build_welcome_response - builds a string used for a response to a JOIN request
 *   purp: provides a string saying welcome
  *   args: server - server being processed
 *          response - response buffer
 *          response_size - size of response
 *   outp: none
 *   errs: none
 *   rets: nothing
 */
void build_welcome_response(struct Server *server, char *response, size_t response_size) {
  snprintf( // prepend WLCM, rows, and cols into the string
    response,
    response_size, 
    "WLCM %d %d",
    server->rows,
    server->cols
  );
}

/* build_welcome_response - builds a string used for a response to a JOIN request
 *   purp: provides a string sayingwelcome
 *   args: client - client being processed
 *         response - response buffer
 *         response_size - size of response buffer
 *         rows - row count of server
 *         cols - columns of server
 *         ascii_code - character to draw
 *   outp: none
 *   errs: none (yet)
 *   rets: nothing
 */
void build_draw_response(struct Client *client, char *response, size_t response_size, int cols, int rows, int ascii_code) {
  snprintf( // prepend DRAW, rows, cols, ascii code drawn, foreground, and background into response
    response,
    response_size, 
    "DRAW %d %d %d %s %s 1",
    cols,
    rows,
    ascii_code,
    client->color.foreground,
    client->color.background
  );
}

/* initialize_fds - initializes set of file descriptors for reading
 *   purp: adds each client socket_id to file descriptors being monitored
 *   args: server - server being processed
 *         read_fds - file descriptors to read from
 *         max_file_descriptor - maximum file descriptor so far
 *   outp: none
 *   errs: none
 *   rets: nothing
 */
void initialize_fds(struct Server *server, fd_set *read_fds, int *max_file_descriptor) {
  for(int i = 0; i < server->client_pool->count; i++) { // for each of the clients in the client pool
    int client_id = server->client_pool->clients[i].sock_id; // acquire the socket_id from the client
    FD_SET(client_id, read_fds); // add the client socket_id into the set of file descriptors monitored
    if (client_id > *max_file_descriptor) { // maintains state of the maximum file descriptor
      *max_file_descriptor = client_id; // sets the maximum file descriptor
    }
  }
}

/* add_ready_to_client_pool - adds an established connection into the client pool
 *   purp: accepts a connection on the server socket_id, initializes a client, and adds to pool
 *   args: server - server being processed
 *   outp: none
 *   errs: if accept or adding to the client pool failed
 *   rets: nothing
 */
void add_ready_to_client_pool(struct Server *server) {
  int client_id = accept(server->sock_id, NULL, NULL); // accepts a connection on the server socket file descriptor
  if (client_id == -1) { // if establishing a connection failed
    fprintf(stderr, "error establishing connection with client"); // then indicate so
    return;
  }
  struct Client client; // initializes a client struct
  client_init(&client, client_id); // provides proper values on client
  if (server->client_pool->count >= MAX_CLIENTS) { // if greater than maximum clients
    client_emit_message(&client, "FULL"); // then immediately reject
    close(client_id); // and close socket_id
    return;
  }
  client_pool_assign_color(server->client_pool, &client); // adds the client into the client_pool and captures error
  if (client_pool_add(server->client_pool, client) < 0) { // if client was not added to the pool
    fprintf(stderr, "error adding to client pool"); // provide and error, and 
    close(client_id); // then close the connection on the socket
  }
}

/* extract_server_draw_arguments - extracts draw arguments from a message sent from the server
 *   purp: as we receive a draw from a client, we can parse arguments as variables
 *   args: request - request to extract from
 *         rows - row to draw at
 *         cols - column to draw at
 *         ascii_code - character to draw
 *   outp: none
 *   errs: none
 *   rets: 1 if successful, -1 if not
 */
int extract_server_draw_arguments(char *request, int *rows, int *cols, int *ascii_code) {
  if (sscanf(request, "%*s %d %d %d", ascii_code, rows, cols) != 3) { // extracts arguments for ascii code, rows, and cols into a request
    fprintf(stderr, "error extracting draw arguments");
    return -1;
  }
  return 1;
}

/* extract_join_arguments - extracts arguments from a message sent from the server
 *   purp: as we receive a message from a client, we can parse the arguments into variables
 *   args: request - request from which to extract
 *   outp: none
 *   errs: none
 *   rets: 1 if successful, -1 if not
 */
int extract_join_arguments(char *request, int *rows, int *cols, char *username) {
  if (sscanf(request, "%*s %d %d %63[^\n]", rows, cols, username) != 3) { // read join arguments (including spaces in a username)
    fprintf(stderr, "error extracting join arguments");
    return -1;
  }
  return 1;
}

/* handle_message - parses messages from a stream
 *   purp: as we receive a message from a stream, allows us to route it properly
 *   args: server - server being processed
 *         client - client being processed
 *   outp: none
 *   errs: none
 *   rets: -1 if error, 0 if client disconnect, and 1 if successful
 */
int handle_message(struct Server *server, struct Client *client) {
  int rows, cols; // rows and columns supplied from join request
  char response[128]; // response buffer output variable
  if (strncasecmp(client->request_stream, JOIN, 4) == 0) { // determines if this was a JOIN message
    char username[64]; // username supplied in join request
    if (extract_join_arguments(client->request_stream, &rows, &cols, username) == -1) { // extracts the username, rows, and columns into outvars, handling error
      client_emit_message(client, "SYTX"); // if invalid commend then send syntax error
    } else if (rows < server->rows || cols < server->cols) { // if invalid dimensions
      snprintf(response, sizeof(response), "DIMS %d %d", server->rows, server->cols); // then we indicate so
      client_emit_message(client, response); // and send the message
    } else {
      client->joined = 1; // marks client as joined
      build_welcome_response(server, response, sizeof(response)); // builds not only WLCM, also rows and columns
      client_emit_message(client, response);  // and sends a message welcoming the client
    }
  } else if (strncasecmp(client->request_stream, DRAW, 4) == 0) { // if they are sending draw, then
    int ascii_code; // ascii code of color to draw
    if (extract_server_draw_arguments(client->request_stream, &rows, &cols, &ascii_code) == -1) { // if there are draw arguments to extract, then extract them
      fprintf(stderr, "invalid draw arguments supplied"); // if fail then provide error
      return -1; // and return
    } else {
      build_draw_response(client, response, sizeof(response), ascii_code, rows, cols); // if not then build a response
    }
    if (client->joined) { // if the client is in a joined state 
      client_pool_emit_message(server->client_pool, response); // then emit the result of draw to all of the clients in the client pool
    }
  } else if (strncasecmp(client->request_stream, DONE, 4) == 0) {
    if (client_pool_destroy(server->client_pool, client) != 0) { // if destroying the client in the pool failed
      fprintf(stderr, "destroying client failed"); // then return an error code
      return -1;
    }
    return 0;
  } else {
    client_emit_message(client, "SYTX");
  }
  return 1;
}

/* process_request_stream - parses messages from a stream
 *   purp: multiple messages delimited with "\r\n", or "\n" are parsed and removed from request
 *   args: server - server being processed
 *         client - client being processed
 *   outp: none
 *   errs: none
 *   rets: 1 if successful, 0 if client disconnected
 */
int process_request_stream(struct Server *server, struct Client *client) {
  char *message_delimiter = strstr(client->request_stream, "\n"); // finds the initial instance of the message delimiter
  while (message_delimiter != NULL) { // as long as there is a present of the message delimiter
    null_terminate_return(client->request_stream, message_delimiter); // null terminates carriage returns
    size_t message_bytes = message_delimiter - client->request_stream + 1; // determines memory boundaries of message
    size_t remaining_bytes = client->request_stream_length - message_bytes; // determines bytes remaining in stream
    if (handle_message(server, client) == 0) { // properly handle message from return value
      return 0;
    }
    memmove(client->request_stream, message_delimiter + 1, remaining_bytes); // shifts characters left after null-terminator in string, like a cursor on the request
    client->request_stream_length = remaining_bytes; // updates the length of the request stream as minus the remaining bytes
    client->request_stream[client->request_stream_length] = '\0'; // null terminates the updated request stream
    message_delimiter = strstr(client->request_stream, "\n"); // finds next message, based on the delimiter
  }
  return 1;
}

/* handle_request - reads in a request from a ready client, parses, and handles it
 *   purp: reads in the request from a file descriptor, parsing it and responds to client(s)
 *   args: server - server being processed
 *         client - client being processed
 *   outp: none
 *   errs: if there was an unknown error communicating with client
 *   rets: 
 *     - (0) if request handled
 *     - (1) if client was removed
 *     - (-1) if error occurred
 */
int handle_request(struct Server *server, struct Client *client) {
  int remaining_stream_size = REQUEST_STREAM_SIZE - 1 - client->request_stream_length; // identifies how much of the stream is available to be written into
  ssize_t read_bytes = read( // reads from client socket into a buffer on client, to the end of the most recent message
    client->sock_id, 
    client->request_stream + client->request_stream_length, 
    remaining_stream_size
  );
  if (read_bytes > 0) { // if we read anything
    client->request_stream_length += read_bytes; // then increase the length of client request stream by the number of bytes
    client->request_stream[client->request_stream_length] = '\0'; // and null-terminate the request stream on the client at the position
    if (process_request_stream(server, client) == 0) { // parses out delimited messages (ie splits them on "\r\n")
      return 1;
    }
    return 0; // and then indicate all is well
  } else {
    if (read_bytes == 0 || (read_bytes == -1 && errno == ECONNRESET)) { // if client disconnected
      if (client_pool_destroy(server->client_pool, client) != 0) { // if destroying the client in the pool failed 
        return -1; // then return an error code
      }
      return 1; // if not then it was removed and return success
    }
    perror("error reading from client"); // if neither of those cases are true then there is an unknown error
    return -1; // so we return an error code
  }
}

/* server_run - sets the server to run
 *   purp: initializes a set of file descriptors, adds the server into the set, and listens
 *   args: server - server being initialized
 *   outp: none
 *   errs: if there was an error selecting from set of file descriptors 
 *   rets: nothing
 */
void server_run(struct Server *server) {
  while(1) {
    fd_set read_fds; // builds a set of file descriptors to provide in the set being processed
    int max_file_descriptor = server->sock_id; // sets server socket_id as maximum file descriptor
    FD_ZERO(&read_fds); // nulls the file descriptors
    FD_SET(server->sock_id, &read_fds); // adds the server socket_id to the file descriptors
    initialize_fds(server, &read_fds, &max_file_descriptor); // adds server and clients from client pool into read_fds set
    int ready = select(max_file_descriptor + 1, &read_fds, NULL, NULL, NULL); // selects available file descriptor up until the maximum file descriptor
    if (ready == -1) { // if the select return an error
      if (errno == EINTR) { // interruped system call (like resizing a window)
        continue;
      }
      fprintf(stderr, "error selecting ready file descriptor");
      return;
    }
    if (ready > 0 && FD_ISSET(server->sock_id, &read_fds)) { // if there was something available
      add_ready_to_client_pool(server); // then we build a connection for the client, supplying them in client pool on server
    } 
    for(int i = 0; i < server->client_pool->count; i++) { // for each of the clients
      struct Client *client = &server->client_pool->clients[i]; // builds a client struct
      int client_socket = server->client_pool->clients[i].sock_id; // acquires the socket ID of the struct
      if (FD_ISSET(client_socket, &read_fds)) { // adds the client socket_id into the file descriptors set for processing
        if (handle_request(server, client) == 1) { // if error occurred in handle_request
          i--; // then it automatically removes the client, and we decrement i so it processes the replacement client
        }
      }
    }
  }
}