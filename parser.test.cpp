#include "utils.hpp"
#include <map>
#include <cctype>
#include <string>
#include <vector>
#include <iostream>
#include <sstream>
#include <fstream>
#include <cstdio>

enum ConfigToken
{
    ERROR_TOK,
    SERVER_BEG_TOK,
    LISTEN_TOK,
    LOCATION_TOK,
    SERVER_END_TOK,
    ALLOWED_METHOD_TOK,
    REDIRECT_TOK,
    CGI_TOK,
    UPLOAD_TOK,
    CLIENT_HEADER_TIMEOUT_TOK,
    SERVER_SENDBACK_TIMEOUT_TOK
};

std::vector<std::string>getLinesFromFile(const std::string& filePath)
{
    std::vector<std::string> lines;
    std::ifstream file(filePath);
    std::string line;
    while (std::getline(file, line))
    {
        //std::cout << "line: " << line << std::endl;
        lines.push_back(line);
    }
    return lines;
}

std::vector<std::string> splitSocketAddr(const std::string &socketAddr)
{
    size_t findColon = socketAddr.find(":");
    std::vector<std::string> socketPair;
    std::string addr = socketAddr.substr(0, findColon);
    std::string port = socketAddr.substr(findColon + 1);
    std::cout << "addr: " << addr << std::endl;
    std::cout << "port: " << port << std::endl;
    socketPair.push_back(addr);
    socketPair.push_back(port);

    return socketPair;
}

std::vector<std::string>getWords(const std::string &line)
{
    std::vector<std::string> words;
    std::istringstream iss(line);
    std::string word;
    while (iss >> word)
    {
        //std::cout << "word: " << word << std::endl;
        words.push_back(word);
    }
    return words;
}

template <typename T>
class Expected
{
   private:
    T _value; // Config conf // 
    std::string _message;
    bool _hasValue;
    Expected (const T& v, const std::string& msg, bool hasV): _value(v), _message(msg), _hasValue(hasV) { }

   public:
    T& value()
    { return this->_value; }
    std::string& message()
    { return this->_message; }
    bool hasValue() 
    { return this->_hasValue; }
    static Expected success(const T& v)
    {
        return Expected(v, "", true);
    }
    static Expected fail(const std::string& errorMsg)
    {
        return Expected(T(), errorMsg, false); // instant construction-destruction for the v object
    }

};

// parse listen line
//  parse listenKey
//   parse listenValue
//    parse port

bool isDigitOnly(const std::string& str)
{
    if (str.empty()) return false;
    for (std::string::const_iterator it = str.begin(); it != str.end(); ++it)
    {
        unsigned c = static_cast<unsigned char>(*it);
        if (!std::isdigit(c))
            return false;
    }
    return true;
}

class Listen 
{
    public:
        std::vector<std::string> pair;
        std::string key;
        std::string value;

        std::string addr;
        std::string portStr;

        Listen():pair(0), key(""), value(""), addr("localhost"), portStr("80") { }
        static Expected<Listen> parser(const std::string &listenLine)
        {
            std::string listenKey = "";
            std::string listenValue = "";
            std::vector<std::string> listenPair = getWords(listenLine);
            std::string socketAddr = "";
            std::string socketPort = "";
            if (listenPair.size() != 2)
            {
                return Expected<Listen>::fail("The listen pair has not exactly 2 elements");
            }
            else 
            {
                listenKey = listenPair[0];
                listenValue = listenPair[1];
                
                std::vector<std::string> socketPair = splitSocketAddr(listenValue);
                socketAddr = socketPair[0];
                socketPort = socketPair[1]; 
            }
            Listen lst;
            lst.pair = listenPair;
            lst.key = listenKey;
            lst.value = listenValue;
            lst.addr = socketAddr;
            lst.portStr = socketPort;
            return Expected<Listen>::success(lst);
        }
};

bool isErrorCodeInRange(std::string errorNum)
{
	if (errorNum.empty())
		return false;
	std::vector<std::string> errorNumbers;

	errorNumbers.push_back("400");
	errorNumbers.push_back("403");
	errorNumbers.push_back("404");
	errorNumbers.push_back("500");
	errorNumbers.push_back("503");
	std::vector<std::string>::iterator it;
	for (it = errorNumbers.begin(); it != errorNumbers.end(); it++)
	{
		if (*it == errorNum)
			return true;
	}
	return false;
}

std::map<int, std::string> mapErrorNumber(int errorNumber, const std::string& errorPage)
{
	std::map<int, std::string> res;
	res[0] = errorNumber;
	res[1] = errorPage;

	return res;
}

class Error
{
    private:
    std::string _key;
    std::string _value;
	int _n;
    public:
    Error():_key("error 404"), _value("./www/error_page") {}
    static Expected<Error>parser(const std::string &errorLine)
    {
        Error errorCfg;
        std::vector<std::string> errorWords = getWords(errorLine);
        if (errorWords.size() != 3)
            return Expected<Error>::fail("The Error line should have three values");
        if (errorWords[0].find("error") == std::string::npos)
            return Expected<Error>::fail("'error' not found");
		if (isErrorCodeInRange(errorWords[1]) == false)
			return Expected<Error>::fail("Error code is out of range");
		errorCfg._key = errorWords[0] + errorWords[1];
		// if there is a duplicate, it just gets overwritten
		// map the error number with the .html page
		errorCfg._n = stoi98_stream(errorWords[1]);
		mapErrorNumber(errorCfg._n, errorWords[2]);
	return Expected<Error>::success(errorCfg);
		
    }
};

class Root
{
    
};

class Location
{

};

//identify token will check if the first word of the line is in the token list
//and will call the specific parsing function according to the specific token (link token with classes)
// 

