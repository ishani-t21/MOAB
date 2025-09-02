#ifndef REGISTRATION_H
#define REGISTRATION_H

#include <sys/epoll.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>

struct coordinate {
    int x;
	int y;
};

struct player {
    int cfd;
    char name[21];
    struct coordinate ship_cells[5];
	struct coordinate damaged_cells[5];
    struct player *next;
};

int accept_client_connection(int sfd, int epfd);

int validate_message_length(char* msg, ssize_t len, int cfd, struct player** players, int epfd);
int validate_name(char *name);
int validate_ship_place(char d, int x, int y);
int registered_name(char *name, struct player *head);

struct player* find_player_by_cfd(int cfd, struct player *head);
int player_registration(int cfd, char *name, char d, int x, int y, struct player **head);
int handle_registration(char* msg, int cfd, struct player** players, int epfd);

void server_join_broadcast(char *name, struct player **head, int epfd);

#endif