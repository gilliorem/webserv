#include <sstream>  // std::istringstream
#include <iostream> // std::cout, std::cerr
#include <fstream>  // std::ifstream
#include <vector>
#include <string>
#include "Config.hpp"
//#include <cstdio>
//#include <map>
//#include "utils.hpp"

/* the config class is responsible for parsing the config file:
 * it will make sure the file exist with all the required information 
 * it will save those info in the `fileContent` vector that will later been use to construct a Request */
/* the `fileContent` will save a list of mapped information such as
 * listen port {key value} 
 * 
 */

// In C++98, >> can be interpreted as the right-shift operator
/*
std::vector<std::map<std::string, std::string> > parseConfigLine(const std::string &filePath)
{
	std::vector<std::map<std::string, std::string> > linesKeyValue;
	std::string line;
	std::ifstream file(filePath.c_str());
	std::map<std::string, std::string> keyValue;

    while (std::getline(file, line, '\n'))
	{
		if (line.length() > 1)
		{
			std::vector<std::string> lineContent = split(line, " ");
			if (lineContent.size() > 1)
				keyValue[lineContent[0]] = lineContent[1];
		}
	}

	linesKeyValue.push_back(keyValue);

	return linesKeyValue;
}

bool isWord(std::vector<std::string> &fileContent, const std::string& word)
{
	for (std::vector<std::string>::iterator it = fileContent.begin(); it != fileContent.end(); it++)
	{
		if (*it == word)
			return true;
	}
	return false;
}

template<typename T>
class Expected
{
	private:
		std::string _message;
		T _value;
		bool _hasValue;
		Expected(){}
	public:
		

};
*/

bool checkServerBlocks(const std::vector<std::string>& fileContent)
{
    bool inServer = false;
    int serverCount = 0;

    for (size_t i = 0; i < fileContent.size(); i++)
    {
        if (fileContent[i] == "--//SERVER_BEGIN//--")
        {
            if (inServer)
            {
                std::cerr << "Error: Nested server block\n";
                return false;
            }

            inServer = true;
            serverCount++;
        }
        else if (fileContent[i] == "--//SERVER_END//--")
        {
            if (!inServer)
            {
                std::cerr << "Error: Unexpected server end\n";
                return false;
            }

            inServer = false;
        }
    }

    if (inServer)
    {
        std::cerr << "Error: Unclosed server block\n";
        return false;
    }

    if (serverCount == 0)
    {
        std::cerr << "Error: No server block\n";
        return false;
    }

    return true;
}

static bool parseListen(const std::string& value, ServerConfig& server)
{
    size_t pos = value.find(':');

    if (pos == std::string::npos)
        return false;

    std::string addr = value.substr(0, pos);
    std::string portStr = value.substr(pos + 1);

    if (addr.empty() || portStr.empty())
        return false;

    for (size_t i = 0; i < portStr.size(); i++)
    {
        if (portStr[i] < '0' || portStr[i] > '9')
            return false;
    }

    int port;
    std::istringstream iss(portStr);

    if (!(iss >> port) || !iss.eof() || port <= 0 || port > 65535)
        return false;

    server.addr = addr;
    server.port = port;

    return true;
}

static bool parseClientMaxBodySize(const std::string& value, ServerConfig& server)
{
    if (value.empty())
        return false;

    for (size_t i = 0; i < value.size(); i++)
    {
        if (value[i] < '0' || value[i] > '9')
            return false;
    }

    size_t clientMaxBodySize;
    std::istringstream iss(value);

    if (!(iss >> clientMaxBodySize) || !iss.eof())
        return false;

    server.clientMaxBodySize = clientMaxBodySize;
    return true;
}

static bool isConfigKey(const std::string& value)
{
    if (value == "--//SERVER_BEGIN//--" || value == "listen" || value == "client_max_body_size"
            || value == "error_page" || value == "root" || value == "upload_store"
            || value == "location" || value == "autoindex" || value == "index"
            || value == "return" || value == "methods" || value == "--//SERVER_END//--")
        return true;

    return false;
}

static bool parseErrorPage(const std::string& code, const std::string& path, ServerConfig& server)
{
    if (code.size() != 3)
        return false;

    for (size_t i = 0; i < code.size(); i++)
    {
        if (code[i] < '0' || code[i] > '9')
            return false;
    }

    int statusCode;
    std::istringstream iss(code);

    if (!(iss >> statusCode) || !iss.eof())
        return false;

    if (statusCode < 400 || statusCode > 599)
        return false;

    if (path.empty() || isConfigKey(path))
        return false;

    server.errorPages[statusCode] = path;

    return true;
}

