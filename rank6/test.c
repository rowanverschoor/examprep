#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/select.h>

int ids[65536], atline[65536], maxfd, next_id;
fd_set all, rd, wr;
char rbuf[1000], out[1000 * 25];

void fatal() { write(2, "Fatal error\n", 12); exit(1); }

void broadcast(int except, char *s, int len)
{
	for (int fd = 0; fd <= maxfd; fd++)
		if (FD_ISSET(fd, &wr) && fd != except)
			send(fd, s, len, 0);
}

int main(int ac, char **av)
{
	if (ac != 2) { write(2, "Wrong number of arguments\n", 26); exit(1); }

	int sock = socket(AF_INET, SOCK_STREAM, 0);
	if (sock < 0) fatal();
	struct sockaddr_in a;
	bzero(&a, sizeof(a));
	a.sin_family = AF_INET;
	a.sin_addr.s_addr = htonl(2130706433);
	a.sin_port = htons(atoi(av[1]));
	if (bind(sock, (struct sockaddr *)&a, sizeof(a)) || listen(sock, 128)) fatal();

	FD_ZERO(&all);
	FD_SET(sock, &all);
	maxfd = sock;
	while (1)
	{
		rd = wr = all;
		if (select(maxfd + 1, &rd, &wr, 0, 0) < 0) continue;
		for (int fd = 0; fd <= maxfd; fd++)
		{
			if (!FD_ISSET(fd, &rd)) continue;
			if (fd == sock)
			{
				int c = accept(sock, 0, 0);
				if (c < 0) continue;
				if (c > maxfd) maxfd = c;
				ids[c] = next_id++;
				atline[c] = 1;
				FD_SET(c, &all);
				broadcast(c, out, sprintf(out, "server: client %d just arrived\n", ids[c]));
				continue;
			}
			int n = recv(fd, rbuf, sizeof(rbuf), 0);
			if (n <= 0)
			{
				broadcast(fd, out, sprintf(out, "server: client %d just left\n", ids[fd]));
				FD_CLR(fd, &all);
				close(fd);
				continue;
			}
			int len = 0;
			for (int i = 0; i < n; i++)
			{
				if (atline[fd]) len += sprintf(out + len, "client %d: ", ids[fd]);
				out[len++] = rbuf[i];
				atline[fd] = (rbuf[i] == '\n');
			}
			broadcast(fd, out, len);
		}
	}
}
