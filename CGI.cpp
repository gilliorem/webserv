#include <sstream>  // std::stringstream
#include <unistd.h> // pipe, close, dup2, execve
#include <cstdlib>  // std::exit
#include <fcntl.h>  // fcntl, F_SETFL, O_NONBLOCK
#include "CGI.hpp"

CGI::CGI(const std::string& interpreter, const std::string& scriptPath): _interpreter(interpreter), _scriptPath(scriptPath), _pid(-1), _bytesWritten(0)
{
    _inputPipe[0] = -1;
    _inputPipe[1] = -1;
    _outputPipe[0] = -1;
    _outputPipe[1] = -1;
}

CGI::~CGI()
{
    closePipes();
}

int CGI::getInputFd() const
{
    return _inputPipe[1];
}

int CGI::getOutputFd() const
{
    return _outputPipe[0];
}

const std::string& CGI::getOutput() const
{
    return _outputBuffer;
}

void CGI::splitScriptPath()
{
    std::string::size_type pos = _scriptPath.rfind('/');

    if (pos == std::string::npos)
    {
        _scriptDir = ".";
        _scriptName = _scriptPath;
    }
    else
    {
        _scriptDir = _scriptPath.substr(0, pos + 1);
        _scriptName = _scriptPath.substr(pos + 1);
    }
}

void CGI::prepareEnv(const Request& request)
{
    _requestBody = request.body;
    _bytesWritten = 0;

    _env.clear();

    _env["REQUEST_METHOD"] = request.method;
    _env["QUERY_STRING"] = request.queryString;
    _env["SCRIPT_NAME"] = request.path;
    _env["SCRIPT_FILENAME"] = _scriptPath;
    _env["SERVER_PROTOCOL"] = request.version;
    _env["GATEWAY_INTERFACE"] = "CGI/1.1";

    std::stringstream ss;
    ss << request.body.size();
    _env["CONTENT_LENGTH"] = ss.str();

    std::map<std::string, std::string>::const_iterator it;
    it = request.headers.find("Content-Type");

    if (it != request.headers.end())
        _env["CONTENT_TYPE"] = it->second;
    else
        _env["CONTENT_TYPE"] = "";
}

void CGI::buildEnvp()
{
    _envStrings.clear();
    _envp.clear();

    std::map<std::string, std::string>::const_iterator it;

    for (it = _env.begin(); it != _env.end(); ++it)
        _envStrings.push_back(it->first + "=" + it->second);

    // const_cast to remove const and satisfy the function's parameter type
    for (size_t i = 0; i < _envStrings.size(); ++i)
        _envp.push_back(const_cast<char*>(_envStrings[i].c_str()));

    _envp.push_back(NULL);
}

void CGI::buildArgv()
{
    _argv.clear();

    _argv.push_back(const_cast<char*>(_interpreter.c_str()));
    _argv.push_back(const_cast<char*>(_scriptName.c_str()));
    _argv.push_back(NULL);
}

bool CGI::createPipes()
{
    if (pipe(_inputPipe) == -1)
        return false;

    if (pipe(_outputPipe) == -1)
    {
        closePipes();
        return false;
    }

    return true;
}

void CGI::closeFd(int& fd)
{
    if (fd != -1)
    {
        close(fd);
        fd = -1;
    }
}

void CGI::closePipes()
{
    closeFd(_inputPipe[0]);
    closeFd(_inputPipe[1]);
    closeFd(_outputPipe[0]);
    closeFd(_outputPipe[1]);
}

bool CGI::redirectChildIO()
{
    closeFd(_inputPipe[1]);
    closeFd(_outputPipe[0]);

    if (dup2(_inputPipe[0], STDIN_FILENO) == -1)
        return false;

    if (dup2(_outputPipe[1], STDOUT_FILENO) == -1)
        return false;

    closeFd(_inputPipe[0]);
    closeFd(_outputPipe[1]);

    return true;
}

bool CGI::setNonBlocking()
{
    if (fcntl(_inputPipe[1], F_SETFL, O_NONBLOCK) == -1)
        return false;

    if (fcntl(_outputPipe[0], F_SETFL, O_NONBLOCK) == -1)
        return false;

    return true;
}

bool CGI::isInputComplete() const
{
    return _bytesWritten == _requestBody.size();
}

bool CGI::writeInput()
{
    if (_inputPipe[1] == -1)
        return isInputComplete();

    ssize_t bytes = write(_inputPipe[1], _requestBody.c_str() + _bytesWritten, _requestBody.size() - _bytesWritten);

    if (bytes <= 0)
    {
        closeFd(_inputPipe[1]);
        return false;
    }

    _bytesWritten += bytes;

    if (isInputComplete())
        closeFd(_inputPipe[1]);

    return true;
}

bool CGI::isOutputComplete() const
{
    return _outputPipe[0] == -1;
}

bool CGI::readOutput()
{
    if (_outputPipe[0] == -1)
        return true;

    char buffer[4096];
    ssize_t bytes = read(_outputPipe[0], buffer, sizeof(buffer));

    if (bytes < 0)
    {
        closeFd(_outputPipe[0]);
        return false;
    }

    // EOF
    if (bytes == 0)
    {
        closeFd(_outputPipe[0]);
        return true;
    }

    _outputBuffer.append(buffer, bytes);

    return true;
}

bool CGI::start()
{
    splitScriptPath();
    buildArgv();
    buildEnvp();

    if (!createPipes())
        return false;

    if (!setNonBlocking())
    {
        closePipes();
        return false;
    }

    // Use fork to create a child process to execute the CGI script
    _pid = fork();

    // Failed to create a child process
    if (_pid == -1)
    {
        closePipes();
        return false;
    }

    // Child process pid == 0, execve() Python interpreter
    if (_pid == 0)
    {
        if (!redirectChildIO())
        {
            closePipes();
            std::exit(EXIT_FAILURE);
        }

        // Execute CGI script using execve()
        if (chdir(_scriptDir.c_str()) == -1)
            std::exit(EXIT_FAILURE);

        execve(_interpreter.c_str(), &_argv[0], &_envp[0]);
        std::exit(EXIT_FAILURE);
    }

    // Parent process pid > 0 (child's PID), continue Webserv
    closeFd(_inputPipe[0]);
    closeFd(_outputPipe[1]);

    if (isInputComplete())
        closeFd(_inputPipe[1]);

    return true;
}
