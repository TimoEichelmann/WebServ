#ifndef CONFIG_HPP
# define CONFIG_HPP

#include "Common.hpp"

struct LocationConfig {
    std::string path; // URI prefix, e.g., "/cgi-bin"
    std::string root;
    //std::string index; // stores default file
    std::vector<std::string> index_files; //list of index files to try
    bool autoindex;
    std::vector<std::string> allow_methods;
    std::pair<int, std::string> redirect;
    size_t client_max_body_size; 
    std::string upload_store;
	bool directory_listing;
	bool upload_enabled; // is upload enabled for this location?
    std::map<std::string, std::string> cgi_handlers; // extension -> interpreter path
    std::string cgi_path; // CGI execution directory Filesystem path, e.g., "/www/cgi_bin"

    LocationConfig() : autoindex(false), redirect(-1, ""), client_max_body_size(0), directory_listing(false), upload_enabled(false) {
        index_files.push_back("index.html"); // default index file
    }  // -1 means no redirect
};

struct ServerConfig {
    std::string listen_ip;
    bool is_default; // is this the default server for its host:port?
    std::string host;
    int listen_port;
    std::string server_name;
    std::string root;
    std::map<int, std::string> error_pages;
    size_t client_max_body_size; 
    std::vector<LocationConfig> locations;

    ServerConfig() 
        : listen_ip("0.0.0.0"), 
        is_default(false), 
        host(""), 
        listen_port(80), 
        server_name(""),
        root(""),
        error_pages(),
        client_max_body_size(1000000),  // 1MB
        locations()
    {}
};

struct WebservConfig {
    std::vector<ServerConfig> servers;
};

struct ServerKey {
	std::string ip;
	int port;
	std::string name;
	ServerKey(const std::string &i, int p, const std::string &n) : ip(i), port(p), name(n) {}
	bool operator==(const ServerKey &src) const {
		return ip == src.ip && port == src.port && name == src.name;
	}
};

#endif