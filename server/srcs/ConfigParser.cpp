#include "../includes/ConfigParser.hpp"
#include "../includes/Common.hpp"

ConfigParser::ConfigParser() {

}

ConfigParser::~ConfigParser() {
    // Clean up resources if necessary (currently nothing to clean up)
}

WebservConfig ConfigParser::parseConfigFile(const std::string &configFileName) {
    std::ifstream file(configFileName.c_str());
    if (!file.is_open()) {
        throw std::runtime_error("Unable to open config file: " + configFileName);
    }

    std::stringstream buffer;
    buffer << file.rdbuf(); // Read the entire file into a stringstream
    tokens = tokenize(buffer.str());
    index = 0;

    WebservConfig config;

    // Check for http block
    std::string token = getNextToken();
    if (token == "http") {
        expectToken("{");

        while (hasNext()) {
           token = getNextToken();
           if (token == "}")
                break; // End of http block
           else if (token == "server") {
                expectToken("{"); // consume opening brace here
                config.servers.push_back(parseServerBlock());
            } else {
                throw std::runtime_error("Expected 'server' block, got: " + token);
            }
        }
    } else if (token == "server") {
            expectToken("{"); // consume opening brace ehre
            config.servers.push_back(parseServerBlock());
    } else
        throw std::runtime_error("Expected 'http' or 'server' block, got: " + token);
    return config;
}

/*
    Checks if there are more tokens to process.
*/
bool ConfigParser::hasNext() const {
    return index < tokens.size();
}
/*
    Returns the next token and increments the index.
*/
std::string  ConfigParser::getNextToken()
{
    if (!hasNext()) {
        throw std::runtime_error("No more tokens avaialbe");
    }
    return tokens[index++];
}

/*
    Returns the next token without incrementing the index.
*/
std::string  ConfigParser::peekToken() {
     if (!hasNext()) {
        throw std::runtime_error("No more tokens avaialbe");
    }
    return tokens[index];
}
/*
    Ensures the next token matches the expected value.
*/
void  ConfigParser::expectToken(const std::string &expected) {
    std::string token = getNextToken();
    if (token != expected) {
        throw std::runtime_error("Expected token: " + expected + ", but got: " + token);
    }
}

ServerConfig  ConfigParser::parseServerBlock() {
    ServerConfig server;
    //the opening brace has already been consumed by expectToken("{") in ParseConfigFile
    while (hasNext()) {
        std::string token = peekToken(); // peek at the next token without consuming it

        if (token == "}") {
            getNextToken(); // consume closing brace
            break;
        } else 
            parseDirective(server);
    }
    return server;
}

LocationConfig  ConfigParser::parseLocationBlock() {
    LocationConfig location;

    location.path = getNextToken();
    expectToken("{");

    while (hasNext()) {
        std::string token = peekToken();

        if (token == "}") {
            getNextToken(); // End of location block
            break;
        }
        else
            parseDirective(location);
    }
    return location;
}

void  ConfigParser::parseDirective(ServerConfig &server) {

    std::string token = getNextToken();

    if (token == "listen")
    {
        std::string listen_value = getNextToken();
        size_t colon_pos = listen_value.find(':');

        if (colon_pos != std::string::npos) {
            server.listen_ip = listen_value.substr(0, colon_pos); // Extract IP
            std::istringstream iss(listen_value.substr(colon_pos + 1)); // Extract Port
			iss >> server.listen_port; 
		} else {
            std::istringstream iss(listen_value); // Format: listen PORT (will use host directive for IP)
			iss >> server.listen_port;
		}
        expectToken(";");
    }
    else if (token == "host") {
        server.listen_ip = getNextToken();
        expectToken(";");
    } else if (token == "server_name") {
        server.server_name = getNextToken();
        expectToken(";");
    } else if (token == "root") {
        server.root = getNextToken();
        expectToken(";");
    } else if (token == "client_max_body_size") {
		std::istringstream iss(getNextToken());
		long long max_body;
		iss >> max_body;
		if (!iss || max_body > 1000000000)
			throw std::runtime_error("Keep Max Body Size in reasonable bounds: " + iss.str());
		server.client_max_body_size = max_body;
        expectToken(";");
    } else if (token == "error_page") {
        std::vector<int> codes;
        // Collect all codes until we hit a token that starts with '/'
        while (hasNext()) {
            std::string next = peekToken();
            if (!next.empty() && next[0] == '/')
                break;
			std::istringstream iss(getNextToken());
            int code;
			iss >> code;
			codes.push_back(code);
        }
        std::string path = getNextToken(); // this should be the path (starts with '/')
        for (size_t i = 0; i < codes.size(); ++i)
            server.error_pages[codes[i]] = path;
        expectToken(";");
    } else if (token == "location") {
        LocationConfig location = parseLocationBlock();
        server.locations.push_back(location);
        return ; // Return here to avoid consuming the closing brace
    } else {
        throw std::runtime_error("Unexpected token in server block: " + token);
    }
    //expectToken(";"); // Expect and consume semicolon
}

