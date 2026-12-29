#include <unistd.h>
#include <cstdlib>	    // std::exit
#include <iostream>
#include <sys/socket.h>
#include <cstring>
#include <poll.h>
#include <netdb.h>
#include <sys/stat.h>   // stat, S_ISDIR, S_ISREG
#include <sstream>	    // std::stringstream
#include <fcntl.h>      // open, O_WRONLY, O_CREAT, O_EXCL
#include <sys/types.h>
#include <vector>
#include <string>
#include <cstring>
#include <netinet/in.h>

class Pfd: public pollfd
{
	public:
		Pfd(int socket_fd, short event_flag)
		{
			fd = socket_fd;
			events = event_flag;
			revents = 0;
		}
};

int setup()
{
	int listenerFd = socket(AF_INET, SOCK_STREAM, 0);
	if (listenerFd < 0)
	{ std::cerr << "error:socket\n"; exit(1); }
	int y = 1;
	setsockopt(listenerFd, SOL_SOCKET, SO_REUSEADDR, &y, sizeof(int));
	fcntl(listenerFd, F_SETFL, O_NONBLOCK);
	sockaddr_in addr;
	std::memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	addr.sin_port = htons(8080);

	if (bind(listenerFd, reinterpret_cast <sockaddr*>(&addr), sizeof(addr)) < 0)
	{
		std::cerr << "error bind\n";
		close(listenerFd);
		exit(1);
	}
	if (listen(listenerFd, 10) == -1)
		return -1;
	return listenerFd;
}

bool processPoll(std::vector<struct pollfd>& pfds, const struct pollfd& pfd, int listenerFd)
{
	if (pfd.fd == listenerFd)
	{
		int newfd = accept(listenerFd, NULL, NULL);
		if (newfd == -1)
		{
			std::cerr << "error: accept\n";
		}
		else
		{
			Pfd clientPfd(listenerFd, POLLIN);
			pfds.push_back(clientPfd);	
		}
	}
	else 
	{
		std::string reqBuf;
		char buf[2048];
		ssize_t bytes_read = recv(pfd.fd, buf, sizeof buf, 0);
		int sendfd = pfd.fd;
		if (bytes_read <= 0)
		{
			if (bytes_read == 0)
				std::cout << "socket " << sendfd << " hung up\n";
			else
				std::cerr << "error: recv\n";
			close(pfd.fd);
		}
		else
		{
			reqBuf.append(buf, bytes_read);
			// parse
			// send response
			send(pfd.fd, "keyi", 5, 0);
			std::cout << "responded to client\n";
			close(pfd.fd);
		}
	}
	return true;
}

bool mainLoop(std::vector<struct pollfd>& pfds, int listenerFd)
{
	for (unsigned int i = 0; i < pfds.size(); i++)
	{
		if (pfds[i].revents & (POLLIN | POLLHUP))
		{
			processPoll(pfds, pfds[i], listenerFd);
		}
	}
	return true;
}

void run()
{
	int listenerFd = setup();

	std::vector<struct pollfd> pfds; 
	Pfd serverPfd(listenerFd, POLLIN);
	pfds.push_back(serverPfd);
	while (true)
	{
		if (poll(&pfds[0], pfds.size(), 4) == -1)
		{
			std::cerr << "error: poll\n";
			exit(1);
		}
		mainLoop(pfds, listenerFd);
	}
}

int main()
{
	run();

	return 0;
}
