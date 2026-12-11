#ifndef REQUEST_HPP
#define REQUEST_HPP

#include <vector>
#include <string>
#include <map>

// client request:   
//      GET / HTTP/1.1
//		Host: localhost:8080
//	    User-Agent: curl/7.81.0
//	    Accept: */*
class Request
{
	public:
		std::vector<std::string> firstLine;
		std::string method;
		std::string path;
		std::string version;
        std::map<std::string, std::string> headers;
        std::string body;

        bool parse(char* buffer, int clientFd);
};

#endif
