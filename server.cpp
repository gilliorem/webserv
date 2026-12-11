#include <sys/stat.h>   // stat, S_ISDIR
#include <dirent.h>     // opendir, readdir, closedir
#include <sys/types.h>
#include <sys/uio.h>
#include <fstream>      // std::ifstream
#include <vector>
#include <sstream>	    // std::stringstream
#include <string>
#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>     // write, read, close
#include <map>
#include <cstdlib>	    // std::atoi
#include "utils.hpp"    // split
#include "Config.hpp"
#include "Response.hpp"
#include "Request.hpp"

// Create sockets, accept clients, coordinate requests and responses
class Server
{
    public:
        int serverFd;
        int port;
        std::vector<LocationConfig> locations;

        Server(const ServerConfig& config); 
        ~Server();
        
        bool setup();
        void run();

        const LocationConfig* findLocation(const std::string& path) const;
        std::string buildFilePath(const std::string& path, const LocationConfig& location) const;
        bool isAllowedMethod(const std::string& method, const LocationConfig& location) const;
        std::string buildAllowHeader(const LocationConfig& location) const;

    // Prevent copying an object that owns a socket
    private:
        Server(const Server&);
        Server& operator=(const Server&);
};

Server::Server(const ServerConfig& config): serverFd(-1), port(config.port), locations(config.locations)
{
}

Server::~Server()
{
    if (this->serverFd != -1)
        close(this->serverFd);
}

// socket -> bind -> listen
bool Server::setup()
{
    this->serverFd = socket(AF_INET, SOCK_STREAM, 0); // create socket

    if (this->serverFd == -1)
    {
        std::cerr << "Socket creation failed\n";
        return false;
    }

    // int bind(int socket, const struct sockaddr *address, socklen_t address_len);
	struct sockaddr_in address;
	address.sin_family = AF_INET;
	address.sin_port = htons(this->port);
	address.sin_addr.s_addr = INADDR_ANY;

	if (bind(this->serverFd, reinterpret_cast<struct sockaddr*>(&address), sizeof(address)) == -1)
	{
		std::cerr << "Bind failed\n";
		return false;
	}

	if (listen(this->serverFd, SOMAXCONN) == -1)
	{
		std::cerr << "Listen failed\n";
		return false;
	}

	std::cout << "Listening on port:" << this->port << std::endl;
    return true;
}

bool isDirectory(const std::string& path)
{ 
    struct stat fileInfo;

    // stat() retrives data about a file or directory and stores it in a struct stat
    if (stat(path.c_str(), &fileInfo) != 0)
        return false;

    return S_ISDIR(fileInfo.st_mode);
}

bool generateDirectoryList(const std::string& path, std::string& content)
{
    std::cout << "Open a directory: " << path << std::endl;

    // Open a directory
    DIR* dir = opendir(path.c_str());

    if (dir == NULL)
    {
        std::cout << "opendir failed\n";
        return false;
    }

    std::cout << "opendir succeeded\n";

    std::stringstream html;

    html << "<html>";
    html << "<body>";
    html << "<h1>Directory List</h1>";
    html << "<ul>";

    struct dirent* entry;

    // Read the directory entry
    entry = readdir(dir);

    while (entry != NULL)
    {
        // entry name
        std::string name = entry->d_name;

        if (name != "." && name != "..")
            html << "<li><a href=\"" << name << "\">" << name << "</a></li>";

        entry = readdir(dir);
    }

    html << "</ul>";
    html << "</body>";
    html << "</html>";

    // Close the directory
    closedir(dir);

    content = html.str();

    return true;
}

// Can use binary mode for all file types: .txt, .html, .css, .png, .jpg, .pdf
bool readFile(const std::string& path, std::string& content)
{
    std::ifstream file(path.c_str(), std::ios::binary);

    if (!file)
        return false;

    // Read the file buffer directly into a stringstream
    std::stringstream buffer;
    buffer << file.rdbuf();
    
    if (file.bad())
        return false;

    // Store the stream content into a single string variable
    content = buffer.str();

    return true;
}

// Content-Type: HTML, CSS, JS, PNG, JPG, TXT
std::string getContentType(const std::string& path)
{
    std::string::size_type pos = path.rfind('.');

    if (pos == std::string::npos)
        return "application/octet-stream";

    std::string extension = path.substr(pos);

    if (extension == ".html" || extension == ".htm")
        return "text/html";
    if (extension == ".css")
        return "text/css";
    if (extension == ".js")
        return "text/javascript";
    if (extension == ".txt")
        return "text/plain";
    if (extension == ".json")
        return "application/json";
    if (extension == ".png")
        return "image/png";
    if (extension == ".jpg" || extension == ".jpeg")
        return "image/jpeg";
    if (extension == ".gif")
        return "image/gif";
    if (extension == ".svg")
        return "image/svg+xml";
    if (extension == ".pdf")
        return "application/pdf";

    return "application/octet-stream";
}

