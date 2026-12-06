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

struct ServerConfig
{
    std::string addr;
    int port;
    std::string root;
    bool autoindex;
    std::string index;

    // Default values if omitted in config
    ServerConfig(): addr("localhost"), port(8080), root("."), autoindex(false), index("index.html")
    {
    }
};

struct Config
{
    std::vector<ServerConfig> servers;
};

bool parser(const std::string& filePath, Config& conf);

#endif
