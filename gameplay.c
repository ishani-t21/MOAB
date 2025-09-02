#include "gameplay.h"


int send_message(struct player *p, char *msg) {
    ssize_t sent = write(p->cfd, msg, strlen(msg));
    if (sent <= 0) {
        perror("write failed");
        return 0;
    }
    return 1;
}

void server_broadcast(char *msg, struct player **head, int epfd) {
    struct player *curr = *head;
    struct player *next = NULL;

    while (curr != NULL) {
        next = curr->next;

        if (send_message(curr, msg) == 0) {
            disconnect_player(curr, head, 1, epfd);
        }

        curr = next;
    }
}

void disconnect_player(struct player *to_remove, struct player **head, int send_gg, int epfd) {
    if (send_gg == 1) {
        char gg_msg[32];
        snprintf(gg_msg, sizeof(gg_msg), "GG %s\n", to_remove->name);
        server_broadcast(gg_msg, head, epfd);
    }

    epoll_ctl(epfd, EPOLL_CTL_DEL, to_remove->cfd, NULL);

    struct player *curr = *head;
    struct player *prev = NULL;

    while (curr != NULL) {
        if (curr == to_remove) {
            if (prev == NULL) {
                *head = curr->next;
            } else {
                prev->next = curr->next;
            }
            break;
        }
        prev = curr;
        curr = curr->next;
    }

    close(to_remove->cfd);
    free(to_remove);
}

int is_already_damaged(struct player *p, int x, int y) {
    for (int i = 0; i < 5; i++) {
        if (p->damaged_cells[i].x == x && p->damaged_cells[i].y == y) {
            return 1;
        }
    }
    return 0;
}

void mark_damaged(struct player *p, int x, int y) {
    for (int i = 0; i < 5; i++) {
        if (p->damaged_cells[i].x == -1 && p->damaged_cells[i].y == -1) {
            p->damaged_cells[i].x = x;
            p->damaged_cells[i].y = y;
            break;
        }
    }
}

int is_player_defeated(struct player *p) {
    for (int i = 0; i < 5; i++) {
        if (p->damaged_cells[i].x == -1 && p->damaged_cells[i].y == -1) {
            return 0;
        }
    }
    return 1;
}

int handle_bomb_command(char* msg, struct player* attacker, struct player** players, int epfd) {
	int x;
	int y;
	char leftover[256];
	
	int scan_len = sscanf(msg, "BOMB %d %d\n%s", &x, &y, leftover);
	
	if (scan_len != 2) {
        if (write(attacker->cfd, "INVALID\n", 8) <= 0) {
            disconnect_player(attacker, players, 1, epfd);
        }
        return -1;
    }
	
	int bomb_hit = 0;
    char hit_msg[128];
    struct player* curr = *players;
	
	while (curr != NULL) {
		struct player* next = curr->next;
		
		for (int i = 0; i < 5; i++) {
            if (curr->ship_cells[i].x == x && curr->ship_cells[i].y == y) {
                bomb_hit = 1;
				
				if (is_already_damaged(curr, x, y) == 0) {
                    mark_damaged(curr, x, y);
                }
				
				snprintf(hit_msg, sizeof(hit_msg), "HIT %s %d %d %s\n", attacker->name, x, y, curr->name);
                server_broadcast(hit_msg, players, epfd);
				
				if (is_player_defeated(curr) == 1) {
                    disconnect_player(curr, players, 1, epfd);
                }
                break;
			}
		}
		curr = next;
	}
	
	if (bomb_hit == 0) {
        char miss_msg[128];
        snprintf(miss_msg, sizeof(miss_msg), "MISS %s %d %d\n", attacker->name, x, y);
        server_broadcast(miss_msg, players, epfd);
    }
    
    return 0;
}