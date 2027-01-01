#include <iostream>
#include "Server.hpp"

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
		std::cerr << "Only one server is supported\n";
		return 1;
	}

	const ServerConfig& serverConf = conf.servers[0];

	Server server(serverConf);

	if (!server.setup())
		return 1;

	// multi client test:
	// curl --parallel --parallel-max 5 "http://localhost:8080/client?[1-5]"

	server.run();

	return 0;
}
