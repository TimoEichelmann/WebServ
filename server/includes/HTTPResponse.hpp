#ifndef HTTPRESPONSE_HPP
# define HTTPRESPONSE_HPP

#include <string>
#include <vector>
#include "HTTPRequest.hpp"
#include "Common.hpp"
#include "Config.hpp"

struct Client;

class HTTPResponse {
public:
    HTTPResponse();

    // HTTPResponse(const HTTPResponse& other);

    // HTTPResponse& operator=(const HTTPResponse& other);

	~HTTPResponse();

	bool form_response(const HTTPRequest& request, const ServerConfig& serv_conf, Client &client);

	bool error_response(const ServerConfig &serv_conf, Client &client);

	std::string read_file(const std::string& filepath, Client &client);

	std::string find_path(const HTTPRequest &request, const ServerConfig& serv_conf);

	std::string date(); //get current date and time in correct GMT

	char *put_together(std::string status_line, std::vector<std::string> headers, char *body, std::string size);
	
	bool check_file(const HTTPRequest &request, const ServerConfig& serv_conf);

	bool form_get_response(const HTTPRequest &request, const ServerConfig& serv_conf, Client &client);

	bool form_post_response(const HTTPRequest &request, const ServerConfig& serv_conf, Client &client);

	bool form_delete_response(const HTTPRequest &request, const ServerConfig& serv_conf, Client &client);

	bool form_cgi_response(const HTTPRequest& request, const ServerConfig& serv_conf, Client &client);

	size_t parse_cgi_output(Client &client);

	bool methods_allowed(const LocationConfig &location, const std::string method);

	std::string resolve_path(const HTTPRequest &request, const ServerConfig &serv_conf);

	std::string list_directory(const std::string& dir_path, const std::string& uri, Client &client);

	bool redirect_response(const HTTPRequest& request, const ServerConfig& serv_conf, Client &client);

	int status_code;
	char	*http_response;
	std::string query_string; // query string from the request URI
	int size; // size of the response in bytes	
	private:
	std::vector<std::string> headers;
	char *body;
	std::string allow;
	std::string filepath;
	char 		GMT[90];
	std::vector<std::string> indexes;
	struct stat s;
	bool autoindex; // is autoindex enabled for this location?
	bool directorylisting;
	std::map<int, std::string> error_map;
	bool is_dir;
	std::pair<int, std::string> redirection; // redirection status code and location
	bool precedence;
};

#endif // HTTPRESPONSE_HPP
