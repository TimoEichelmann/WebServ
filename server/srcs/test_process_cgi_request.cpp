// #include "../includes/CGIHandler.hpp"
// #include <iostream>
// #include "../includes/ConfigParser.hpp"
// #include "../includes/HTTPRequest.hpp"

// // Helper: find LocationConfig for a given uri
// const LocationConfig *find_location(
//     const std::vector<LocationConfig> &locations,
//     const std::string &uri) {
//     //simple prefix match
//     size_t best = 0;
//     const LocationConfig *best_loc = NULL;
//     for (size_t i = 0; i < locations.size(); i++) {
//         const std::string &path = locations[i].path;
//         if (uri.compare(0, path.length(), path) == 0 && path.length() > best) {
//             best = path.length();
//             best_loc = &locations[i];
//         }
//     }
//     return best_loc;
// }

// int main(int argc, char **argv)
// {
//     //1. Parse config file
// 	std::string config_path = "conf/config4.conf";
// 	if (argc > 1)
// 		config_path = argv[1];

// 	ConfigParser parser(config_path);
// 	WebservConfig config = parser.parseConfigFile(config_path);

// 	// 2. Pick  the first server for testing
// 	if (config.servers.empty()) {
// 		std::cerr << "No servers in config!\n";
// 		return 1;
// 	}
// 	const ServerConfig &server = config.servers[0];

// 	//3. Prepare a CGI request
// 	std::string test_uri = "/cgi-bin/test_cgi.py";
// 	HTTPRequest request;
// 	request.method = "GET";
// 	request.uri = test_uri;
// 	request.version = "HTTP/1.1";#include "../includes/CGIHandler.hpp"
// #include <iostream>
// #include "../includes/ConfigParser.hpp"
// #include "../includes/HTTPRequest.hpp"

// // Helper: find LocationConfig for a given uri
// const LocationConfig *find_location(
//     const std::vector<LocationConfig> &locations,
//     const std::string &uri) {
//     //simple prefix match
//     size_t best = 0;
//     const LocationConfig *best_loc = NULL;
//     for (size_t i = 0; i < locations.size(); i++) {
//         const std::string &path = locations[i].path;
//         if (uri.compare(0, path.length(), path) == 0 && path.length() > best) {
//             best = path.length();
//             best_loc = &locations[i];
//         }
//     }
//     return best_loc;
// }

// int main(int argc, char **argv)
// {
//     //1. Parse config file
// 	std::string config_path = "conf/config4.conf";
// 	if (argc > 1)
// 		config_path = argv[1];

// 	ConfigParser parser(config_path);
// 	WebservConfig config = parser.parseConfigFile(config_path);

// 	// 2. Pick  the first server for testing
// 	if (config.servers.empty()) {
// 		std::cerr << "No servers in config!\n";
// 		return 1;
// 	}
// 	const ServerConfig &server = config.servers[0];

// 	//3. Prepare a CGI request
// 	std::string test_uri = "/cgi-bin/test_cgi.py";
// 	HTTPRequest request;
// 	request.method = "GET";
// 	request.uri = test_uri;
// 	request.version = "HTTP/1.1";
// 	request.headers.push_back("Host: localhost");
// 	request.body = (char *)""; 

// 	// //Debugging 
// 	// for (size_t i = 0; i < server.locations.size(); ++i) {
// 	// 	std::cout << "Location " << i << ": '" << server.locations[i].path << "'" << std::endl;
// 	// }

// 	// 4. Find Matching Location
// 	const LocationConfig *location = find_location(server.locations, test_uri);
// 	if (!location) {
// 		std::cerr << "No matching location for URI: " << test_uri << std::endl;
// 		return 1;
// 	}

// 	// 5. Run CGI
// 	CGIHandler cgi_handler;

// 	if (!location->cgi_path.empty() && !location->cgi_handlers.empty() &&
// 		cgi_handler.is_cgi_request(request.uri, *location)) {
// 		std::string script_path = cgi_handler.get_cgi_path(request.uri, location->path, location->cgi_path);
// 		std::string headers, body;
// 		int status = cgi_handler.process_cgi_request(request, *location, server, script_path, headers, body);
		
// 		// 6. Print Result
// 		if (status == 0) {
// 			std::cout << "CGI executed sucessfully!\n";
// 			std::cout << "Headers:\n" << headers << "\n";
// 			std::cout << "Body:\n" << body << "\n";	
// 		} else {
// 			std::cout << "CGI execution failed!\n";
// 		}
// 	} else {
// 			std::cout << "Headershis location. Skipping CGI execution.\n";
// 	}
// 	// std::cout << "uri: " << request.uri << std::endl;
// 	// std::cout << "location_prefix: " << location->path << std::endl;
// 	// std::cout << "cgi_path: " << location->cgi_path << std::endl;
// 	// std::cout << "final script_path: " << script_path << std::endl;
// 	// std::cout << "Script path: " << script_path << std::endl;
// 	return 0;
// }
// 	request.headers.push_back("Host: localhost");
// 	request.body = (char *)""; 

// 	// //Debugging 
// 	// for (size_t i = 0; i < server.locations.size(); ++i) {
// 	// 	std::cout << "Location " << i << ": '" << server.locations[i].path << "'" << std::endl;
// 	// }

// 	// 4. Find Matching Location
// 	const LocationConfig *location = find_location(server.locations, test_uri);
// 	if (!location) {
// 		std::cerr << "No matching location for URI: " << test_uri << std::endl;
// 		return 1;
// 	}

// 	// 5. Run CGI
// 	CGIHandler cgi_handler;

// 	if (!location->cgi_path.empty() && !location->cgi_handlers.empty() &&
// 		cgi_handler.is_cgi_request(request.uri, *location)) {
// 		std::string script_path = cgi_handler.get_cgi_path(request.uri, location->path, location->cgi_path);
// 		std::string headers, body;
// 		int status = cgi_handler.process_cgi_request(request, *location, server, script_path, headers, body);
		
// 		// 6. Print Result
// 		if (status == 0) {
// 			std::cout << "CGI executed sucessfully!\n";
// 			std::cout << "Headers:\n" << headers << "\n";
// 			std::cout << "Body:\n" << body << "\n";	
// 		} else {
// 			std::cout << "CGI execution failed!\n";
// 		}
// 	} else {
// 		std::cout << "CGI is not enabled for this location. Skipping CGI execution.\n";
// 	}
// 	// std::cout << "uri: " << request.uri << std::endl;
// 	// std::cout << "location_prefix: " << location->path << std::endl;
// 	// std::cout << "cgi_path: " << location->cgi_path << std::endl;
// 	// std::cout << "final script_path: " << script_path << std::endl;
// 	// std::cout << "Script path: " << script_path << std::endl;
// 	return 0;
// }