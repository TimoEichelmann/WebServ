#include "../includes/Server.hpp"
#include "../includes/Common.hpp"
#include "../includes/ConfigParser.hpp"
#include "../includes/PollManager.hpp"
#include "../includes/SignalControl.hpp"
#include <csignal>

PollManager *pollman = NULL;

static void sigHandler(int signum)
{
	if (signum == SIGINT || signum == SIGTERM) 
		std::cout << "Received signal " << signum << ", shutting down gracefully..." << std::endl;
	// if (pollman) {
	// 	delete pollman;
	// 	pollman = NULL;
	// 	exit(0);
	// }
	stop_flag = 1;

}

static void setupSigHandlers()
{
	signal(SIGINT, sigHandler); // Handle Ctrl+C
	signal(SIGTERM, sigHandler); // Handle termination signal
	signal(SIGPIPE, SIG_IGN); // Ignore broken pipe signals to prevent crashes if client disconnects abruptly
}

int main(int argc, char **argv)
{
	setupSigHandlers(); 
	ServerSocket *sock;

	try {
		std::cout << "=========================================" << std::endl;
		std::cout << "           WEBSERV - 42 PROJECT          " << std::endl;
		std::cout << "=========================================" << std::endl;

		ConfigParser parser;
		std::string config_path = "conf/config4.conf";
		if (argc > 1)
			config_path = argv[1];
		std::cout << "Loading configuration from: " << config_path << std::endl;
		WebservConfig config = parser.parseConfigFile(config_path);

		if (config.servers.empty()) {
			std::cerr << "Error: No server configurations found in " << config_path << std::endl;
			return 1;
		}

		// --- Dupliate server_name/port check ---
		std::vector<ServerKey> seen_servport_pair;
		for (size_t i = 0; i < config.servers.size(); i++) {
			ServerConfig &serv = config.servers[i];
			ServerKey key(serv.listen_ip, serv.listen_port, serv.server_name);
			for (size_t j = 0; j < seen_servport_pair.size(); j++) {
				if (seen_servport_pair[j] == key) {
					std::cerr << "Configuration error: Duplicate server block for "
						<< serv.listen_ip << ":" << serv.listen_port
						<< " with server_name '" << serv.server_name << "'\n";
					return 1;
				}
			}
			seen_servport_pair.push_back(key);
		}
		if (!check_redirect_loop(config))
			return 1;
		pollman = new PollManager();
		// Map from (ip, port) to ServerSocket*
		std::map<std::pair<std::string, int>, ServerSocket*> socket_map;

		// Map from (ip, port) to vector of ServerConfig*
		std::map<std::pair<std::string, int>, std::vector<ServerConfig*> > servers_on_socket;

		// Create sockets only once per unique (ip, port)
		for (size_t i = 0; i < config.servers.size(); ++i) {
			ServerConfig &serv = config.servers[i];
			std::pair<std::string, int> key(serv.listen_ip, serv.listen_port);

			servers_on_socket[key].push_back(&serv);

			if (socket_map.count(key) == 0) {
				try {
					sock = new ServerSocket(serv.listen_ip, serv.listen_port);
					socket_map[key] = sock;
					pollman->addServer(sock);
					pollman->socket_to_server[sock->getFd()] = &serv; // You may want to store all servers for this socket
					std::cout << "Created socket for " << serv.listen_ip << ":" << serv.listen_port << std::endl;
				} catch (const std::exception &e) {
					std::cerr << "Failed to set up server: " << e.what() << std::endl;
					delete pollman;
					return 1;
				}
			} else {
				std::cout << "Re-using socket for " << serv.listen_ip << ":" << serv.listen_port << std::endl;
			}
		}

		std::cout << "All servers started successfully. Listening for connections..." << std::endl;
		std::cout << "Press Ctrl+C to stop the server." << std::endl;
		//pollman->serv_configs = &config;
		pollman->run(config);
	}
	catch (const std::bad_alloc &e) {
        std::cerr << "Out of memory: " << e.what() << std::endl;
        // Clean up resources if necessary
        return EXIT_FAILURE;
    } 
	catch (const std::exception &e) {
		std::cerr << "Fatal error: " << e.what() << std::endl;
		if (pollman)
			delete pollman;
		return 1;
	}

	// we must never reach here, but if we do,  clean up
	if (pollman)
		delete pollman;
    return (0);
}














//     // if (argc > 2)
//     // {
//     //     std::cerr << "Usage: ./webserv [config file] <- (optional) \n";
//     // }
// 	HTTPRequest request;
// 	std::string in = "POST /includes ";

// 	try
// 	{
// 		request.parse_request(in);
// 	}
	
// 	catch (int e) {
//     std::cerr << "Caught error code IN FIRST: " << e << std::endl;
// 	return (-1);
// 	}
// 	in += "HTTP/1.1\r\nContent-Length:     7\r\nTransfer-Encoding:    chunked\r\n\r\n7\r\nHello m\r\n4\r\nount\r\n0\r\n\r\n";
// 	try
// 	{
// 		request.parse_request(in);
// 	}
// 	catch (int e) {
//     std::cerr << "Caught error code: " << e << std::endl;
// 	return (-1);
// 	}
// 	std::cout << "valid" << std::endl;
// 	std::cout << request.body_size << '\n' << request.method << '\n' << request.uri << '\n' << request.version<< '\n' << request.headers[0] << '\n' <<  request.headers[1] << '\n' << request.body << std::endl;}