void Server::run()
{
	while (true)
	{
		int clientFd = accept(this->serverFd, NULL, NULL);
		if (clientFd == -1)
		{
			std::cerr << "Accept failed\n";
            continue;
		}

		char buffer[1024]; 
		ssize_t bytes_read = read(clientFd, buffer, sizeof(buffer) - 1); // read request 

		if (bytes_read == -1)
		{
			std::cerr << "Read error\n";
			close(clientFd);
			continue ;
		}
		else if (bytes_read == 0)
		{
			std::cout << "client closed connection\n";
			close(clientFd);
			continue;
		}
		else
		{
			buffer[bytes_read] = '\0';
			std::cout << "Request:\n" << buffer << std::endl;
			std::cout << "End of request\n";
		}

		// check request buffer
		Request request;
        int parseStatus = request.parse(std::string(buffer, bytes_read));

        if (parseStatus != 0)
        {
            Response response(parseStatus, "");
            std::string message = response.generate();

            write(clientFd, message.c_str(), message.size());
            close(clientFd);
            continue;
        }

        const LocationConfig* location = findLocation(request.path);

        if (location == NULL)
        {
            Response response(404, "Not Found");
            response.headers["Content-Type"] = "text/plain";

            std::string message = response.generate();
            write(clientFd, message.c_str(), message.size());
            close(clientFd);
            continue;
        }

        if (!isAllowedMethod(request.method, *location))
        {
            Response response(405, "Method Not Allowed");
            response.headers["Content-Type"] = "text/plain";
            response.headers["Allow"] = buildAllowHeader(*location);

            std::string message = response.generate();
            write(clientFd, message.c_str(), message.size());
            close(clientFd);
            continue;
        }

        std::string filePath = buildFilePath(request.path, *location);
        std::string content;

        std::cout << "File path: " << filePath << std::endl;

        if (isDirectory(filePath))
        {
            std::string indexPath = filePath;

            if (indexPath[indexPath.size() - 1] != '/')
                indexPath += "/";

            indexPath += location->index;

            if (readFile(indexPath, content))
                filePath = indexPath;
            else
            {
                std::string list;

                if (location->autoindex && generateDirectoryList(filePath, list))
                {
                    Response response(200, list);
                    response.headers["Content-Type"] = "text/html";

                    std::string message = response.generate();
                    write(clientFd, message.c_str(), message.size());
                    close(clientFd);
                    continue;
                }

                Response response(403, "Forbidden");
                response.headers["Content-Type"] = "text/plain";

                std::string message = response.generate();
                write(clientFd, message.c_str(), message.size());
                close(clientFd);
                continue;
            }
        }

        if (!readFile(filePath, content))
        {
            Response response(404, "Not Found");
            response.headers["Content-Type"] = "text/plain";

            std::string message = response.generate();
            write(clientFd, message.c_str(), message.size());
        }
        else
        {
		    Response response(200, content);
            response.headers["Content-Type"] = getContentType(filePath);

            std::string message = response.generate();
            write(clientFd, message.c_str(), message.size());
        }

		close(clientFd);
    }
}

const LocationConfig* Server::findLocation(const std::string& path) const
{
    const LocationConfig* best = NULL;

    for (size_t i = 0; i < this->locations.size(); i++)
    {
        const LocationConfig& location = this->locations[i];

        if (location.path == "/" || path == location.path || path.find(location.path + "/") == 0)
        {
            if (best == NULL || location.path.size() > best->path.size())
                best = &location;
        }
    }

    return best;
}

std::string Server::buildFilePath(const std::string& path, const LocationConfig& location) const
{
    std::string relativePath = path.substr(location.path.size());
    std::string locationRoot = location.root;

    if (locationRoot[locationRoot.size() - 1] != '/')
        locationRoot += "/";

    if (!relativePath.empty() && relativePath[0] == '/')
        relativePath.erase(0, 1);

    return locationRoot + relativePath;
}

bool Server::isAllowedMethod(const std::string& method, const LocationConfig& location) const
{
    for (size_t i = 0; i < location.methods.size(); i++)
    {
        if (method == location.methods[i])
            return true;
    }

    return false;
}

std::string Server::buildAllowHeader(const LocationConfig& location) const
{
    std::string result;

    for (size_t i = 0; i < location.methods.size(); i++)
    {
        result += location.methods[i];
        
        if (i != location.methods.size() - 1)
            result += ", ";
    }

    return result;
}

int main(int argc, char* argv[])
{
	if (argc != 2)
	{
		std::cerr << "Usage: ./webserv <config_file>\n";
		return 1;
	}

	Config conf;

    if (!parser(argv[1], conf))
        return 1;

    if (conf.servers.size() != 1)
    {
        std::cerr << "Currently only one server is supported\n";
        return 1;
    }

	//std::string macRoot = "/Users/regilliot/code/forty-two/webserv";
	//std::string root = "/home/regillio/Desktop/webserv";
    //std::string macRoot = "/Users/chenyuchi/CommonCore/webserv";
    //std::string root = "/home/yucchen/CommonCore/webserv";
    //std::string root = ".";

    const ServerConfig& serverConf = conf.servers[0];

    Server server(serverConf);

    if (!server.setup())
        return 1;

    server.run();

    return 0;
}
