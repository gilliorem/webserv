#include <iostream>
#include <sstream>     // std::istringstream
#include "Request.hpp"
#include "utils.hpp"

bool Request::checkMethod(const std::string& method) const
{
	if (method != "GET" && method != "POST" && method != "DELETE")
	{
		std::cout << "Wrong Method\n";
		return false;
	}
	return true;
}

bool Request::checkPath(const std::string& path) const
{
	if (path.empty() || path.length() > 1024)
	{
		std::cout << "Wrong Path\n";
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
		std::cout << "Wrong HTTP Version: " << version << std::endl;
		return false;
	}
	return true;
}

bool Request::parseContentLength(const std::string& value, size_t& length) const
{
    if (value.empty())
    {
        std::cout << "Wrong Length\n";
        return false;
    }

    for (size_t i = 0; i < value.size(); i++)
    {
        if (value[i] < '0' || value[i] > '9')
            return false;
    }

    std::istringstream iss(value);

    if (!(iss >> length) || !iss.eof())
        return false;

    return true;
}

int Request::parse(const std::string& buffer, size_t clientMaxBodySize)
{
    // Reset request data before parsing
    this->firstLine.clear();
    this->method.clear();
    this->path.clear();
    this->queryString.clear();
    this->version.clear();
    this->headers.clear();
    this->body.clear();

    std::string::size_type pos = buffer.find("\r\n\r\n");

    if (pos == std::string::npos)
        return -1;

    std::string header = buffer.substr(0, pos);
    std::string body = buffer.substr(pos + 4);

    std::cout << "header: " << header << std::endl;
    std::cout << "body: " << body << std::endl;

    std::vector<std::string> headerLines = split(header, "\r\n"); // store our lines

    // Request firstLine: GET / HTTP/1.1
    std::cout << "first line: " << headerLines[0] << std::endl;
    this->firstLine = split(headerLines[0], " ");

    if (this->firstLine.size() != 3)
        return 400;

    if (!checkMethod(this->firstLine[0]))
        return 501;
    this->method = this->firstLine[0];

    // /cgi-bin/hello.py?name=Remi&age=28
    std::string target = this->firstLine[1];
    std::string::size_type queryPos = target.find('?');

    if (queryPos == std::string::npos)
        this->path = target;
    else
    {
        this->path = target.substr(0, queryPos);
        this->queryString = target.substr(queryPos + 1);
    }

    if (!checkPath(this->path))
        return 400;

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

    std::map<std::string, std::string>::const_iterator it;

    it = this->headers.find("Content-Length");

    size_t contentLength = 0;

    if (it != this->headers.end())
    {
        if (!parseContentLength(it->second, contentLength))
                return 400;
    }

    std::cout << "Content-Length: " << contentLength << std::endl;
    std::cout << "Received body size: " << body.size() << std::endl;

    if (contentLength > clientMaxBodySize)
        return 413;

    // Incomplete // --> we need to read more (it's still valid)
    if (body.size() < contentLength)
        return -1;

    // Extra bytes
    if (body.size() > contentLength)
        return 400;

    // Request Body
    this->body = body;
    std::cout << "Request has been read successfully\n";
    return 0;
}
