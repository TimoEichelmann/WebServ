#include "../includes/CGIHandler.hpp"
#include "../includes/Server.hpp"
#include "../includes/Common.hpp"
#include "../includes/Client.hpp"


CGIHandler::CGIHandler() {};

CGIHandler::~CGIHandler() {};

bool CGIHandler::is_cgi_path(const std::string &path, const LocationConfig &location) {
	if (path.empty() || location.path.empty())
		return false; // Empty path or location path
	if (path.compare(0, location.path.length(), location.path) == 0) {
		return true; // Path starts with CGI path
	}
	return false;
};

bool CGIHandler::is_cgi_request(const HTTPRequest &request, const LocationConfig &location) {
	if (request.method == "GET" && !request.query_string.empty() && is_cgi_path(request.uri, location))
	{
		size_t dot_pos = request.uri.rfind('.'); // Find the last dot in the path
    	if (dot_pos == std::string::npos)
    	    return false; // no ext = not a CGI
		std::string ext = request.uri.substr(dot_pos); // e.g. ".py", ".php"
		if (ext.compare(0, 3, ".py") == 0)
			return true; // CGI extensions
	}
	else if (request.method == "POST" && is_cgi_path(request.uri, location))
		return true;
	return false;
};

std::vector<std::string> CGIHandler::build_cgi_env(
	const HTTPRequest &request, 
	const LocationConfig &location, 
	const ServerConfig &server, 
	const std::string &script_path) {
	std::vector<std::string> env;
	env.push_back("REQUEST_METHOD=" + request.method);
	env.push_back("SCRIPT_FILENAME=" + script_path);

	std::string uri_no_query = request.uri;
	env.push_back("PATH_INFO=" + uri_no_query); // e.g. "/cgi-bin/upload.py"
	//std::cout << "TESTING URI NO QUERY" << uri_no_query << std::endl;

	env.push_back("SCRIPT_NAME=" + uri_no_query);
	env.push_back("GATEWAY_INTERFACE=CGI/1.1");
	env.push_back("SERVER_PROTOCOL=" + request.version);
	env.push_back("SERVER_NAME=" + server.server_name);
	std::stringstream ss;
	ss << server.listen_port;
	env.push_back("SERVER_PORT=" + ss.str());
	env.push_back("REMOTE_ADDR=" + server.listen_ip);
	env.push_back("QUERY_STRING=" + request.query_string); // e.g. "name=John&age=30"
	//std::cout << "TESTING QUERY STRING" << query_string << std::endl;

	// CONTENT_LENGTH and CONTENT_TYPE for POST/PUT
    for (size_t i = 0; i < request.headers.size(); ++i) {
        const std::string &header = request.headers[i];

		// 1. If the header is "Content-Type", extract its value and add to env
        if (header.find("Content-Type:") == 0) {
            std::string value = header.substr(13);
            value.erase(0, value.find_first_not_of(" \t"));
            env.push_back("CONTENT_TYPE=" + value);
        }
		// 2. If the header is "Content-Length", extract its value and add to env
        if (header.find("Content-Length:") == 0) {
            std::string value = header.substr(15);
            value.erase(0, value.find_first_not_of(" \t"));
            env.push_back("CONTENT_LENGTH=" + value);
        }
        // 3. For all headers, convert to CGI "HTTP_*" format and add to env
        size_t colon = header.find(':');
        if (colon != std::string::npos) {
            std::string key = header.substr(0, colon);
            std::string value = header.substr(colon + 1);
            // Convert key to uppercase and replace '-' with '_'
            for (size_t j = 0; j < key.size(); ++j)
                key[j] = toupper(key[j]);
            std::replace(key.begin(), key.end(), '-', '_');
            value.erase(0, value.find_first_not_of(" \t"));
            env.push_back("HTTP_" + key + "=" + value);
        }
    }

	if (!location.cgi_path.empty())
		env.push_back("CGI_PATH=" + location.cgi_path); // e.g. "/usr/lib/cgi-bin/"
	// for (size_t i = 0; i < env.size(); i++) {
	// 	std::cout << "CGI env: " << env[i] << std::endl; // Debugging
	// }
	return env;
};

