#include "../includes/PollManager.hpp"
#include "../includes/Server.hpp"
#include <cstring>
#include "../includes/Config.hpp"
#include "../includes/HTTPResponse.hpp"
#include "../includes/HTTPRequest.hpp"
#include <csignal>
#include "../includes/SignalControl.hpp"
#include "../includes/CGIHandler.hpp"
#include "../includes/Client.hpp"
#include "../includes/helpers.hpp"


PollManager::PollManager() {}

PollManager::~PollManager() {
	// for (std::map<int, Client*>::iterator it = clients.begin(); it != clients.end(); it++) {
	// 	delete it->second;
	// }
    for (size_t i = 0; i < servers.size(); i++)
	{
		delete servers[i];
	}
	// clean up all remaining clients
	for (std::map<int, Client*>::iterator it = clients.begin(); it != clients.end(); it++) {
		if (it->second)
			delete it->second;
	}
	clients.clear();
}

// each listening socket is added to pollfds vector as a struct pollfd
void PollManager::addServer(ServerSocket *server) {
    servers.push_back(server);
    struct pollfd pfd;
    pfd.fd = server->fd;
    pfd.events = POLLIN;
    pfd.revents = 0; // You check revents to see if the file descriptor is ready for reading (POLLIN), writing (POLLOUT), or if there was an error (POLLERR, POLLHUP, etc).
    pollfds.push_back(pfd);
    fd_to_server[server->fd] = server;
}

void PollManager::run(WebservConfig &config) {

    while (!stop_flag) {
        int n = poll(&pollfds[0], pollfds.size(), 2000); // wait for any fd to become ready
		if (n < 0 && !stop_flag)
            throw std::runtime_error("Poll error: " + std::string(strerror(errno)));

        for (size_t i = pollfds.size(); i-- > 0; ) {
			if (pollfds[i].revents & (POLLERR | POLLHUP | POLLNVAL)) {
				removeClient(pollfds[i].fd);
				continue;
			}
            if (pollfds[i].revents & POLLIN && fd_to_server.count(pollfds[i].fd)) { // After you call poll(), the kernel sets the revents field for each pollfd to indicate which events actually occurred on that fd.
                // if ()) // if ready fd
                    handleNewConnection(pollfds[i].fd); // Listening socket
					pollfds[i].revents = 0;
			}
			std::map<int, Client*>::iterator it = clients.find(pollfds[i].fd);
			if (it == clients.end())
				continue;
			if (clients[pollfds[i].fd])
			{
				Client &client = *clients[pollfds[i].fd];
				if (pollfds[i].revents & POLLIN)
				{
					struct timeval now;
					if (client.last_activity.tv_sec == 0 && client.last_activity.tv_usec == 0)
						gettimeofday(&client.last_activity, NULL);
					gettimeofday(&now, NULL);
					if (now.tv_sec - client.last_activity.tv_sec > 3)
					{
						removeClient(pollfds[i].fd);
						continue;
					}
					client.state = Client::READING;
					if (handleClientIO(pollfds[i].fd, /*pollfds[i].revents,*/ config, client)) // Client socket
					{
						pollfds[i].events = POLLOUT;
						client.state = Client::WRITING_HEADERS;
					}
				}
				if (pollfds[i].revents & POLLOUT) 
				{ // ready for writing if there is data to send
					// check if you have a response buffer for this client.fd]
					if (client.state == Client::WRITING_HEADERS)
					{
							std::string& headers = client.headerbuffer;
							size_t& offset = client.header_offset;
							ssize_t remaining = headers.size() - client.header_offset;
							ssize_t n = send(pollfds[i].fd, headers.c_str() + offset, remaining, 0);
							if (n < 0) { // to track pending data for each client.fd]
								removeClient(pollfds[i].fd);
							}
							offset += n;
							if (n == 0 && offset >= headers.size() && client.body_exists) {
								client.state = Client::WRITING_BODY;
							}
							if (n == 0 && offset >= headers.size() && !client.body_exists) {
								client.state = Client::DONE;
							}
							break;
					}
					if (client.state == Client::DONE)
					{
						removeClient(pollfds[i].fd);
						continue;
					}
					if (client.state == Client::WRITING_BODY)
					{
						size_t &offset = client.body_offset;
						if (!client.body.empty())
						{
							const std::string& body = client.body;
							ssize_t n = send(pollfds[i].fd, body.c_str() + offset, client.contentLength - offset, 0);
							if (n < 0) {
									removeClient(pollfds[i].fd);
									continue;
							}
							offset += n;
							if (n == 0 && offset >= client.contentLength) {
								removeClient(pollfds[i].fd);
								continue;
							}
						}
						else if (client.bodyFd != -1) {
		// 1. Finish sending anything that was previously read
							if (client.remaining > 0) {
								ssize_t sent = send(pollfds[i].fd, client.buf + client.bodySent, client.remaining, 0);
								if (sent < 0) {
									removeClient(pollfds[i].fd);
									return;
								}
								client.bodySent += sent;
								client.remaining -= sent;
								// Not done yet, wait for next POLLOUT
								if (client.remaining > 0 && sent != 0)
									break;
							}
							// 2. Only read new data if we’ve finished sending the previous chunk
							ssize_t r = read(client.bodyFd, client.buf, sizeof(client.buf));
							if (r == 0) {
								removeClient(pollfds[i].fd);
								continue;
							} else if (r > 0) {
								client.bodySent = 0;
								client.remaining = r;
								// Will continue in next POLLOUT
							} else if (r < 0){
								removeClient(pollfds[i].fd);
								continue;
							}
						}
					}
				}
			}
		}
	}
	// for(size_t i = 0; i < pollfds.size(); i++)
	// {
	// 	std::map<int, Client*>::iterator it = clients.find(pollfds[i].fd);
	// 	if (it != clients.end())
	// 		delete clients[pollfds[i].fd];
	// }
}



