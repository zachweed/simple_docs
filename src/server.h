/*
 * Header file for Server, which holds a socket_id and a reference on a client pool
 */

#ifndef SERVER_H
#define SERVER_H

// Welcome message provided after a client Joins
#define WELCOME "WLCM"
// Join message supplied by a client joining
#define JOIN "JOIN"
// Draw message provided to the server
#define DRAW "DRAW"
// done indicates client disconnected
#define DONE "DONE"
// invalid dimensions
#define DIMS "DIMS"
// full client pool
#define FULL "FULL"
// syntax error
#define SYTX "SYTX"

struct Server {
  // sets a member for the client pool on the server
  struct ClientPool *client_pool;
  // establishes a socket id on the server
  int sock_id;
  // row length of terminal into whiteboard
  int rows;
  // column length of terminal into whiteboard
  int cols;
};

void server_init(struct Server *server, struct ClientPool *pool, int sock_id, int rows, int cols);
void server_join_message(struct Server *server, int sock_id);
void server_draw_message(struct Server *server, const char *name, const char message);
void server_run(struct Server *server);

#endif