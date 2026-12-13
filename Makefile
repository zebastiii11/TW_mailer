CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pedantic -g

SERVER_FILES = server.cpp commands.cpp mailbox.cpp auth.cpp utils.cpp socket_utils.cpp
CLIENT_FILES = twmailer-client.cpp client_input.cpp client_commands.cpp socket_utils.cpp utils.cpp

all: twmailer-server twmailer-client

twmailer-server: $(SERVER_FILES) *.h
	$(CXX) $(CXXFLAGS) -o twmailer-server $(SERVER_FILES) -pthread -lldap -llber

twmailer-client: $(CLIENT_FILES) socket_utils.h client_input.h client_commands.h utils.h
	$(CXX) $(CXXFLAGS) -o twmailer-client $(CLIENT_FILES)

clean:
	rm -f twmailer-server twmailer-client