#ifndef HTTPREQUEST_HPP
# define HTTPREQUEST_HPP

#include <string>
#include <vector>
#include <sstream>
#include <exception>
#include <iostream>
#include "Common.hpp"
#include "Config.hpp"

#define BAD_REQUEST 400 //general error code for bad request
#define PERMISSION_DENIED 403
#define NOT_FOUND 404
#define METHOD_NOT_ALLOWED 405 // Return code for Method Not Allowed (RFC 5.1.0)
#define INTERNAL_SERVER_ERROR 500
#define NOT_IMPLEMENTED 501 // Return code for Not Implemented (RFC 5.1.1)
#define VERSION_NOT_SUPPORTED 505 // Return code for HTTP Version Not Supported (RFC 5.1.2)
#define OK 200 // Return code for OK (RFC 5.1.3)
#define PAYLOAD_TOO_LARGE 413
#define GATEWAY_TIMEOUT 504
#define MAX_HEADER_SIZE 8192 // Max header size which is used by e.g. nginx or apache
#define CHUNK_SIZE_UNSET ((size_t)(-1))


enum ParserState {
	//Start,
	RequestLine,
	Header,
	Body,
	Done
};

class HTTPRequest {
public:
    HTTPRequest();

    // HTTPRequest(const std::string request);
	
	HTTPRequest(const HTTPRequest& other);

    HTTPRequest& operator=(const HTTPRequest& other);

	~HTTPRequest();

	bool parse_chunked_body(std::vector<char> &request, ServerConfig serv_conf);

	bool parse_request(std::vector<char> &request, std::vector<ServerConfig*>& serv_conf);

	bool is_valid_request_line(const std::string& line); 

	bool is_valid_header(std::string& line, size_t& header_size, std::vector<ServerConfig*>& serv_conf);

	std::string query_string; // query string from the request URI
public:
	std::string method;
	std::string uri;
	std::string version;
	std::vector<std::string> headers;
	char *body;
	bool body_allowed;
	bool chunked;
	size_t chunk_size;
	size_t body_size;
	ParserState state;
	ServerConfig *serv_conf;
	bool host_set;
};

#endif // HTTPREQUEST_HPP