void  ConfigParser::parseDirective(LocationConfig &location) {
    std::string token = getNextToken();

    if  (token == "root") {
        location.root = getNextToken();
        expectToken(";"); // Expect and consume semicolon
    } else if (token == "index") {
        location.index_files.clear(); // Clear previous index files
        location.autoindex = true;
		while (hasNext() && peekToken() != ";")
            location.index_files.push_back(getNextToken());
        expectToken(";"); // Expect and consume semicolon
     } /*else if (token == "directory_listing") {*/
	// 	std::string value = getNextToken();
	// 	location.directory_listing = (value == "on");
	// 	expectToken(";");
	/*}*/ else if (token == "autoindex") {
        std::string value = getNextToken();
        location.directory_listing = (value == "on");
        expectToken(";"); // Expect and consume semicolon
    } else if (token == "cgi_ext") {
        std::string ext = getNextToken();
        std::string interpreter = getNextToken();
        location.cgi_handlers[ext] = interpreter;
        expectToken(";");
    } else if (token == "cgi_path") {
        location.cgi_path = getNextToken();
        expectToken(";");
    } else if (token == "allow_methods" || token == "methods")
    {
        while (hasNext() && peekToken() != ";")
            location.allow_methods.push_back(getNextToken());
        expectToken(";"); // Expect and consume semicolon
    }
    else if (token == "return" || token == "redirect")
    {
		std::istringstream iss(getNextToken());
		int status_code;
		iss >> status_code;
        std::string redirect_url = getNextToken();
        location.redirect = std::make_pair(status_code, redirect_url);
        expectToken(";"); // Expect and consume semicolon
    }
    else if (token == "upload_store")
    {
        if (!location.upload_store.empty()) {
            throw std::runtime_error("Upload store already defined for location: " + location.path);
        }
        location.upload_store = getNextToken();
        // Validate path and create directory
		char buf[1000];
		if (getcwd(buf, sizeof(buf)) == NULL) {
			perror("getcwd failed");
			throw std::runtime_error("Failed to get current working directory");
		}
		std::string full_path = std::string(buf) + "/" + location.upload_store;
        if (access(full_path.c_str(), F_OK) != 0) {
            if (mkdir(location.upload_store.c_str(), 0755) != 0) {
                throw std::runtime_error("Failed to create upload directory: " + location.upload_store);
            }
        }
        expectToken(";");
    }
    else if (token == "uploads")
    {
        if (!location.upload_enabled) {
            location.upload_enabled = true;
        } else {
            throw std::runtime_error("Upload already enabled for location: " + location.path);
        }
		//std::cout << "Upload enabled for location: " << location.path << std::endl;
        expectToken(";");
    } 
	else if (token == "client_max_body_size") {
		std::istringstream iss(getNextToken());
		long long max_body;
		iss >> max_body;
		if (!iss || max_body > 1000000000)
			throw std::runtime_error("Keep Max Body Size in reasonable bounds: " + iss.str());
		location.client_max_body_size = max_body;
        expectToken(";");
    } else
        throw std::runtime_error("Unexpected token in location block: " + token);
    // expectToken(";"); // Expect and consume semicolon
}

bool check_redirect_loop(WebservConfig& config)
{
	for (size_t i = 0; i < config.servers.size(); i++)
	{
		std::map<std::string, std::string>redirection_loops;
		for (size_t j = 0; j < config.servers[i].locations.size(); j++)
		{
			if (config.servers[i].locations[j].redirect.first == 0 && config.servers[i].locations[j].redirect.second.empty())
				continue;
			else
				redirection_loops[config.servers[i].locations[j].path] = config.servers[i].locations[j].redirect.second;
		}
		for (std::map<std::string, std::string>::const_iterator it = redirection_loops.begin(); it != redirection_loops.end(); ++it) 
		{
			std::string current = it->first;
			std::set<std::string> visited;

			while (redirection_loops.count(current)) {
				if (visited.count(current)) {
					throw std::runtime_error("Redirection loop detected at location: " + current);
					return false;
				}
				visited.insert(current);
				current = redirection_loops.at(current); // go to the next redirect target
			}
		}
	}
	return true;
}