//each new clients[pollfds[i].fd] connection is accepted and added to pollfds vector
void PollManager::handleNewConnection(int server_fd) {
	struct sockaddr_in client_addr;
	socklen_t addrlen = sizeof(client_addr);
    int client_fd = accept(server_fd, (sockaddr*)&client_addr, &addrlen);
    if (client_fd < 0){
		perror("accept");
		return;
	}
    fcntl(client_fd, F_SETFL, O_NONBLOCK); // Set the client socket to non-blocking mode
    
	client_to_server[client_fd] = server_fd; // Track which server socket this client came from

	struct pollfd pfd;
    pfd.fd = client_fd;
    pfd.events = POLLIN;
    pfd.revents = 0;
    pollfds.push_back(pfd);
    clients[client_fd] = new Client();
    clients[client_fd]->state = Client::READING;
    // optionally, track client state in a map
}

//Returns a vector of pointers to ServerConfig objects listening on the given IP/port pair
std::vector<ServerConfig*> get_servers_on_ip_port(WebservConfig *config, int port) {
	std::vector<ServerConfig*> result;
	for (size_t i = 0; i < config->servers.size(); i++) {
		if (config->servers[i].listen_port == port) {
			result.push_back(&config->servers[i]);
		}
	}
	return result;
}

//read request, process it
bool PollManager::handleClientIO(int client_fd, /*short revents*/ WebservConfig &config, Client &client) {
	if (!client.initialized) {
		// client.request = HTTPRequest();
		// client.response = HTTPResponse();
		sockaddr_in local_addr;
		socklen_t len = sizeof(local_addr);
		getsockname(client_fd, (sockaddr*)&local_addr, &len);
		client.portspecific_servers = get_servers_on_ip_port(&config, ntohs(local_addr.sin_port));
		client.initialized = true;
	}
    char temp_buffer[BUFFER_SIZE];
	int bytes_read = 0;
	bytes_read = recv(client_fd, temp_buffer, sizeof(temp_buffer), 0);
	if (bytes_read <= 0) {
		// Client closed connection or error
		removeClient(client_fd);
		return false;
	}
	//temp_buffer[bytes_read] = '\0'; // Null-terminate the buffer
	client.request_buffer.insert(client.request_buffer.end(), temp_buffer, temp_buffer + bytes_read);
	try {
		if (client.request.parse_request(client.request_buffer, client.portspecific_servers) == true)
		{
			client.response.form_response(client.request, *client.request.serv_conf, client);
			return true;
		}
		else
			return false;
		}
	catch (int i){
		client.response.status_code = i;
		//std::cout << "Caught error code: " << i << std::endl;
		client.request.serv_conf = client.portspecific_servers[0];
		client.response.form_response(client.request, *client.request.serv_conf, client);
		return true;
	}
}

void PollManager::removeClient(int client_fd) {
	// Remove from pollfds
    for (size_t i = 0; i < pollfds.size(); i++) {
        if (pollfds[i].fd == client_fd) {
            pollfds.erase(pollfds.begin() + i);
            break;
        }
    }
	if (clients[client_fd]->bodyFd != -1)
		close(clients[client_fd]->bodyFd);
	delete clients[client_fd];
	clients.erase(client_fd);
	// Remove from client_to_server mapclient_fd
	client_to_server.erase(client_fd);
	close(client_fd);
}