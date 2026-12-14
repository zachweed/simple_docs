/*
 * Main source for establishing a server
*/

#include <stdio.h>
#include <stdlib.h>

#include "socklib.h"
#include "server.h"
#include "client_pool.h"

int main(int argc, char *argv[]) {
  struct Server server; // initializes a server struct, which has a socket_id and a client_pool
  struct ClientPool client_pool; // initializes the client pool that is provided to the server
  int sock_id; // declares the socket id to be used by the server

  if (argc < 4) { // provides a message if the number of arguments supplied were not correct
    fprintf(stderr, "Usage: %s <port_number> <rows> <columns>\n", argv[0]);
    return -1;
  }

  sock_id = make_server_socket(atoi(argv[1])); // establishes a socket for the server on a port

  if (sock_id < 0) { // if the socket_id is invalid
    fprintf(stderr, "error creating socket"); // print error
    return -1; // indicate error if one occurred
  }
  
  client_pool_init(&client_pool); // initializes client_pool
  server_init(&server, &client_pool, sock_id, atoi(argv[2]), atoi(argv[3])); // initializes our server
  server_run(&server); // sets the server to execute in a loop, polling for requests on a set of socket_ids

  return 0;
}