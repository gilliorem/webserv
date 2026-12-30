# PATTERNS

logic or programming patterns discovered while working on webserv.

## Process a string word by word
`std::string strToBeProcessed`
Key line:
`std::istringstream iss(strToBeProcessed)`: constructs an 'input string stream' object and *maintains an internal read cursor (position pointe)* 
this send the `strToBeProcessed` into the stream buffer (input)

`std::string word` individual temporary word (as we will process the input)
the reading/processing loop:
`while (iss >> word)
	// do something with word
`
Every time `iss >> word` executes:
- `iss` advances the read cursor until the next whitespace
- `iss` extracts every char into `word` until the next whitespace
- `iss` remember where it stops for later `is >> word` iteration.

## Split line by line

`std::string dataToProcess`
`std::string line`
using `std::ifstream file` or `std::string str`
whether it's a file or a string, we need to pipe it in a stream so that getline can process it.
`std::istringstream stream(dataToProcess)`
`while std::getline(stream, line)` this version of getline does not include the newline at the end. (the C POSIX `getline` version does.)

## The `Expected` class
The Expected class has a private constructor because it is its member functions that will instantiate the class. this is the constructor signature:
`Expected(const T& v, const std::string& msg, bool hasValue)`
The Expected constructor will construct a T. The first arugment has to be a const referene to that T v object in order to able to construct it and have it as a reference like the message. 
Later the sucess function will construct as follow:
`static Expected success(const T& v) { return Expected(v, "", true); }`
`static Expected fail(const std::string& errorMsg) { return Expected(T(), errorMsg, false); }`

parser call:
```c++
Expected parser()
{
	lines = getlines();
	if (lines.size() < 3)
		return Expected::fail("Error: conf file missing line")
	
	findColon = std::string::find.lines[1](":");
	port = std::atoi(lines[1].substr(findColon));	
	return Expected::success(Conf(port, lines[2]))
}
```

## Parse a file path
error, root and location values are all file paths that need to be parsed properly.
rules for parsing a file path:
- the string itself: has 2 size limits: the individual substring in between '/'(255) and the whole path(4096).  the character '/' is forbidden in the filename.
- it has to lead to a file
- the file must be openable
• 
	1. The string is not empty. - ok
	2. Total length is less than `PATH_MAX` (from <limits.h>). - ok
	3. Each segment between / characters is 255 bytes or fewer `NAME_MAX`. - split on / - count the len of each substrings - ok
	4. It contains no embedded null bytes (\0) or disallowed characters for your specific application (like .. directory traversal attempts). - ok


## Having getters in the Expected class
I first thought that having getters in the Expected class was useless as we are setting the values in the member functions `success()` and `fail()`. WRONG.
We need getters for our caller: the `main()` will need to check if the Expected values are correct, and it will need the port, the location.

main call:
```c++
Expected<Conf> res parse(argv[1]);
if (!res.success())
{
	std::cerr << res.error();
	return 1;
}
const Config& cfg = res.value();
std::cout << "Port: " << cfg.getPort() << "Location: " << cfg.getLocation() << std::endl;
```
Another main call:
```c++
auto res = ConfigParser::parse("server.conf") -> Expected<Conf>;
if (!res.is_success()) {
    std::cerr << "Error parsing configuration: " << res.error() << std::endl;
    return 1;
}
auto config = res.value() -> Conf;
```

## THE BARE MINIMUM CONFIG TO RUN A WEBSERV
For a server to run it just needs two elements (lines):
`listen 80` the port to listen to.
`root /var/www/` : the base filestystem

Without a port, the OS can't create the listening socket.
Without a base filesystem, the program doesnt not know what file read

## CONFIG Architecture: `Config` OWNS `ServerConfig`

A Config class is composed of one or multiple ServerConfig(s).
There is a vector of `ServerConfig` in `Config`

```c++
class Config
{
	private:
	std::vector<ServerConfig> serverConfigs
}
```
- Instead of having a Config enumerating each line object.
- I should have one General Context object `MainContext` and another `ServerContext`
- I can break it into different subojects `Error` `Root` `Listen` `Location`
- `ServerBegin` and `ServerEnd` should'nt even big stored as they will come up during the parsing.

it seems that those object `Error` `Root` `Listen` `Location` can all be represented in different data structure:
- a `Class` that will save the (most of the time) 2 strings (key and value) of the Object and parse out what need to be parsed like the specific error code for `Error`
- a `struct` that will just save the key and values pretending there is a higher level parser that will extract the key and value: the struct will just behave as a storage
- a `vector` of `std::string` or a `map` of `std::string` that will like the struct, just store the data that has been extracted out of the config file

