#include <poll.h>
#include <string>
#include <vector>
#include <unistd.h>
#include <iostream>
class Client
{
	private:
	std::string _request;
	struct pollfd _pfd;	
	ssize_t _bytesReq; 

	public:
	Client();
	Client(const Client& c);
	Client& operator=(const Client& c); 
	Client(std::vector<struct pollfd>& pfds, int newfd);
	
	void addBytes(ssize_t bytes_read);
	void appendRequest(ssize_t bytes_read, char* buf);
	const std::string& request();
	int fd();
	
};
