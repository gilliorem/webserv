#ifndef CGI_HPP
#define CGI_HPP

#include <string>
#include <map>
#include <vector>
#include <sys/types.h> // pid_t
#include "Request.hpp"

class CGI
{
    private:
        std::string _interpreter;
        std::string _scriptPath;
        std::string _scriptDir;
        std::string _scriptName;
        std::map<std::string, std::string> _env;
        std::vector<std::string> _envStrings;
        std::vector<char*> _envp;
        std::vector<char*> _argv;
        // _inputPipe[0] for CGI to read request body
        // _inputPipe[1] for Webserv to write request body
        int _inputPipe[2];
        // _outputPipe[0] for Webserv to read CGI output
        // _outputPipe[1] for CGI to write CGI output
        int _outputPipe[2];
        pid_t _pid;

        // Prevent accidental copying
        // CGI object owns file descriptors, copying it could result in two objects trying to close the same descriptors
        CGI(const CGI& other);
        CGI& operator=(const CGI& other);

        void splitScriptPath();
        void closeFd(int& fd);
        void closePipes();
        bool redirectChildIO();

    public:
        CGI(const std::string& interpreter, const std::string& scriptPath);
        ~CGI();
        
        void prepareEnv(const Request& request);
        void buildEnvp();
        void buildArgv();
        bool createPipes();
        bool start();
};

#endif
