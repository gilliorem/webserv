#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <iostream>
#include <string>
#include <vector>
#include <map>

struct LocationConfig
{
    std::string path;
    std::string root;
    bool autoindex;
    std::string index;
    int returnCode;
    std::string returnTarget;
    std::string uploadStore;
    std::map<std::string, std::string> cgiHandlers;
    std::vector<std::string> methods;

    LocationConfig(): path("/"), root("."), autoindex(false), index("index.html"), returnCode(0), returnTarget(""), uploadStore("")
    {
        methods.push_back("GET");
    }
};

struct ServerConfig
{
    std::string addr;
    int port;
    size_t clientMaxBodySize;
    std::map<int, std::string> errorPages;
    // One server can contain multiple locations
    std::vector<LocationConfig> locations;

    // Default values if omitted in config
    ServerConfig(): addr("localhost"), port(8080), clientMaxBodySize(1024 * 1024)
    {
    }
};

struct Config
{
    std::vector<ServerConfig> servers;
};

bool parser(const std::string& filePath, Config& conf);

#endif
