#include "registration.h"
#include "gameplay.h"


struct player* find_player_by_cfd(int cfd, struct player *head) {
    while (head != NULL) {
        if (head->cfd == cfd) {
			return head;
		}
        head = head->next;
    }
    return NULL;
}

int accept_client_connection(int sfd, int epfd) {
    struct sockaddr_in client_addr;
	socklen_t addrlen = sizeof(struct sockaddr_in);
    
    int cfd = accept(sfd, (struct sockaddr *)&client_addr, &addrlen);
	if (cfd == -1) {
		perror("accept failed");
        return -1;
    }
    
    struct epoll_event client_ev;
	client_ev.events = EPOLLIN;
	client_ev.data.fd = cfd;
    
    if (epoll_ctl(epfd, EPOLL_CTL_ADD, cfd, &client_ev) == -1) {
		perror("epoll_ctl client add failed");
		close(cfd);
        return -1;
    }
    
    return cfd;
}

int validate_message_length(char* msg, ssize_t len, int cfd, struct player** players, int epfd) {
    if (len > 100) {
        int newline_found = 0;
		int limit = 101;
        if (len < 101) {
			limit = len;
		}
        
        for (int j = 0; j < limit; j++) {
            if (msg[j] == '\n') {
                newline_found = 1;
                break;
            }
        }

        if (newline_found == 0) {
            struct player* p = find_player_by_cfd(cfd, *players);
            if (p != NULL) {
                disconnect_player(p, players, 1, epfd);
            } else {
                write(cfd, "INVALID\n", 8);
            }
            return 0;
        }
    }
    return 1;
}

int validate_name(char *name) {
	if (name == NULL) {
		return 0;
	}
    for (int i = 0; name[i] != '\0'; i++) {
        if (!isalnum(name[i]) && (name[i] != '-')) {
			return 0;
		}
    }
    return 1;
}

int validate_ship_place(char d, int x, int y) {
    if (d != '|' && d != '-') {
		return 0;
	}
    if (d == '|') {
        if (x >= 0 && x <= 9 && (y - 2) >= 0 && (y + 2) <= 9) {
			return 1;
		}
    } else if (y >= 0 && y <= 9 && (x - 2) >= 0 && (x + 2) <= 9) {
			return 1;
	}
	return 0;
}

int registered_name(char *name, struct player *head) {
    while (head != NULL) {
        if (strcmp(head->name, name) == 0) {
            return 1;
        }
        head = head->next;
    }
    return 0;
}

int player_registration(int cfd, char *name, char d, int x, int y, struct player **head) {
    struct player *new_player = malloc(sizeof(struct player));
	if (new_player == NULL) {
		perror("malloc failed");
        return 1;
	}
	
	new_player->cfd = cfd;
    strcpy(new_player->name, name);
    new_player->name[20] = '\0';
	
	for (int i = 0; i < 5; i++) {
		if (d == '|') {
            new_player->ship_cells[i].x = x;
            new_player->ship_cells[i].y = y - 2 + i;
        } else if (d == '-') {
            new_player->ship_cells[i].x = x - 2 + i;
            new_player->ship_cells[i].y = y;
        }
	}
	
	for (int i = 0; i < 5; i++) {
		new_player->damaged_cells[i].x = -1;
		new_player->damaged_cells[i].y = -1;
	}
	
    new_player->next = *head;
	*head = new_player;
	return 0;
}

void server_join_broadcast(char *name, struct player **head, int epfd) {
    char join_msg[32];
    snprintf(join_msg, sizeof(join_msg), "JOIN %s\n", name);
    server_broadcast(join_msg, head, epfd);
}

int handle_registration(char* msg, int cfd, struct player** players, int epfd) {
	char name[21];
	char d;
	int x;
	int y;
	char leftover[256];
	
	int scan_len = sscanf(msg, "REG %20s %d %d %c\n%s", name, &x, &y, &d, leftover);
	int name_allowed = validate_name(name);
	int ship_place_allowed = validate_ship_place(d, x, y);
	
	if (scan_len != 4 || name_allowed != 1 || ship_place_allowed != 1) {
		write(cfd, "INVALID\n", 8);
        return -1;
	}
	if (registered_name(name, *players) == 1) {
		write(cfd, "TAKEN\n", 6);
        return -1;
	}
	if (player_registration(cfd, name, d, x, y, players) != 0) {
        write(cfd, "INVALID\n", 8);
        return -1;
    }
	
	if (write(cfd, "WELCOME\n", 8) <= 0) {
        struct player* new_p = find_player_by_cfd(cfd, *players);
        if (new_p != NULL) {
            disconnect_player(new_p, players, 1, epfd);
        } else {
            perror("write failed");
        }
        return -1;
    }
    
    server_join_broadcast(name, players, epfd);
    return 0;
}