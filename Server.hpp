#ifndef SERVER_HPP
#define SERVER_HPP

#include <string>
#include <map>
#include <vector>
#include "Config.hpp"
#include "Response.hpp"
#include "Request.hpp"
#include "CGI.hpp"

class Server
{
    public:
        int serverFd;
        int port;
        size_t clientMaxBodySize;
        std::map<int, std::string> errorPages;
        std::vector<LocationConfig> locations;

        Server(const ServerConfig& config);
        ~Server();

        bool setup();
        void run();

        bool isAllowedMethod(const std::string& method, const LocationConfig& location) const;
        std::string buildAllowHeader(const LocationConfig& location) const;

    private:
        std::map<int, CGI*> _activeCgis;

        // Prevent copying an object that owns a socket
        Server(const Server& other);
        Server& operator=(const Server& other);

        const LocationConfig* findLocation(const std::string& path) const;
        std::string findCgiHandler(const std::string& path, const LocationConfig& location) const;
        int validateCgiScript(const std::string& scriptPath) const;
        CGI* startCgi(const Request& request, const LocationConfig& location, int& statusCode) const;
        std::string buildFilePath(const std::string& path, const LocationConfig& location) const;
        std::string buildUploadPath(const std::string& path, const LocationConfig& location) const;
        Response createErrorResponse(int statusCode) const;
        Response createRedirectResponse(const LocationConfig& location) const;
        Response handleGet(const Request& request, const LocationConfig& location) const;
        Response handlePost(const Request& request, const LocationConfig& location) const;
        Response handleDelete(const Request& request, const LocationConfig& location) const;
};

#endif