The best choice seems to be the `class` as most we need to have individual parser for each object and each line - at a higher level we could read word by word and when reading that specific word, call the `static` parser and make the object.


## MORE VAR IN OUR CONFIG FILE
There a lot more variables that need to specified in the config file.
Those variable will be identify by the key or the first part of the key in an enum that will list them: something like
```c++
enum ConfigToken
{
	ERROR_TOK, // error_
	SERVER_BEG_TOK, // --//SERVER-BEGIN//--
	LISTEN_TOK, // listen
	LOCATION_TOK, // location
	SERVER_END_TOK, // --//SERVER-END//--
	ALLOWED_METHOD_TOK, // allowed_method
	REDIRECT_TOK, // rewrite
	CGI_TOK, // cgi_ext
	UPLOAD_TOK, // upload_store
	CLIENT_HEADER_TIMEOUT_TOK, // client_header_timeout
	SERVER_SENDBACK_TIMEOUT_TOK // send_timeout
}
```
And there might be more (one for `keepalive timeout` and another for `client_body_timeout`)

In my current logic, some of these `ConfigToken` will also be represented by a `class`: for those that do not just represent a separation word unlike `SERVER_BEG_TOK` and in the parsing logic, seeing one of these word would instantiate the object itself and parse the key and value properly and call another `Object::parse()` that it self, will call another `Object::parse()` until the whole file is parsed. I see how we could use recursion to solve this.

## THE COMPILE TIME RUN TIME ANALOGY
Parsing the config file can be seen as the compile time.
Starting the server loop using Config attributes can be seen as the runtime.
Startup / Configuration Phase: The program starts, reads webserv.conf, parses text into C++ objects, validates syntax, and builds your Config class. 

Runtime Phase (Runs forever until Ctrl+C): Once the configuration is loaded, the program enters its main while (running) loop. During this phase, the program reacts to live external events: new TCP connections, incoming HTTP bytes, CGI processes finishing, and socket write-readiness.

## Git Version control
Initial scenario: (Happening on PC)
I've written some changes in `conf_file_parser.cpp` in my PC. I *didn't push*.
I've written some changes in `conf_file_parser.cpp` in my MAC. I *pushed*.
I've realized that the version of the file that I want is the *PC* .

==> I have a *conflict* *I can't push nor pull from PC*
I can't `git pull` because I have uncomitted local changes that would be overwritten by origin/main (upstream branch(github))
I can't `git push` because the origin/main has a newer commit that the local PC doesn't have.

I need to commit all the uncommited files, so *git won't block the merge*
`git add -A && git commit -m "Save PC changes"` 
I run `git fetch origin` : (fetch will download the `parser.cpp` present in origin/main in the `.git`): *preserving the local files*
I will need to merge (go over each file version(MAC|PC)) and chose what change I want to go with.
Once I've made those changes, I can now merge: keep one version locally of the `conf_file_parser.cpp` (at this point, local and upstream is the same version)

There are two other files that I've made modifications on my MAC I do want to pull from the orgin/main `.gitignore` and `patterns.md`
I want to merge the files that I havent modified locally and keep the PC version for the file that has been modified both in origin and locally:
`git merge`:
solve conflict (modifying the temp file)

`git checkout HEAD -- conf_file_parser.cpp` is for us to keep only the local part and whipeout the mac changes.

`finally we need to commit push`

## Poll
waiting until 1 socket has data ready to read or ready to write

## Accept
(Listener socket): a new client is trying to connect: poll wakes up with:
creates a `Client` with a string requestBuff and a pfds

## Read and Buffer
Client has POLLIN (data ready to read): append whatever we can read using `recv()` and append it to
the requestBuffer
	`recv()` returns 0 or -1: client leaves: close fd, destruct client
	else if we havent read `\r\n\r\n` -> we keep reading (do nothing)
	if we read: \r\n\r\n: we create the parse the request and create the response



## Common mistakes
- overwritting variable e.g `poll`: (the listener fd with the client fd)
- not assigning var e.g `poll` events and revents of the new clientpfd no assigned

## Test cases
- half received client request:
`(
  printf "GET /index.html HTTP/1.1\r\n"
  sleep 2
  printf "Host: localhost:3490\r\n"
  sleep 2
  printf "\r\n"
) | nc localhost 3490
`
use telnet:
`telnet localhost 8080`
`GET / HTTP/1.1`<CR>
Wait 2 sec
`Host: localhost`<CR>
<CR> (press enter twice for the `\r\n`)

