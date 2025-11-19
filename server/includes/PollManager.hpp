#ifndef POLLMANAGER_HPP
# define POLLMANAGER_HPP

#include "Common.hpp"
#include "ServerSocket.hpp"
#include "Config.hpp"
#include "Client.hpp"

class PollManager {
    public:
    std::vector<ServerSocket*> servers;
    std::vector<struct pollfd> pollfds;
    std::map<int, ServerSocket *> fd_to_server; // maps fd to corresponding server object
	ServerConfig serv_conf;
	std::map<int, ServerConfig*> socket_to_server;
	std::map<int, int> client_to_server; // maps client fd to server fd
	WebservConfig *serv_configs; // stores all server configurations
	std::map<int, Client*> clients;

    PollManager();
    ~PollManager();
    void addServer(ServerSocket *server);
    void run(WebservConfig &config);
    void handleNewConnection(int server_fd);
    bool handleClientIO(int client_fd, /*short revents,*/ WebservConfig &config, Client &client);
    void removeClient(int client_fd);
	
};

#endif