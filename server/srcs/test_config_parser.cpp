#include "../includes/Common.hpp"
#include "../includes/ConfigParser.hpp"
#include "../includes/Tokenizer.hpp"
#include "../includes/Config.hpp"

int main(int argc, char **argv)
{
    try {
        // Path to my config file 
        std::string configFilePath = "conf/config4.conf";
         if (argc > 1)
            configFilePath = argv[1];

        // Create a ConfigParser instance
        ConfigParser parser(configFilePath);

        // Parse the config file
        WebservConfig config = parser.parseConfigFile(configFilePath);

        // Print the parsed configuration
        for (size_t i = 0; i < config.servers.size(); ++i) {
            const ServerConfig &server = config.servers[i];
            std::cout << "Server: " << std::endl;
            std::cout << "Listen :" << server.listen_ip << ":" << server.listen_port << std::endl;
            std::cout << "Server Name: " << server.server_name << std::endl;
            std::cout << "Root: " << server.root << std::endl;
            std::cout << "Client Max Body Size: " << server.client_max_body_size << std::endl;

            for (std::map<int, std::string>::const_iterator it = server.error_pages.begin(); it != server.error_pages.end(); ++it) {
                std::cout << "Error Page: " << it->first << ": " << it->second << std::endl;
            }

            for (size_t j = 0; j < server.locations.size(); ++j) {
                const LocationConfig &location = server.locations[j];
                std::cout << "\nLocation: " << location.path << std::endl;

                if (!location.index_files.empty())
                    std::cout << "Root: " << location.root << std::endl;

                std::cout << "Index files: ";
                for (size_t k = 0; k < location.index_files.size(); k++) {
                    std::cout << location.index_files[k];
                    if (k < location.index_files.size() - 1)
                        std::cout << " ";
                }
                std::cout << std::endl;

                std::cout << "Autoindex: " << (location.autoindex ? "on" : "off") << std::endl;
                std::cout << "Allow Methods: ";
                if (!location.allow_methods.empty()) {
                    for (size_t k = 0; k < location.allow_methods.size(); ++k) {
                        std::cout << location.allow_methods[k] << " ";
                    }
                }
                std::cout << std::endl;

                 if (location.client_max_body_size > 0)
                    std::cout << "Client Max Body Size: " << location.client_max_body_size << std::endl;

                if (!location.upload_store.empty())
                    std::cout << "Upload Path: " << location.upload_store << std::endl;

                if (location.redirect.first != -1) {
                    std::cout << "Redirect: " << location.redirect.first << " to" << location.redirect.second << std::endl;
                }
                if (!location.cgi_handlers.empty()) {
                    std::cout << "CGI Handlers: ";
                    for (std::map<std::string, std::string>::const_iterator it = location.cgi_handlers.begin(); it != location.cgi_handlers.end(); ++it) {
                        std::cout << it->first << "=>" << it->second << " ";
                    }
                    std::cout << std::endl;
                }
                if (!location.cgi_path.empty())
                    std::cout << "CGI Path: " << location.cgi_path << std::endl;
                        }
                    }
    }
    catch (const std::exception &e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}