#include "registration.h"
#include "gameplay.h"


int main(int argc, char *argv[]) {
	struct player *registered_players = NULL;

	int sfd;
	struct sockaddr_in addr;
	
	sfd = socket(AF_INET, SOCK_STREAM, 0);
	if (sfd == -1) {
        perror("socket creation failed");
        return -1;
    }
	memset(&addr, 0, sizeof(struct sockaddr_in));
	addr.sin_family = AF_INET;

	int port_num;
	sscanf(argv[1], "%d", &port_num);
	addr.sin_port = htons(port_num);
	addr.sin_addr.s_addr = htonl(INADDR_ANY);

	if (bind(sfd, (struct sockaddr *)&addr, sizeof(struct sockaddr_in)) == -1) {
		perror("bind failed");
		close(sfd);
		return 1;
	}

	if (listen(sfd, 10) == -1) {
		perror("listen failed");
		close(sfd);
		return 1;
	}

	int epfd = epoll_create1(0);
	if (epfd == -1) {
		perror("epoll_create1 failed");
		close(sfd);
		return 1;
	}

	struct epoll_event ev;
	ev.events = EPOLLIN;
	ev.data.fd = sfd;

	if (epoll_ctl(epfd, EPOLL_CTL_ADD, sfd, &ev) == -1) {
		perror("epoll_ctl sfd failed");
		close(sfd);
		close(epfd);
		return 1;
	}

	for (;;) {
		struct epoll_event es[1024];
		int n = epoll_wait(epfd, es, 1024, -1);
		
		for (int i = 0; i < n; i++) {
			if (es[i].data.fd == sfd) {
				int cfd = accept_client_connection(sfd, epfd);
				if (cfd == -1) {
					continue;
				}
			}
			
			else {
				char player_msg[1024];
				ssize_t read_len = read(es[i].data.fd, player_msg, sizeof(player_msg) - 1);
				
				if (read_len <= 0) {
					struct player *p = find_player_by_cfd(es[i].data.fd, registered_players);
					if (p != NULL) {
						disconnect_player(p, &registered_players, 1, epfd);
					} else {
						perror("read");
					}
					continue;
				}
				
				player_msg[read_len] = '\0';
				
				if (read_len > 100) {
					if (validate_message_length(player_msg, read_len, es[i].data.fd, &registered_players, epfd) == 0) {
						continue;
					}
				}
				
				struct player *p = find_player_by_cfd(es[i].data.fd, registered_players);
				
				if (p == NULL) {
					if (strncmp(player_msg, "REG ", 4) == 0) {
						handle_registration(player_msg, es[i].data.fd, &registered_players, epfd);
						continue;
					} else {
						write(es[i].data.fd, "INVALID\n", 8);
						continue;
					}
				}
				
				else {
					if (strncmp(player_msg, "BOMB ", 5) == 0) {
						handle_bomb_command(player_msg, p, &registered_players, epfd);
						continue;
					} else {
						if (write(es[i].data.fd, "INVALID\n", 8) <= 0) {
							disconnect_player(p, &registered_players, 1, epfd);
						}
						continue;
					}
				}
			}
		}
	}
}