#include "Client.hpp"

Pfd::Pfd(int socketFd, short eventFlag)
{
	fd = socketFd;
	events = eventFlag;
	revents = 0;
}