static bool parseRoot(const std::string& value, ServerConfig& server)
{
    if (value.empty() || isConfigKey(value))
        return false;

    if (server.locations.empty())
        return false;

    server.locations.back().root = value;

    return true;
}

static bool parseUploadStore(const std::string& value, ServerConfig& server)
{
    if (value.empty() || isConfigKey(value))
        return false;

    if (server.locations.empty())
        return false;

    server.locations.back().uploadStore = value;

    return true;
}

static bool parseAutoindex(const std::string& value, ServerConfig& server)
{
    if (server.locations.empty())
        return false;

    if (value == "on")
        server.locations.back().autoindex = true;
    else if (value == "off")
        server.locations.back().autoindex = false;
    else
        return false;

    return true;
}

static bool parseIndex(const std::string& value, ServerConfig& server)
{
    if (value.empty() || isConfigKey(value))
        return false;

    if (server.locations.empty())
        return false;

    server.locations.back().index = value;

    return true;
}

bool isValidMethod(const std::string& value)
{
    if (value == "GET" || value == "POST" || value == "DELETE")
        return true;

    return false;
}

static bool parseMethods(const std::vector<std::string>& fileContent, size_t& i, ServerConfig& server)
{
    if (server.locations.empty())
        return false;

    std::vector<std::string> methods;

    while (i + 1 < fileContent.size() && !isConfigKey(fileContent[i + 1]))
    {
        if (!isValidMethod(fileContent[i + 1]))
            return false;

        methods.push_back(fileContent[i + 1]);
        i++;
    }

    if (methods.empty())
        return false;

    server.locations.back().methods = methods;

    return true;
}

static bool parseReturn(const std::string& code, const std::string& target, ServerConfig& server)
{
    if (server.locations.empty())
        return false;

    int statusCode;

    // 301 Moved Permanently, 302 Found
    if (code == "301")
        statusCode = 301;
    else if (code == "302")
        statusCode = 302;
    else
        return false;

    if (target.empty() || isConfigKey(target))
        return false;

    server.locations.back().returnCode = statusCode;
    server.locations.back().returnTarget = target;

    return true;
}

bool parseLocation(const std::string& value, ServerConfig& server)
{
    if (value.empty() || value[0] != '/')
        return false;

    LocationConfig location;

    location.path = value;
    server.locations.push_back(location);

    return true;
}

bool parseServerBlocks(const std::vector<std::string>& fileContent, Config& conf)
{
    ServerConfig server;
    bool inServer = false;

    for (size_t i = 0; i < fileContent.size(); i++)
    {
        if (fileContent[i] == "--//SERVER_BEGIN//--")
        {
            server = ServerConfig();
            inServer = true;
        }
        else if (inServer && fileContent[i] == "listen")
        {
            if (i + 1 >= fileContent.size())
                return false;

            if (!parseListen(fileContent[i + 1], server))
            {
                std::cerr << "Error: Invalid listen value\n";
                return false;
            }

            i++;
        }
        else if (inServer && fileContent[i] == "client_max_body_size")
        {
            if (i + 1 >= fileContent.size())
                return false;

            if (!parseClientMaxBodySize(fileContent[i + 1], server))
            {
                std::cerr << "Error: Invalid client_max_body_size value\n";
                return false;
            }

            i++;
        }
        else if (inServer && fileContent[i] == "error_page")
        {
            if (i + 2 >= fileContent.size())
                return false;

            if (!parseErrorPage(fileContent[i + 1], fileContent[i + 2], server))
            {
                std::cerr << "Error: Invalid error_page value\n";
                return false;
            }

            i = i + 2;
        }
        else if (inServer && fileContent[i] == "location")
        {
            if (i + 1 >= fileContent.size())
                return false;

            if (!parseLocation(fileContent[i + 1], server))
            {
                std::cerr << "Error: Invalid location value\n";
                return false;
            }

            i++;
        }
        else if (inServer && fileContent[i] == "root")
        {
            if (i + 1 >= fileContent.size())
                return false;
            
            if (!parseRoot(fileContent[i + 1], server))
            {
                std::cerr << "Error: Invalid root value\n";
                return false;
            }

            i++;
        }
        else if (inServer && fileContent[i] == "upload_store")
        {
            if (i + 1 >= fileContent.size())
                return false;

            if (!parseUploadStore(fileContent[i + 1], server))
            {
                std::cerr << "Error: Invalid upload_store value\n";
                return false;
            }

            i++;
        }
        else if (inServer && fileContent[i] == "autoindex")
        {
            if (i + 1 >= fileContent.size())
                return false;
            
            if (!parseAutoindex(fileContent[i + 1], server))
            {
                std::cerr << "Error: Invalid autoindex value\n";
                return false;
            }

            i++;
        }
        else if (inServer && fileContent[i] == "index")
        {
            if (i + 1 >= fileContent.size())
                return false;
            
            if (!parseIndex(fileContent[i + 1], server))
            {
                std::cerr << "Error: Invalid index value\n";
                return false;
            }

            i++;
        }
        else if (inServer && fileContent[i] == "return")
        {
            if (i + 2 >= fileContent.size())
                return false;

            if (!parseReturn(fileContent[i + 1], fileContent[i + 2], server))
            {
                std::cerr << "Error: Invalid return value\n";
                return false;
            }

            i = i + 2;
        }
        else if (inServer && fileContent[i] == "methods")
        {
            if (!parseMethods(fileContent, i, server))
            {
                std::cerr << "Error: Invalid methods value\n";
                return false;
            }
        }
        else if (fileContent[i] == "--//SERVER_END//--")
        {
            conf.servers.push_back(server);
            inServer = false;
        }
    }

    return true;
}

