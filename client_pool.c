/*
 * Main source for client_pool that we use to group together clients
*/

#include "client.h"
#include "client_pool.h"
#include "colorlib.h"

#include <string.h>
#include <stdio.h>
#include <unistd.h>

/* client_pool_init - initializes client pool
 *   purp: initializes the struct and sets the initial client count
 *   args: client_pool - client pool to construct
 *   outp: none
 *   errs: none
 *   rets: nothing
 */
void client_pool_init(struct ClientPool *client_pool) {
  client_pool->count = 0; // initializes the count in the client pool to 0
}

/* client_pool_add - adds a client to the client pool
 *   purp: appends a client to the client_pool, incrementing the count
 *   args: client_pool - where to add client to
 *         client - what client to add
 *   outp: if the client was added
 *   errs: none
 *   rets: 1 if occurred and -1 if not
 */
int client_pool_add(struct ClientPool *client_pool, struct Client client) {
  if (client_pool->count < MAX_CLIENTS) { // if there is room for the client
    client_pool->clients[client_pool->count] = client; // then we append to the last position in the array
    client_pool->count++; // and then we increment the count
    return 1; // returns 1 if was successful
  }
  return -1; // if was not successfully added, then we return -1
}

/* used_color_combinations - builds an array of color combinations already used
 *   purp: makes sure each client has its own, unique color combination
 *   args: client_pool - client pool being processed
 *         colors - an array of already used color combinations
 *   outp: if the client was added
 *   errs: none
 *   rets: 1 if occurred and -1 if not
 */
void used_color_combinations(struct ClientPool *client_pool, char *colors[][2]) {
  for (int i = 0; i < client_pool->count; i++) { // for each of the clients
    colors[i][0] = client_pool->clients[i].color.background; // set background in combination
    colors[i][1] = client_pool->clients[i].color.foreground; // and set foreground in combination
  }
}

/* color_combination_available - determins if combination is available
 *   purp: identifies availability of color combination
 *   args: client_pool - client pool being processed
 *         background - background color
 *         foreground - foreground color
 *   outp: if the client was added
 *   errs: none
 *   rets: 1 if available and 0 if not
 */
int color_combination_available(struct ClientPool *client_pool, char *background, char *foreground) {
  char *colors[8][2]; // used color combinations
  used_color_combinations(client_pool, colors); // build array of used_color_combinations
  for (int i = 0; i < client_pool->count; i++) { // for each of the clients
    if (colors[i][0] != NULL && colors[i][1] != NULL) { // if client color exists on this member of client pool
      if ( strcmp(colors[i][0], background) == 0 && strcmp(colors[i][1], foreground) == 0 ) { // if background && foreground combination is already present
        return 0; // return 0 if not available
      } 
    }
  }
  return 1; // indicate color is available
}

/* client_pool_assign_color - assigns a color to each participant of the client pool
 *   purp: makes sure each client has its own color
 *   args: client_pool - client pool being processed
 *         client - client color is being assigned to
 *   outp: if the client was added
 *   errs: none
 *   rets: 1 if occurred and -1 if not
 */
int client_pool_assign_color(struct ClientPool *client_pool, struct Client *client) {
  char *foreground = "black"; // defines a default foregound
  char *background = "red"; // and a default background
  if (!color_combination_available(client_pool, background, foreground)) { // if colors are already used
    for (int i = 0; i < client_pool->count; i++) { // for each client, find an available color combination
      background = next_color(background); // cycles background forward
      foreground = next_color(foreground); // cycles foreground forward
      if (color_combination_available(client_pool, background, foreground)) { // determine if the combination is available
        client->color.background = background; // assign background
        client->color.foreground = foreground; // assign foreground
        return 1; // indicates client was assigned
      }
    }
  } else {
    client->color.background = background; // assign background if so
    client->color.foreground = foreground; // assing foreground if so 
    return 1; // indicates client was assigned
  }
  return -1; // indicates color was not assigned
}

/* client_pool_emit_message - emits a message to the each client
 *   purp: sends a centralized message to each of the clients
 *   args: client_pool - client pool being processed
 *         message - what message is being sent
 *   outp: none
 *   errs: none
 *   rets: nothing
 */
void client_pool_emit_message(struct ClientPool *client_pool, const char *message) {
  for(int i = 0; i < client_pool->count; i++) { // for each of the clients
    if (client_pool->clients[i].joined) { // if the client is joined to the server
      client_emit_message(&client_pool->clients[i], message); // then send the message to the client
    }
  }
}

/* client_pool_destroy - destroys the client
 *   purp: removes a client from the client_pool and decrements the count
 *   args: client_pool - client pool being processed
 *         client - client being destroyed
 *   outp: none
 *   errs: if there was an error disconnecting the client
 *   rets: 0 if successful, -1 if not
 */
int client_pool_destroy(struct ClientPool *client_pool, struct Client *client) {
  if (client_pool == NULL || client == NULL || client_pool->count <= 0) { // if there were null arguments supplied
    return -1; // then return an error code
  } else {
    if (close(client->sock_id) == -1) { // if closing the socket from the client failed
      perror("error removing disconnected client"); // then provide an error message
    }
    *client = client_pool->clients[client_pool->count - 1]; // reset the memory location of the original client to the last client
    client_pool->count--; // decrements the total count of clients in the client pool
  }
  return 0; // indicate removal was successful
}