bool identifyToken(const std::string& confLine, ConfigToken confTok)
{
    // can split the values of the confLine into a vector of strings and that would give us our Tokens
    // for this specific reason we will change the error_404 format to error 404 

    std::vector<std::string> confWords = getWords(confLine); // I don't know if I should name this var `tokenList` instead?
    std::vector<std::string>::iterator wordIt = confWords.begin();
    std::vector<std::string> tokens;
    while (wordIt != confWords.end())
    {
        if (*wordIt == "error")
            tokens.push_back(*wordIt);
        else if (*wordIt == "--//SERVER-BEGIN//--")
            tokens.push_back(*wordIt);
        else if (*wordIt == "listen")
            tokens.push_back(*wordIt);
        else if (*wordIt == "location")
            tokens.push_back(*wordIt);
        else if (*wordIt == "--//SERVER-END//--")
            tokens.push_back(*wordIt);
        else if (*wordIt == "allowed_method")
            tokens.push_back(*wordIt);
        else if (*wordIt == "rewrite")
            tokens.push_back(*wordIt);
        else if (*wordIt == "cgi_ext")
            tokens.push_back(*wordIt);
        else if (*wordIt == "upload_store")
            tokens.push_back(*wordIt);
        else if (*wordIt == "client_header_timeout")
            tokens.push_back(*wordIt);
        else if (*wordIt == "send_timeout")
            tokens.push_back(*wordIt);
        else
        {
            std::cout << "Error: " << *wordIt << " is not in the token list.\n";
            return false;
        }
	++wordIt;
    }

    wordIt = confWords.begin();
    while (wordIt != confWords.end())
    {
        switch(confTok)
        {
            case ERROR_TOK:
                Error::parser(*wordIt);
                break;
	    case SERVER_BEG_TOK:
		;
	    case LISTEN_TOK:
		Listen::parser(*wordIt);
	    case LOCATION_TOK:
		;//TODO
	    case SERVER_END_TOK:
		;//TODO		
	    case ALLOWED_METHOD_TOK:
		;//TODO
	    case REDIRECT_TOK:
		;//TODO
	    case CGI_TOK:
		;//TODO
	    case UPLOAD_TOK:
		;//TODO
	    case CLIENT_HEADER_TIMEOUT_TOK:
		;//TODO
	    case SERVER_SENDBACK_TIMEOUT_TOK:
		;//TODO
	}		
		wordIt++;
    }
    return true;
}

// the Config parser function must call the Serverconfig parser function which will call its parser function
class Config
{
	public:
        Error errorConfig;
		std::string rootLine;
		std::string serverBeginLine;
		std::string serverEndLine;
		std::string listenLine;
		std::string locationLine;

		Config():rootLine(""), serverBeginLine(""), serverEndLine("") {  }
		static Expected<Config> parseConfig(const std::string& filePath)
		{

            std::vector<std::string> confLines = getLinesFromFile(filePath);
            // process the vector line by line and identify the token
            std::vector<std::string>::iterator confLineIt = confLines.begin();
            while (confLineIt != confLines.end())
            {
				enum ConfigToken tok = ERROR_TOK;
                identifyToken(*confLineIt, tok);
                confLineIt ++;
            }
			Config cfg;
			return Expected<Config>::success(cfg);
		}
};

class ServerConfig
{
    private:
        int _port;
        std::string _location;
		std::string _root;
    public:
        ServerConfig():_port(0), _location(""){ }
        int port() { return this->_port; }
        std::string location() { return this->_location; }

        static Expected<ServerConfig> parser(const std::string &filePath)
        {
            std::vector<std::string> lines = getLinesFromFile(filePath); 
            if (lines.size() < 3)
            {
                return Expected<ServerConfig>::fail("Error: missing lines");
            }
            int pPort = -1;
            std::string pLocation = "";
            size_t listenPos=std::string::npos;
            for (std::vector<std::string>::iterator it = lines.begin(); it != lines.end(); ++it)
            {
                //std::cout << "*it:" << *it << std::endl;
                listenPos = (*it).find("listen");
                if (listenPos != std::string::npos)
                {
                    std::cout << "Found listen keyword" << std::endl;
                    std::string listenLine = *it;
                    Expected<Listen> resLstn = Listen::parser(listenLine);
                    Listen lstn = resLstn.value();
                    std::cout << "Lstn key: " << lstn.key << std::endl;
                    std::cout << "Lstn value: " << lstn.value << std::endl;
                    std::cout << "Lstn port addr: " << lstn.addr << std::endl;
                    std::cout << "Lstn port number: " << lstn.portStr << std::endl;
                    
                    if (!isDigitOnly(lstn.portStr))
                        return Expected<ServerConfig>::fail("Port number non-all digits");
                    if (stoi(lstn.portStr) < 0 || stoi(lstn.portStr)> 49152)
                        return Expected<ServerConfig>::fail("Port number is out of range");
                    pPort = stoi(lstn.portStr);
                    break;
                }
            }
            ServerConfig cfg;
            cfg._port = pPort;
            cfg._location = pLocation;
            return Expected<ServerConfig>::success(cfg);
        }
};

int main(int argc, char* argv[])
{

	if (argc != 2) { std::cout << "need valid file as an argument\n"; return 1; }
	Expected<Config> eCfg = Config::parser(argv[1]);
    Expected<ServerConfig> res = ServerConfig::parser(argv[1]);

    if (!res.hasValue())
    {
	    std::cerr << "Error parsing conf file:" << res.message() << std::endl;
    }

	Config cfg;
    ServerConfig sCfg = res.value();
    std::cout << "Port:" << sCfg.port() << std::endl;
    std::cout << "Location:" << sCfg.location() << std::endl;

    return 0;
}
