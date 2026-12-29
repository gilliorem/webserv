#include <netdb.h>
#include <sys/stat.h>   // stat, S_ISDIR, S_ISREG
#include <cstdio>       // std::remove
#include <sstream>	    // std::stringstream
#include <dirent.h>     // opendir, readdir, closedir
#include <fcntl.h>      // open, O_WRONLY, O_CREAT, O_EXCL
#include <sys/types.h>
#include <sys/uio.h>
#include <fstream>      // std::ifstream
#include <vector>
#include <string>
#include <cstring>
#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <poll.h>
#include <unistd.h>     // write, read, close
#include <map>
#include <cstdlib>	    // std::atoi
#include "utils.hpp"    // split
#include "Config.hpp"
#include "Response.hpp"
#include "Request.hpp"
#include "Client.hpp"

// Create sockets, accept clients, coordinate requests and responses
class Server
{
    public:
        int serverFd;
        int port;
        size_t clientMaxBodySize;
        std::map<int, std::string> errorPages;
        std::vector<LocationConfig> locations;

	//std::vector<struct pollfd> pfds; 
	//std::vector<Client> clients;

        Server(const ServerConfig& config); 
        ~Server();
        
        bool setup();
        void run();

        bool isAllowedMethod(const std::string& method, const LocationConfig& location) const;
        std::string buildAllowHeader(const LocationConfig& location) const;

    private:
        // Prevent copying an object that owns a socket
        Server(const Server&);
        Server& operator=(const Server&);

        const LocationConfig* findLocation(const std::string& path) const;
        std::string findCgiHandler(const std::string& path, const LocationConfig& location) const;
        std::string buildFilePath(const std::string& path, const LocationConfig& location) const;
        std::string buildUploadPath(const std::string& path, const LocationConfig& location) const;
        Response createErrorResponse(int statusCode) const;
        Response createRedirectResponse(const LocationConfig& location) const;
        Response handleGet(const Request& request, const LocationConfig& location) const;
        Response handlePost(const Request& request, const LocationConfig& location) const;
        Response handleDelete(const Request& request, const LocationConfig& location) const;
};

Server::Server(const ServerConfig& config): serverFd(-1), port(config.port), clientMaxBodySize(config.clientMaxBodySize), errorPages(config.errorPages), locations(config.locations)
{
}

Server::~Server()
{
    if (this->serverFd != -1)
        close(this->serverFd);
}

bool Server::setup()
{
	int yeah = 1;
	int status;
	struct addrinfo hints, *ai, *p;
	
	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE; // select the ip automatically. 

	std::stringstream ss;
	ss << this->port;
	std::string str = ss.str();
	status = getaddrinfo(NULL, str.c_str(), &hints, &ai);
	if (status != 0)
	{
		std::cerr << gai_strerror(status) << std::endl;
		exit(1);
	}
	for(p = ai; p != NULL; p = p->ai_next) 
	{
		this->serverFd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
		if (this->serverFd < 0)
		{ std::cerr << "error:socket\n"; exit(1); }
		fcntl(this->serverFd, F_SETFL, O_NONBLOCK);
		if (this->serverFd < 0) 
		{ std::cerr << "error getting the listener socket\n"; continue; }
		// Lose the pesky "address already in use" error message
		setsockopt(this->serverFd, SOL_SOCKET, SO_REUSEADDR, &yeah, sizeof(int));
		if (bind(this->serverFd, p->ai_addr, p->ai_addrlen) < 0) 
		{
			close(this->serverFd);
			continue;
		}
		break;
	}
	if (p == NULL)
	{ freeaddrinfo(ai); return false; }
	freeaddrinfo(ai);
	if (listen(this->serverFd, 10) == -1)
		return false;
	return true;
}

// bu dong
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

