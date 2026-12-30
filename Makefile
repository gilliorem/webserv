# Compiler and parameters
CXX = c++
CXXFLAGS = -Wall -Wextra -Werror -std=c++98

# File name
NAME = webserv

# Mandatory Sources
SOURCES = main.cpp \
		  Server.cpp \
		  utils.cpp  \
		  conf_file_parser.cpp \
		  Response.cpp \
		  Request.cpp \
		  CGI.cpp \
		  Client.cpp
OBJECTS = $(SOURCES:.cpp=.o)
HEADERS = Server.hpp \
		  utils.hpp  \
		  Config.hpp \
		  Response.hpp \
		  Request.hpp \
		  CGI.hpp \
		  Client.hpp

# Rules
# Compile
all: $(NAME)

$(NAME): $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(OBJECTS) -o $(NAME)

# Compile each .cpp into .o
%.o: %.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Clean object files
clean: 
	rm -f $(OBJECTS) 

# Full clean / Clean object files and executable
fclean: clean
	rm -f $(NAME)

# Recompile everything
re: fclean all

.PHONY: all clean fclean re 
