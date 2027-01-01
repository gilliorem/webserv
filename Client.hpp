#include <poll.h>
#include <string>
#include <vector>
#include <unistd.h>
#include <iostream>

class Pfd: public pollfd
{
	public:
		Pfd(int socketFd, short eventFlag);
};

class Client
{
	public:
		std::string reqBuf;
	
};