std::string Server::findCgiHandler(const std::string& path, const LocationConfig& location) const
{
    std::string::size_type pos = path.rfind('.');

    if (pos == std::string::npos)
        return "";

    std::string extension = path.substr(pos);

    std::map<std::string, std::string>::const_iterator it;

    it = location.cgiHandlers.find(extension);

    if (it == location.cgiHandlers.end())
        return "";

    return it->second;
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

std::string Server::buildUploadPath(const std::string& path, const LocationConfig& location) const
{
    if (location.uploadStore.empty())
        return "";

    std::string relativePath = path.substr(location.path.size());
    std::string uploadStore = location.uploadStore;

    if (uploadStore[uploadStore.size() - 1] != '/')
        uploadStore += "/";

    if (!relativePath.empty() && relativePath[0] == '/')
        relativePath.erase(0, 1);

    return uploadStore + relativePath;
}

// TODO: fix the path when click the file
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

    html << "<!DOCTYPE html>";
    html << "<html>";
    html << "<body>"; // style='background: black'>";
    html << "<h1 style=\"color: blue\">  Directory List</h1>";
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

Response Server::createErrorResponse(int statusCode) const
{
    Response response(statusCode, "");

    std::map<int, std::string>::const_iterator it;

    it = this->errorPages.find(statusCode);

    if (it != this->errorPages.end())
    {
        struct stat fileInfo;

        if (stat(it->second.c_str(), &fileInfo) == 0 && S_ISREG(fileInfo.st_mode))
        {
            std::ifstream file(it->second.c_str(), std::ios::binary);

            if (file.is_open())
            {
                std::stringstream buffer;
                buffer << file.rdbuf();

                if (!file.bad())
                {
                    response.body = buffer.str();
                    response.headers["Content-Type"] = "text/html";
                    return response;
                }
            }
        }
    }

    std::stringstream html;

    html << "<!DOCTYPE html>";
    html << "<html>";
    html << "<head>";
    html << "<title>" << statusCode << " " << response.getStatusText() << "</title>";
    html << "</head>";
    html << "<body>";
    html << "<h1>" << statusCode << " " << response.getStatusText() << "</h1>";
    html << "<hr>";
    html << "<p>webserv</p>";
    html << "</body>";
    html << "</html>";

    response.body = html.str();
    response.headers["Content-Type"] = "text/html";

    return response;
}

Response Server::createRedirectResponse(const LocationConfig& location) const
{
    Response response(location.returnCode, "");
    response.headers["Location"] = location.returnTarget;
    return response;
}

Response Server::handleGet(const Request& request, const LocationConfig& location) const
{
    // Build the filesystem path
    std::string filePath = buildFilePath(request.path, location);
    std::cout << "File path: " << filePath << std::endl;

    // Check whether the path exists
    struct stat fileInfo;

    // stat() retrives data about a file or directory and stores it in a struct stat
    if (stat(filePath.c_str(), &fileInfo) != 0)
        return createErrorResponse(404);
    
    // Handle directories and index files
    if (S_ISDIR(fileInfo.st_mode))
    {
        if (filePath[filePath.size() - 1] != '/')
            filePath += "/";

        std::string indexPath = filePath + location.index;
        struct stat indexInfo;

        // Check for regular file
        if (stat(indexPath.c_str(), &indexInfo) == 0 && S_ISREG(indexInfo.st_mode))
            filePath = indexPath;
        else if (location.autoindex)
        {
            std::string list;

            // Generate directory listings when auindex is enabled
            if (generateDirectoryList(filePath, list))
            {
                Response response(200, list);
                response.headers["Content-Type"] = "text/html";
                return response;
            }
            return createErrorResponse(403);
        }
        else
            return createErrorResponse(403);
    }
    else if (!S_ISREG(fileInfo.st_mode))
        return createErrorResponse(403);

    // Read static files and determine Content-Type
    // Use binary mode for all file types: .txt, .html, .css, .png, .jpg, .pdf, JavaScript
    std::ifstream file(filePath.c_str(), std::ios::binary);

    if (!file.is_open())
        return createErrorResponse(403);

    // Read the file buffer directly into a stringstream
    std::stringstream buffer;
    buffer << file.rdbuf();
    
    // Has the stream encountered a serious error?
    if (file.bad())
        return createErrorResponse(500);
    
    Response response(200, buffer.str());
    response.headers["Content-Type"] = getContentType(filePath);
    return response;
}

Response Server::handlePost(const Request& request, const LocationConfig& location) const
{
    // Build the filesystem path
    std::string filePath = buildUploadPath(request.path, location);

    if (filePath.empty())
        return createErrorResponse(403);

    if (filePath[filePath.size() - 1] == '/')
        return createErrorResponse(400);

    std::cout << "POST file path: " << filePath << std::endl;
    std::cout << "Body size: " << request.body.size() << std::endl;

    // Validate the upload destination
    // Validate parent directory
    std::string::size_type pos = filePath.rfind('/');
    std::string parentPath = filePath.substr(0, pos + 1);

    struct stat parentInfo;

    if (stat(parentPath.c_str(), &parentInfo) != 0 || !S_ISDIR(parentInfo.st_mode))
        return createErrorResponse(404);

    // Reject existing destinations
    struct stat fileInfo;

    // stat() retrives data about a file or directory and stores it in a struct stat
    if (stat(filePath.c_str(), &fileInfo) == 0)
        return createErrorResponse(409);

    // Write the request body
    // O_WRONLY: Open for writing only
    // O_CREAT: Create the file if it does not exist
    // O_EXCL: Fail if the file already exists, when combined with O_CREAT
    int fd = open(filePath.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0644);

    if (fd == -1)
        return createErrorResponse(500);

    size_t totalWritten = 0;

    while (totalWritten < request.body.size())
    {
        ssize_t bytesWritten = write(fd, request.body.c_str() + totalWritten, request.body.size() - totalWritten);

        if (bytesWritten <= 0)
        {
            close(fd);
            std::remove(filePath.c_str());
            return createErrorResponse(500);
        }

        totalWritten += bytesWritten;
    }

    if (close(fd) == -1)
    {
        std::remove(filePath.c_str());
        return createErrorResponse(500);
    }

    // 201 Created
    return Response(201, "");
}

Response Server::handleDelete(const Request& request, const LocationConfig& location) const
{
    // Build the filesystem path
    std::string filePath = buildFilePath(request.path, location);

    std::cout << "DELETE file path: " << filePath << std::endl;
    
    // Check whether the path exists
    struct stat fileInfo;

    // stat() retrives data about a file or directory and stores it in a struct stat
    if (stat(filePath.c_str(), &fileInfo) != 0)
        return createErrorResponse(404);
    
    // Reject directories and unsupported file types
    if (!S_ISREG(fileInfo.st_mode))
        return createErrorResponse(403);

    // Delete the file using std::remove()
    // Handle deletion errors
    if (std::remove(filePath.c_str()) != 0)
        return createErrorResponse(500);

    // 204 No Content: Successfully deleted, without a response body
    return Response(204, "");
}

/*
		const LocationConfig* location = findLocation(request.path);
		if (location == NULL)
		{
			Response response = createErrorResponse(404);
			std::string message = response.generate();
			write(clientFd, message.c_str(), message.size());
			close(clientFd);
			continue;
		}
		if (!isAllowedMethod(request.method, *location))
		{
			Response response = createErrorResponse(405);
			response.headers["Allow"] = buildAllowHeader(*location);
			std::string message = response.generate();
			write(clientFd, message.c_str(), message.size());
			close(clientFd);
			continue;
		}
		Response response = createErrorResponse(501);
		if (location->returnCode != 0)
			response = createRedirectResponse(*location);
		else if (request.method == "GET")
			response = handleGet(request, *location);
		else if (request.method == "POST")
			response = handlePost(request, *location);
		else if (request.method == "DELETE")
			response = handleDelete(request, *location);
		std::string message = response.generate();
		write(clientFd, message.c_str(), message.size());
		close(clientFd);
	}
}
*/

void Server::run()
{
	//int poll(struct pollfd *fds, nfds_t nfds, int timeout);
	//int ready; : the var that stores the poll return's value.
	std::vector<struct pollfd> pfds; // create our list of fds.
	struct pollfd serverPfd; // create one specific pollfd for the server (the listener) that we can't overwrite.
	serverPfd.fd = this->serverFd;
	pfds.push_back(serverPfd);
	pfds[0].events = POLLIN; // ready to read
	//std::vector<Client> clients;
	std::cout << "pollserver is waiting for connection...\n";
	while (true)
	{
		int poll_count = poll(&pfds[0], pfds.size(), 4);
		if (poll_count == -1)
		{
			std::cerr << "error: poll\n";
			exit(1);
		}
		// int accept (int sockfd, struct sockaddr *addr, socklen_t *addrlen);
		for (unsigned int i = 0; i < pfds.size(); i++)
		{
			if (pfds[i].revents & (POLLIN | POLLHUP)) // POLLIN is the event telling us that there is a new connection | POLLHUP is the event telling that the connection ended
			{
				if (pfds[i].fd == this->serverFd) // handle new connection
				{
					int newfd;
					newfd = accept(this->serverFd, NULL, NULL);	
					if (newfd == -1)
					{ std::cerr << "error: accept\n";  }
					else
					{
						struct pollfd clientPfd; // new pfds for our client
						clientPfd.fd = newfd; // we assign the fd
						std::cout << "new connection: on socket: " << pfds[i].fd << " !\n";
						std::cout << "we have: " << pfds.size() - 1 << " connections\n";
						clientPfd.events = POLLIN; // set the events to POLLIN (ready to read)
						clientPfd.revents = 0; // set the revents
						pfds.push_back(clientPfd); // new pfds goes into our pfds list
						//Client c(pfds, newfd);
						//clients.push_back(c);
						//c = clients[i];
						//clients.insert(clients.begin() + i, c);
						//clients.push_back(c);
					}
				}
				else // handle client data (request/response)
				{
					std::string requestBuffer; // this var need to be client dependant. 
					char buf[2048]; // buffer for client request 
					std::cout << "reading from socket " << pfds[i].fd << std::endl;
					ssize_t bytes_read = recv(pfds[i].fd, buf, sizeof buf, 0);
					//clients[i].addBytes(bytes_read);
					std::cout << "Received " << bytes_read << " bytes from client\n";
					int sender_fd = pfds[i].fd;
					//int sender_fd = clients[i].fd(); // so we can write back to the current client (pfds[i].fd) 
					if (bytes_read <= 0)
					{
						if (bytes_read == 0)
							std::cout << "socket " << sender_fd << " hung up\n"; // we reach end of file: nothing else to read for this client.
						else { std::cerr << "error: recv\n"; exit(1); } // bytes read is -1: there was an error with the file we are trying to read.
						close(pfds[i].fd); // close the current fd
						//pfds.pop_back(); // remove the the pfd from our pfds list
						pfds.erase(pfds.begin() + i); // remove the client that is done.
						//clients.erase(clients.begin() + i);	
					}
					else // we managed to read our client request
					{
						requestBuffer.append(buf, bytes_read);
						//clients[i].appendRequest(bytes_read, buf);
						//std::cout << "server received a request: " << "\"" << requestBuffer << "\"" <<" from client " << sender_fd << std::endl;

						// parse and validate request:
						Request request;
						//std::cout << "client's request: " << clients[i].request() << std::endl;
						int parseStatus = request.parse(requestBuffer, this->clientMaxBodySize);	
						if (parseStatus == -1)
						{
							//std::cerr << "Error parsing request\n";
							std::cout << "Keep reading...until... ?\n";
							close(pfds[i].fd);
							pfds.erase(pfds.begin() + i);
							continue;
						}
						if (parseStatus != 0)
						{
							Response response = createErrorResponse(parseStatus);
							std::string message = response.generate();
							send(pfds[i].fd, message.c_str(), message.length(), 0);
							close(pfds[i].fd);
							pfds.erase(pfds.begin() + i);
							clients.erase(clients.begin() + i);	
							continue;
						}
						const LocationConfig* location = findLocation(request.path); // why is it pointer ?
						if (location == NULL)
						{
							Response response = createErrorResponse(404);
							std::string message = response.generate();
							send(pfds[i].fd, message.c_str(), message.length(), 0);
							close(pfds[i].fd);
							clients.erase(clients.begin() + i);	
							continue;
						}
						if (!isAllowedMethod(request.method, *location))
						{
							Response response = createErrorResponse(405);
							response.headers["Allow"] = buildAllowHeader(*location); // ?
							std::string message = response.generate();
							send(pfds[i].fd, message.c_str(), message.length(), 0);
							clients.erase(clients.begin() + i);
							close(pfds[i].fd);
							pfds.erase(pfds.begin() + i);
							continue;
						}
						Response response = createErrorResponse(501);
						if (location->returnCode != 0)
							response = createRedirectResponse(*location);
						else if (request.method == "GET")
							response = handleGet(request, *location);
						else if (request.method == "POST")
							response = handlePost(request, *location);
						else if (request.method == "DELETE")
							response = handleDelete(request, *location);
						std::string message = response.generate();
						std::cout << "responding to client " << sender_fd << "..." << std::endl;
						send(pfds[i].fd, message.c_str(), message.length(), 0);
						close(pfds[i].fd);
						pfds.erase(pfds.begin() + i);
					}
				}
			}
		}
	}
}

/*
 * Keep a buffer per client in a map keyed by fd, so a half-received request survives until the next poll(). Append exactly bytes_read bytes. "Incomplete" means keep waiting, not close. */
// a map keyed by fd : 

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

    // multi client test:
    // curl --parallel --parallel-max 5 "http://localhost:8080/client?[1-5]"

    server.run();
    return 0;
}
