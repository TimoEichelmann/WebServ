#ifndef SERVERSOCKET_HPP
# define SERVERSOCKET_HPP

#include "Common.hpp"

class ServerSocket {
    public:
        int fd;
        std::string ip;
        int port;

        ServerSocket(const std::string &ip, int port);
        ~ServerSocket();
        void closeSocket();
		int getFd();
};

#endif