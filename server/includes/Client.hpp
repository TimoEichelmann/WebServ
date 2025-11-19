#ifndef CLIENT_HPP
# define CLIENT_HPP
#include "Common.hpp"
#include "Config.hpp"
#include "HTTPRequest.hpp"
#include "HTTPResponse.hpp"

struct Client {
	int fd;
	enum State {READING, WRITING_HEADERS, WRITING_BODY, DONE} state;

	std::string headerbuffer;
	size_t header_offset;

	int bodyFd;
	size_t body_offset;
	size_t bodySent;
	size_t remaining;
	char buf[8192];
	size_t contentLength;
	bool body_exists;
	HTTPRequest request;
	struct timeval last_activity;
	HTTPResponse response;
	bool initialized; // indicates if the client has been initialized
	std::vector<ServerConfig*> portspecific_servers;
	std::vector<char> request_buffer;
	std::string body;
	std::string body_part;
	Client() : state(READING), header_offset(0), bodyFd(-1), body_offset(0), bodySent(0), remaining(0), contentLength(0), body_exists(true), request(), last_activity(), response(), initialized(false) {}
	 ~Client() {}
};

#endif