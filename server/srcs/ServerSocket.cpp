#include "../includes/ServerSocket.hpp"
#include "../includes/Server.hpp"

ServerSocket::ServerSocket(const std::string &ip, int port) : ip(ip), port(port) {
    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1)
        throw std::runtime_error("Error to create socket: " + std::string(strerror(errno)));

    fcntl(fd, F_SETFL, O_NONBLOCK); // Set the socket to non-blocking mode

    struct sockaddr_in sa;
    memset(&sa, 0, sizeof sa); // Fill memory of socket address buffer with 0's
    sa.sin_family = AF_INET; // IPv4
    sa.sin_port = htons(port);
    sa.sin_addr.s_addr = inet_addr(ip.c_str());

	int opt = 1;
	setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)); // KEEP THIS LINE IT PRETENDS THE SOCKET ERROR WHILE RESTARTING
	if (bind(fd, (struct sockaddr *)&sa, sizeof sa) != 0) // associate a socket with a specific local address and port
        throw std::runtime_error("Failed to bind socket: " + std::string(strerror(errno)));
    if (listen(fd, BACKLOG) != 0)
        throw std::runtime_error("Failed to listen on socket: " + std::string(strerror(errno)));
};

int ServerSocket::getFd() {
	if (fd == -1)
		throw std::runtime_error("Socket is not initialized or has been closed.");
	return fd;
}

ServerSocket::~ServerSocket() {
    closeSocket();
};

void ServerSocket::closeSocket() {
    if (fd != -1)
        close(fd);
    fd = -1;
};