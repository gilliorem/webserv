#include <sstream>      // std::stringstream
#include "Response.hpp"

Response::Response(int statusCode, const std::string& body): statusCode(statusCode), body(body)
{
}

std::string Response::getStatusText() const
{
    if (this->statusCode == 200)
        return "OK";
    if (this->statusCode == 201)
        return "Created";
    if (this->statusCode == 204)
        return "No Content";
    if (this->statusCode == 301)
        return "Moved Permanently";
    if (this->statusCode == 302)
        return "Found";
    if (this->statusCode == 400)
        return "Bad Request";
    if (this->statusCode == 403)
        return "Forbidden";
    if (this->statusCode == 404)
        return "Not Found";
    if (this->statusCode == 405)
        return "Method Not Allowed";
    if (this->statusCode == 409)
        return "Conflict";
    if (this->statusCode == 413)
        return "Content Too Large";
    if (this->statusCode == 500)
        return "Internal Server Error";
    if (this->statusCode == 501)
        return "Not Implemented";
    if (this->statusCode == 505)
        return "HTTP Version Not Supported";

    return "Unknown";
}

std::string Response::generate()
{
    std::string response;

    std::stringstream ss;
    ss << statusCode;

    std::stringstream ssSize;
    ssSize << body.size();

    response += "HTTP/1.1 " + ss.str() + " " + getStatusText() + "\r\n";

    if (this->statusCode != 204)
        response += "Content-Length: " + ssSize.str() + "\r\n";
    
    for (std::map<std::string, std::string>::const_iterator it = headers.begin(); it != headers.end(); ++it)
        response += it->first + ": " + it->second + "\r\n";
    
    response += "\r\n";
    
    if (this->statusCode != 204)
        response += body;

    return response;
}
