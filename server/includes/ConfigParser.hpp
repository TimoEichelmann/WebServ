#ifndef CONFIGPARSER_HPP
# define CONFIGPARSER_HPP

#include "Common.hpp"
#include "Tokenizer.hpp"
#include "Config.hpp"

struct WebservConfig;  // Forward declaration

// struct WebservConfig {
//     std::vector<ServerConfig> servers;
// };

class ConfigParser {
    public:
        ConfigParser();
        ~ConfigParser();
        WebservConfig parseConfigFile(const std::string &configFileName);

    private:
        size_t index;
        std::vector<std::string> tokens;

        std::string getNextToken();
        std::string peekToken();
        void expectToken(const std::string &expected);
        bool hasNext() const;

        ServerConfig parseServerBlock();
        LocationConfig parseLocationBlock();
        void parseDirective(ServerConfig &server);
        void parseDirective(LocationConfig &location);
};

bool check_redirect_loop(WebservConfig& config);

#endif