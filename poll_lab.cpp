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
#include <map>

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

class Client
{
	public:
		std::string reqBuf;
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
	std::cout << "Listening on socket " << listenerFd << "...\n";
	return listenerFd;
}

bool processPoll(std::vector<struct pollfd>& pfds, int i, int listenerFd, std::map<int, Client>& fdClientMap)
{
	if (pfds[i].fd == listenerFd)
	{
		int newfd = accept(listenerFd, NULL, NULL);
		if (newfd == -1)
		{
			std::cerr << "error: accept\n";
			return false;
		}
		Client c;
		fdClientMap[newfd] = c;
		std::cout << "new connection on socket " << newfd << "\n";
		Pfd clientPfd(newfd, POLLIN);
		pfds.push_back(clientPfd);	
	}
	else 
	{
		std::cout << "reading from client: " << pfds[i].fd << std::endl;
		char buf[25];
		ssize_t bytes_read = recv(pfds[i].fd, buf, sizeof buf, 0);
		if (bytes_read <= 0)
		{
			if (bytes_read == 0)
				std::cout << "socket " << pfds[i].fd << " hung up\n";
			else
				std::cerr << "error: recv\n";
			close(pfds[i].fd);
			pfds.erase(pfds.begin() + i);
		}
		else
		{
			int sendfd = pfds[i].fd;
			fdClientMap[sendfd].reqBuf.append(buf, bytes_read);
			std::cout << "Client request: " <<fdClientMap[sendfd].reqBuf << std::endl;
			std::string::size_type pos = fdClientMap[sendfd].reqBuf.find("\r\n\r\n");
			if (pos == std::string::npos)
				return false;
			std::string response = "HTTP/1.1 200 OK\r\n";
			if(send(sendfd, response.c_str(), response.length(), 0) == -1)
			{
				std::cerr << "send error\n";
				return false;
			}
			std::cout << "responded " << response << "to client " << sendfd << "\n";
			close(pfds[i].fd);
			pfds.erase(pfds.begin() + i);
		}
	}
	return true;
}

bool mainLoop(std::vector<struct pollfd>& pfds, int listenerFd, std::map<int, Client>& fdClientMap)
{
	for (unsigned int i = 0; i < pfds.size(); i++)
	{
		if (pfds[i].revents & (POLLIN | POLLHUP))
		{
			if(processPoll(pfds, i, listenerFd, fdClientMap) == false)
				return false;
		}
	}
	return true;
}

void run()
{
	int listenerFd = setup();

	std::map<int, Client> fdClientMap;
	std::vector<struct pollfd> pfds; 
	Pfd serverPfd(listenerFd, POLLIN);
	pfds.push_back(serverPfd);
	int ready = -1;
	while (true)
	{
		ready = poll(&pfds[0], pfds.size(), 4);
		if (ready == -1)
		{
			std::cerr << "error: poll\n";
			exit(1);
		}
		else
		{
			if (mainLoop(pfds, listenerFd, fdClientMap) == false)
				continue;
		}
	}
}

int main()
{
	run();

	return 0;
}
