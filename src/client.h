/*
 * Header for client that we use to connect with a server
*/

#ifndef CLIENT_H
#define CLIENT_H

#include "whiteboard.h" //access of whiteboard
#include "screen.h" // access of screen
#include "color.h" // includes color struct
#include <stdlib.h> // for things like size_t

#define REQUEST_STREAM_SIZE 1024

struct Client {
  int sock_id; // socket file descriptor of client
  int joined; // if client has joined session
  char request_stream[REQUEST_STREAM_SIZE]; // request stream for client
  int request_stream_length; // length of request stream
  struct Color color; // colors specific to client
};

void client_init(struct Client *client, int sock_id);
void client_add(struct Client *client);
void client_remove(struct Client *client, int sock_id);
void client_emit_message(struct Client *client, const char *message);
void client_destroy(int sock_id);
void build_client_join_request(struct Screen *screen, char *username, char *request, size_t request_size);
void build_client_draw_request(char *request, size_t request_size, int ascii, int row, int col);
void process_client_response_stream(struct Whiteboard *whiteboard, char *response_stream, int *response_stream_length, int *status_code, int *joined);
int extract_client_draw_arguments(char *response);
int extract_client_welcome_arguments(struct Whiteboard *whiteboard, char *response);
void null_terminate_return(char *response_stream, char *message_delimiter);

#endif