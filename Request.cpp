#include <iostream>
#include "Request.hpp"
#include "utils.hpp"

bool Request::checkMethod(const std::string& method) const
{
	if (method != "GET" && method != "POST" && method != "DELETE")
	{
		std::cout << "wrong method\n";
		return false;
	}
	return true;
}

bool Request::checkPath(const std::string& path) const
{
	if (path.empty() || path.length() > 1024)
	{
		std::cout << "Wrong path\n";
		return false;
	}

    // URL syntax validation
    if (path[0] != '/')
        return false;

    if (path.find("..") != std::string::npos)
        return false;

    return true;
}

bool Request::checkVersion(const std::string& version) const
{
	if (version != "HTTP/1.1")
	{
		std::cout << "wrong http version\n";
		std::cout << version << std::endl;
		return false;
	}
	return true;
}

int Request::parse(const std::string& buffer)
{
    std::string::size_type pos = buffer.find("\r\n\r\n");

    if (pos == std::string::npos)
        return 400;

    std::string header = buffer.substr(0, pos);
    std::string body = buffer.substr(pos + 4);

    std::cout << "header:\n" << header << std::endl;
    std::cout << "body:\n" << body << std::endl;

    std::vector<std::string> headerLines = split(header, "\r\n"); // store our lines

    // Request firstLine: GET / HTTP/1.1
    std::cout << "first line: " << headerLines[0] << std::endl;
    this->firstLine = split(headerLines[0], " ");

    if (this->firstLine.size() != 3)
        return 400;

    if (!checkMethod(this->firstLine[0]))
        return 501;
    this->method = this->firstLine[0];

    if (!checkPath(this->firstLine[1]))
        return 400;
    this->path = this->firstLine[1];

    if (!checkVersion(this->firstLine[2]))
        return 505;
    this->version = this->firstLine[2];

    // Request Headers
    for (size_t i = 1; i < headerLines.size(); i++)
    {
        std::cout << "headerLines[" << i << "]: \n";
        std::vector<std::string> key_value = split(headerLines[i], ": ");

        if (key_value.size() < 2)
            return 400;

        std::cout << "key: " << key_value[0] << std::endl;
        std::cout << "value: " << key_value[1] << std::endl;
        this->headers[key_value[0]] = key_value[1];
    }

    // Request Body
    this->body = body;
    std::cout << "Request has been read successfully\n";
    return 0;
}
