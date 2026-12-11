#include <iostream>
#include <unistd.h>     // write, close
#include "Request.hpp"
#include "Response.hpp"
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

bool Request::parse(char* buffer, int clientFd)
{
    std::vector<std::string> header_body = split(buffer, "\r\n\r\n");

    if (header_body.size() < 2)
    {
        close(clientFd);
        return false;
    }

    std::cout << "header:\n" << header_body[0] << std::endl;
    std::cout << "body:\n" << header_body[1] << std::endl;

    std::vector<std::string> headerLines = split(header_body[0], "\r\n"); // store our lines

    // Request firstLine: GET / HTTP/1.1
    std::cout << "first line: " << headerLines[0] << std::endl;
    this->firstLine = split(headerLines[0], " ");

    if (this->firstLine.size() != 3)
    {
        Response response(400, "");
        std::string message = response.generate();
        write(clientFd, message.c_str(), message.size()); // should not be here (not responsible for handling error case)
        close(clientFd);
        return false;
    }

    if (!checkMethod(this->firstLine[0]))
    {
        Response response(501, "");
        std::string message = response.generate();
        write(clientFd, message.c_str(), message.size());
        close(clientFd);
        return false;
    }
    this->method = this->firstLine[0];

    if (!checkPath(this->firstLine[1]))
    { 
        Response response(400, "Bad Request");
        std::string message = response.generate();
        write(clientFd, message.c_str(), message.size());
        close(clientFd);
        return false;
    }
    this->path = this->firstLine[1];

    if (!checkVersion(this->firstLine[2]))
    {
        Response response(505, "");
        std::string message = response.generate();
        write(clientFd, message.c_str(), message.size());
        close(clientFd);
        return false;
    }
    this->version = this->firstLine[2];

    // Request Headers
    for (size_t i = 1; i < headerLines.size(); i++)
    {
        std::cout << "headerLines[" << i << "]: \n";
        std::vector<std::string> key_value = split(headerLines[i], ": ");

        if (key_value.size() < 2)
        {
            Response response(400, "Bad Request");
            response.headers["Content-Type"] = "text/plain";

            std::string message = response.generate();
            write(clientFd, message.c_str(), message.size());
            close(clientFd);
            return false;
        }

        std::cout << "key: " << key_value[0] << std::endl;
        std::cout << "value: " << key_value[1] << std::endl;
        this->headers[key_value[0]] = key_value[1];
    }

    // Request Body
    this->body = header_body[1];
    std::cout << "Request has been read successfully\n";
    return true;
}
