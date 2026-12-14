/*
 * Header for client_pool that we use to group together clients
*/

#ifndef CLIENT_POOL_H
#define CLIENT_POOL_H

#include "client.h"

#define MAX_CLIENTS 7 // maximum client count in the client pool

struct ClientPool {
  struct Client clients[MAX_CLIENTS]; // establishes an array of Client structs in the ClientPool
  int count; // provides the total number of clients in the ClientPool
};

void client_pool_init(struct ClientPool *pool);
int client_pool_add(struct ClientPool *client_pool, struct Client client);
void client_pool_remove(struct ClientPool *pool, int sock_id);
void client_pool_emit_message(struct ClientPool *pool, const char *message);
int client_pool_destroy(struct ClientPool *client_pool, struct Client *client);
int client_pool_assign_color(struct ClientPool *client_pool, struct Client *client);

#endif