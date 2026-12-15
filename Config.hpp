#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <string>
#include <vector>

/*
enum ConfigError
{
    ERR_EMPTY_CONFIG,
    ERR_MISSING_SERVER_BLOCK,
    ERR_UNCLOSED_BRACE,
    ERR_UNKNOWN_DIRECTIVE,
    ERR_INVALID_PORT,
    ERR_MISSING_SEMICOLON
};
*/

struct LocationConfig
{
    std::string path;
    std::string root;
    bool autoindex;
    std::string index;
    std::vector<std::string> methods;

    LocationConfig(): path("/"), root("."), autoindex(false), index("index.html")
    {
        methods.push_back("GET");
    }
};

struct ServerConfig
{
    std::string addr;
    int port;
    size_t clientMaxBodySize;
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
