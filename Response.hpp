#ifndef RESPONSE_HPP
#define RESPONSE_HPP

#include <string>
#include <map>

class Response
{
	public:
        std::string firstLine; 
        int statusCode;
        std::map<std::string, std::string> headers;
		std::string body;

        Response(int statusCode, const std::string& body);

        std::string getStatusText() const;
        std::string generate();
};

#endif
