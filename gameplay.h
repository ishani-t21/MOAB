#ifndef GAMEPLAY_H
#define GAMEPLAY_H

#include "registration.h"

int send_message(struct player *p, char *msg);
void server_broadcast(char *msg, struct player **head, int epfd);

void disconnect_player(struct player *to_remove, struct player **head, int send_gg, int epfd);

int is_already_damaged(struct player *p, int x, int y);
void mark_damaged(struct player *p, int x, int y);
int is_player_defeated(struct player *p);
int handle_bomb_command(char* msg, struct player* attacker, struct player** players, int epfd);

#endif