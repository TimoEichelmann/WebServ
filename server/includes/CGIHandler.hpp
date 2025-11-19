#ifndef CGIHANDLER_HPP
# define CGIHANDLER_HPP

#include "Common.hpp"
#include "Config.hpp"
#include "HTTPRequest.hpp"
#include "Client.hpp"

class CGIHandler {
    public:
        CGIHandler();
        ~CGIHandler();
		std::vector<char> cgi_output;
    
        bool is_cgi_request(const HTTPRequest& request, const LocationConfig &location);
        
        std::vector<std::string> build_cgi_env(
            const HTTPRequest &request, 
            const LocationConfig &location, 
            const ServerConfig &server, 
            const std::string &script_path);

        int run_cgi(
           // const std::string &interpreter, //Path to the CGI interpreter (e.g., python3), from location.cgi_handlers[ext]
            const std::string &script_path,
            const std::vector<std::string> &env, // from build_cgi_env
            const char *body, size_t body_size, Client &client); // from request.body

		void parse_cgi_output(
			const std::string &cgi_output,
			std::string &headers,
			std::string &body);

		bool is_cgi_path(const std::string &path, const LocationConfig &location);
		// ties together detection, env buidling, execution, output parsing
		int process_cgi_request(const HTTPRequest &request, LocationConfig &location, const ServerConfig &serv_conf, std::string script_path, Client &client);

		// void send_response(
		// 	int client_fd,
		// 	const std::string &headers,
		// 	const std::string &body);

		// //builds a minimal, standards-compliant HTTP error response and sends it to the client, making it easy to handle errors
		// void send_error_response(
		// 	int client_fd,
		// 	int status_code,
		// 	const std::string &status_message,
		// 	const std::string &content_type);
		
		// constructs script path from request.uri and location.cgi_path
		// Removes location prefix from uri, strips any query string, and joins result with CGI path
		std::string get_cgi_path(
			const std::string &uri,
			const std::string &location_prefix,
			const std::string &cgi_path);
};

#endif