bool parser(const std::string& filePath, Config& conf)
{
    /*
	Expected <std::string>expectedConfig(config);
	bool error = false;

	// PARTS
	std::string serverBeg = "--//SERVER_BEGIN//--";
	std::string serverEnd = "--//SERVER_END//--";

	int parts = 2;
	std::vector<std::string>partWords;
	partWords.push_back(serverBeg);
	partWords.push_back(serverEnd);

	// GENERAL VARS
	int mainVars = 3;
	std::string error_page = "error_404";

	std::string macPath = "/Users/regilliot/code/forty_two/webserv/www/";
	std::string linuxPath = "/home/regillio/Desktop/webserv/www/";
	std::string errorPagePath = linuxPath + "errorPage/";

	// SERVER VARS
	int serverVars = 2;

	// KEYS
	std::string location = "location";
	std::string localhost = "localhost";

	// VALUES
	std::string port;
	std::string locationPath = "";

	#ifndef MAC
		errorPagePath = macPath + "errorPage/";
	#endif

	errorPagePath = linuxPath + "errorPage/";
	*/

    std::vector<std::string> fileContent;
	std::string fileWord;
	std::ifstream file(filePath.c_str());

    if (!file.is_open())
    {
        std::cerr << "Error: Cannot open config file: " << filePath << std::endl;
        return false;
    }

	/* Read all tokens, reading the file word by word (`>>` split on spaces) */
	while (file >> fileWord)
		fileContent.push_back(fileWord);

    if (!checkServerBlocks(fileContent))
        return false;

    if (!parseServerBlocks(fileContent, conf))
        return false;

    return true;
	//return Expected<T>(config);
}

/*
void printParsedFile(std::vector<std::map<std::string, std::string> > &linesKeyValue)
{
	for (std::vector<std::map<std::string, std::string> >::iterator it = linesKeyValue.begin(); it != linesKeyValue.end(); it++)
	{
		for (std::map <std::string, std::string>::iterator mapIt = (*it).begin(); mapIt != (*it).end(); mapIt++)
		{
			std::cout << "key:" << mapIt->first << "|value:" << mapIt->second << std::endl;
		}
	}
}

std::string getValue(std::vector<std::map<std::string, std::string> > &linesKeyValue, const std::string &key)
{
	for (std::vector<std::map<std::string, std::string> >::iterator it = linesKeyValue.begin(); it != linesKeyValue.end(); it++)
	{
		for (std::map <std::string, std::string>::iterator mapIt = (*it).begin(); mapIt != (*it).end(); mapIt++)
		{
			if (mapIt->first == key)
				return mapIt->second;
		}
	}
	//return defaultValue(key);
	return "default";
}
*/

/*
int main(int argc, char** argv)
{
    if (argc != 2)
    {
        std::cerr << "Usage: ./webserv <config_file>\n";  
        return 1;
    }
        
	Config conf;
	
    if(!parser(argv[1], conf))
        return 1;

    std::cout << "Configuration check passed\n";
    std::cout << "Number of servers: " << conf.servers.size() << std::endl;

    for (size_t i = 0; i < conf.servers.size(); i++)
    {
        std::cout << "Server " << i + 1 << std::endl;
        std::cout << "Address: " << conf.servers[i].addr << std::endl;
        std::cout << "Port: " << conf.servers[i].port << std::endl;
        std::cout << "Root: " << conf.servers[i].root << std::endl;
    }

    return 0;
}
*/