int CGIHandler::run_cgi (const std::string &script_path, const std::vector<std::string> &env,
	const char *body, size_t body_size, Client& client)
{
	int in_pipe[2];
	int out_pipe[2];

	
	if (pipe(in_pipe) < 0 || pipe(out_pipe) < 0) // create unidir pipes pipe[0] - read end, pipe[1] - write end
		return 500;
	int flags = fcntl(out_pipe[0], F_GETFL, 0);
	fcntl(out_pipe[0], F_SETFL, flags | O_NONBLOCK);

	pid_t pid = fork(); // now parent & child have access to both pipes
	if (pid < 0)
		return 500;
	if (pid == 0) { // Child process
		dup2(in_pipe[0], STDIN_FILENO); // Redirect stdin to in_pipe
		dup2(out_pipe[1], STDOUT_FILENO); // Redirect stdout to out_pipe
		close(in_pipe[1]); // The child does not need the write end of in_pipe (it only reads from stdin).
		close(out_pipe[0]); // The child does not need the read end of out_pipe (it only writes to stdout).
		// Build envp
		std::vector<char *> envp;
		for (size_t i = 0; i < env.size(); i++)
			envp.push_back(const_cast<char *>(env[i].c_str()));
		envp.push_back(NULL);
		// build argv
		char *argv[] = {
			const_cast<char *>("python3"), // argv[0] = interpreter (e.g., python3)
			const_cast<char *>(script_path.c_str()), // argv[1] = script path (e.g., /var/www/cgi-bin/upload.py)
			NULL // argv[2] = NULL terminator
		};
		 // Debugging
		// if (access(argv[1], X_OK) == 0) {
		// 	// File exists and is executable
		// 	std::cout << "works" << std::endl;
		// } else {
		// 	// File doesn't exist or is not executable
		// 	perror("access");
		// }
		execve("/usr/bin/python3", argv, envp.data()); //runs the CGI interpreter/script.
		perror("execve failed"); // If execve fails, print error
		_exit(1); // If execve fails, exit child process
	} 	
	else if (pid > 0){ // Parent process
		close(in_pipe[0]);
		close(out_pipe[1]);
		if (body_size > 0 && body) // write body to CGI stdin
		{
			size_t bytes_written = write(in_pipe[1], body, body_size); //If there’s a request body (e.g., POST), write it to the write end of in_pipe
			if (bytes_written <= 0)
			{
				close(in_pipe[1]);
				close(out_pipe[0]);
				return 500;
			}
		}
		close(in_pipe[1]); // finish writing, close write end

		client.bodyFd = out_pipe[0];
		// for (size_t i  = 0; i < cgi_output.size(); i++)
		// 	std::cout << cgi_output[i] << std::endl;
		time_t start = time(NULL);
		int status;
		int timeout_sec = 1;
		while (true)
		{
			pid_t result = waitpid(pid, &status, WNOHANG); // Wait for child process to finish
			if (result == 0)
			{
				if (time(NULL) - start >= timeout_sec)
				{
					kill(pid, SIGKILL);
					waitpid(pid, &status, 0);
					return (GATEWAY_TIMEOUT);
				}
				usleep(100000);

			}
			else if (result == pid)
			{
				if (WIFEXITED(status))
					return 200;
				else
					return 500;
			}
			else
				return 500;
		}
	}
	else
		return 500;
};

// void CGIHandler::parse_cgi_output(
// 	const std::string &cgi_output,
// 	std::string &headers,
// 	std::string &body) {

// 	size_t pos = cgi_output.find("\r\n\r\n");
// 	if (pos != std::string::npos) {
// 		headers = cgi_output.substr(0, pos);
// 		body = cgi_output.substr(pos + 4); // Skip the "/r/n/r/n" part
// 	} else {
// 		headers = ""; 
// 		body = cgi_output; // and body will be empty
// 	}
// };

