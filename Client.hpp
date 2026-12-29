#include <poll.h>
#include <string>
#include <vector>
#include <unistd.h>
class Client
{
	private:
	std::string _request;
	struct pollfd _pfd;	
	ssize_t _bytesReq; //  
	//ssize_t _bytes_sent;
	public:
	Client(): _request(""), _pfd(), _bytesReq(0) {  }
	Client(Client& c): _request(c._request), _pfd(c._pfd), _bytesReq(0) {  }
	Client& operator=(const Client& c); 
	Client(std::vector<struct pollfd>& pfds, int newfd);
	
	void addBytes(ssize_t bytes_read);
	void appendRequest(ssize_t bytes_read, char* buf);
	const std::string& request();
	
};
