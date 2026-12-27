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
        std::string queryString;
		std::string version;
        std::map<std::string, std::string> headers;
        std::string body;

        int parse(const std::string& buffer, size_t clientMaxBodySize);

    private:
        bool checkMethod(const std::string& method) const;
        bool checkPath(const std::string& path) const;
        bool checkVersion(const std::string& version) const;        
        bool parseContentLength(const std::string& value, size_t& length) const;
};

#endif
