#include "Client.hpp"

Client::Client():_request(""), _pfd(), _bytesReq(0) {  }
Client::Client(const Client& c): _request(c._request), _pfd(c._pfd), _bytesReq(c._bytesReq) {  }

Client& Client::operator=(const Client& c)
{
	this->_request = c._request;
	this->_pfd = c._pfd;
	this->_bytesReq = c._bytesReq;
	return *this;
}

Client::Client(std::vector<struct pollfd>& pfds, int newfd)
{
	this->_request = "";
	this->_bytesReq = 0;
	this->_pfd.fd = newfd;
	this->_pfd.events = POLLIN;
	this->_pfd.revents = 0;
	pfds.push_back(this->_pfd);	
}

void Client::addBytes(ssize_t bytes_read)
{
	this->_bytesReq += bytes_read;
}

void Client::appendRequest(ssize_t bytes_read, char* buf)
{
	this->_request.append(buf, bytes_read);
}

const std::string& Client::request()
{
	return this->_request;
}

int Client::fd()
{
	return this->_pfd.fd;
}
