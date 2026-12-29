#ifndef CGI_HPP
#define CGI_HPP

#include <string>
#include <map>
#include <vector>
#include <sys/types.h> // pid_t
#include "Request.hpp"
#include "Response.hpp"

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
        std::string _requestBody;
        size_t _bytesWritten;
        std::string _outputBuffer;
        bool _childExited;
        int _exitStatus;

        // Prevent accidental copying
        // CGI object owns file descriptors, copying it could result in two objects trying to close the same descriptors
        CGI(const CGI& other);
        CGI& operator=(const CGI& other);

        void splitScriptPath();
        void closeFd(int& fd);
        void closePipes();
        bool redirectChildIO();
        bool setNonBlocking();

    public:
        CGI(const std::string& interpreter, const std::string& scriptPath);
        ~CGI();
        
        int getInputFd() const;
        int getOutputFd() const;
        const std::string& getOutput() const;
        bool hasChildExited() const;
        bool hasChildSucceeded() const;

        void prepareEnv(const Request& request);
        void buildEnvp();
        void buildArgv();
        bool createPipes();
        bool isInputComplete() const;
        bool writeInput();
        bool isOutputComplete() const;
        bool readOutput();
        bool splitOutput(std::string& headers, std::string& body) const;
        bool parseHeaders(const std::string& rawHeaders, std::map<std::string, std::string>& headers, int& statusCode) const;
        bool buildResponse(Response& response) const;
        bool checkChildStatus();
        bool start();
};

#endif