int CGIHandler::process_cgi_request(const HTTPRequest &request, LocationConfig &location, const ServerConfig &serv_conf, std::string script_path, Client& client) {

	
	// if (!is_cgi_request(request, location))
	// 	return -1;
	std::vector<std::string> env = build_cgi_env(request, location, serv_conf, script_path);
	// std::string ext = script_path.substr(script_path.rfind('.')); // Get the file extension from script_path
	// std::cout << "Script path: " << ext << std::endl;
	// std::string interpreter = location.cgi_handlers.at(ext); // Get the interpreter from cgi_handlers using the extension
	int status = run_cgi( script_path, env, request.body, request.body_size, client);
	//parse_cgi_output(cgi_output, response_headers, response_body);
	return (status);
};

// void CGIHandler::send_response(
// 	int client_fd,
// 	const std::string &headers,
// 	const std::string &body) {
// 	std::string response = headers + "\r\n\r\n" + body;
// 	size_t total_sent = 0;
// 	while (total_sent < response.size()) {
// 		ssize_t sent = send(client_fd, response.c_str() + total_sent, response.size() - total_sent, 0);
// 		if (sent <= 0)
// 			break;
// 		total_sent += sent;
// 	}
// };

// void CGIHandler::send_error_response(
// 	int client_fd,
// 	int status_code,
// 	const std::string &status_message,
// 	const std::string &content_type)
// {
// 	std::string status_line = "HTTP/1.1 " + std::to_string(status_code) + " " + status_message + "\r\n";
// 	std::string body = "<html><body><h1>" + std::to_string(status_code) + " " + status_message + "</h1></body></html>";
// 	std::string headers = status_line +
// 		"Content-Type: " + content_type + "\r\n" + 
// 		"Connection-Length: " + std::to_string(body.size()) + "\r\n" + 
// 		"Connection: close\r\n";
// 	send_response(client_fd, headers, body);
// };

std::string CGIHandler::get_cgi_path(
	const std::string &uri,
	const std::string &location_prefix,
	const std::string &cgi_path) {
	//Remove query str if present
	// std::string path = uri;
	
	// // // Remove leading slash
	// // if (!path.empty() && path[0] == '/')
	// // 	path = path.substr(1);
	
	// // Ensure both have leading slash for comparison
	// std::string prefix = location_prefix;
	// if (prefix.empty() || prefix[0] != '/')
	// 	prefix = "/" + prefix; // Ensure prefix starts with a slash
	
	// //remove location prefix from path 
	// if (path.compare(0, prefix.length(), prefix) == 0)
    //     path = path.substr(prefix.length());

	// // Remove leading slash after prefix removal
	// if (!path.empty() && path [0] == '/')
	// 	path = path.substr(1);

	// //Join with cgi_path
	// std::string script_path = cgi_path;
	// // if (!script_path.empty() && script_path[script_path.size() - 1] != '/')
	// // 	script_path += "/";
	// script_path += path; // e.g. "www/cgi-bin/test_cgi.py"

	// // Ensure script_path is absolute
    // // if (!script_path.empty() && script_path[0] != '/')
	// // 	script_path = "/" + script_path;
	if (uri.empty())
		return "";
	if (location_prefix.empty())
		return "";
	if (cgi_path.empty())
		return "";
	char buf[1000];
	if (getcwd(buf, sizeof(buf)) == NULL) {
		perror("getcwd failed");
		return "";
	}
	std::string cgi_path_erased;
	if (!cgi_path.empty() && cgi_path.at(0) == '.')
		cgi_path_erased = cgi_path.substr(1); // Remove leading dot if present
	else
		cgi_path_erased = cgi_path; // Use cgi_path as is, if it doesn't start with a dot
	std::string script_path = std::string(buf) + cgi_path_erased; // e.g. "/var/www/cgi-bin/"
	if (script_path[script_path.size() - 1] != '/')
		return script_path;
	return script_path + "test_cgi.py";
};
