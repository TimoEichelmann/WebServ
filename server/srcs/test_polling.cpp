#include "../includes/PollManager.hpp"
#include "../includes/ConfigParser.hpp"

int main(int argc, char **argv)
{
    // Parse config
    ConfigParser parser;
    WebservConfig config = parser.parseConfigFile(argc > 1 ? argv[1] : "conf/config.conf");

    PollManager pollman;
    for (size_t i = 0; i < config.servers.size(); i++) {
        ServerConfig &serv = config.servers[i];
		pollman.serv_conf = config.servers[i];
        pollman.addServer(new ServerSocket(serv.listen_ip, serv.listen_port));
    }
    pollman.run(config);
    return (0);
}