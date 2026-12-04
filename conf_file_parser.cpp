#include <sstream>  // std::istringstream
#include <iostream> // std::cout, std::cerr
#include <fstream>  // std::ifstream
#include <vector>
#include <string>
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

struct ServerConfig
{
    std::string addr;
    int port;
    std::string root;

    ServerConfig(): addr("localhost"), port(8080), root(".")
    {
    }
};

class Config
{
	public:
        std::vector<ServerConfig> servers;

        /*
        std::vector<std::string> lines;
        std::vector<std::string> firstLine;
        std::string secondLine;
        std::vector<std::pair<std::string, std::string> > keyValuePair;
        std::string listenValue;
        std::string addr;
        int port;
        std::string root;
        std::string location;

        void getLines(const std::string& filePath)
        {
            std::ifstream file(filePath.c_str());	
            std::string line;

            while (std::getline(file, line))
                lines.push_back(line);
        }

        bool parseFirstLine()
        {
            std::cout << "First line: " << lines[0] << std::endl;
            // split by spaces 
            std::istringstream iss(lines[0]);
            std::string word;
            int wordCount = 0;
            while (iss >> word)
            {
                std::cout << "word: " << word << std::endl;
                wordCount ++;
                firstLine.push_back(word);
            }
            if (wordCount != 2)
            {
                std::cout << "Error parsing first line: incorrect number of words.\n";
                std::cout << "Word count: " << wordCount << std::endl;
                return false;
            }
            std::cout << "trimed first line: ";
            for (size_t i = 0; i < firstLine.size(); i++)
                std::cout << firstLine[i];
            std::cout << std::endl;
            if (firstLine[0] != "error_404")
            {
                std::cout << "Error parsing first line: incorrect error key\n";
                return false;
            }
            this->keyValuePair.push_back(std::make_pair(firstLine[0], firstLine[1]));
            std::cout << "first line pair:" << std::endl << "key: " << firstLine[0] << std::endl << "value: " << firstLine[1] << std::endl;
            // check error page file		
            return true;
        }
        bool parseMainContext()
        {
            if (parseFirstLine() == false)
                return false;
            return true;
        }
        bool parseSecondLine()
        {
            std::cout << "second line: " << this->lines[1];
            this->secondLine = this->lines[1];

            return true;
        }
        Config() {}

        Expected<Config> parser()
        {	
        }

        Config(const std::string &filePath)
        {
            this->keyValuePair; 
            this->fileContent = parseConfigLine(filePath);	
            this->listenValue = getValue(this->fileContent, "listen");
            this->root = getValue(this->fileContent, "root");
            this->location = getValue(this->fileContent, "location");
            std::size_t findPort = this->listenValue.find(":");
            if (findPort != std::string::npos)
            {
                this->addr = this->listenValue.substr(0, findPort);
                this->port = std::atoi(this->listenValue.substr(findPort+1).c_str());
            }
        }
        */
};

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

bool parseListen(const std::string& value, ServerConfig& server)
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

bool isConfigKey(const std::string& value)
{
    if (value == "--//SERVER_BEGIN//--" || value == "listen" || value == "root"
            || value == "location" || value == "--//SERVER_END//--")
        return true;
    return false;
}

bool parseRoot(const std::string& value, ServerConfig& server)
{
    if (value.empty() || isConfigKey(value))
        return false;

    server.root = value;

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
