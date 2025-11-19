#include "../includes/HTTPResponse.hpp"
#include "../includes/Config.hpp"
#include "../includes/CGIHandler.hpp"
#include "../includes/helpers.hpp"
#include "../includes/Client.hpp"

HTTPResponse::HTTPResponse()
{
	error_map[NOT_FOUND] = "Not Found";
	error_map[PERMISSION_DENIED] = "Permission Denied";
	error_map[INTERNAL_SERVER_ERROR] = "Internal Server Error";
	error_map[NOT_IMPLEMENTED] = "Not Implemented";
	error_map[VERSION_NOT_SUPPORTED] = "HTTP Version Not Supported";
	error_map[GATEWAY_TIMEOUT] = "Gateway Timeout";
	error_map[PAYLOAD_TOO_LARGE] = "Payload too large";
	error_map[OK] = "OK";
	error_map[METHOD_NOT_ALLOWED] = "Method not Allowed";
	error_map[BAD_REQUEST] = "Bad Request";
	precedence = false;
	this->status_code = OK;
	this->body = NULL;
	this->http_response = NULL;
	this->is_dir = false;
	// Default Constructor
}

// HTTPResponse::HTTPResponse(const HTTPResponse& other)
// {
// 	//Copy Constructor
// }

// HTTPResponse& HTTPResponse::operator=(const HTTPResponse& other)
// {
// 	//Copy Assignment Constructor
// }

HTTPResponse::~HTTPResponse()
{
	//delete[] this->http_response;
	if (this->http_response)
	{
		delete[] this->http_response;
		this->http_response = NULL;
	}
	if (this->body)
	{
		delete[] this->body;
		this->body = NULL;
	}
	// Destructor
}

std::string HTTPResponse::date()
{
	time_t now = time(0);
	struct tm tstruct;
	tstruct = *gmtime(&now); // causes still reachable, that's normal
	strftime(this->GMT, 80, "%a, %d %b %Y %H:%M:%S GMT", &tstruct);
	return this->GMT;
}

char	*HTTPResponse::put_together(std::string status_line, std::vector<std::string> headers, char *body, std::string size_string)
{
	int size;
	std::istringstream(size_string) >> size;
	std::string message = status_line + "\r\n";
	for (size_t i = 0; i < headers.size(); i++)
	{
		message += headers[i] + "\r\n";
	}
	message += "\r\n";
	char *response = new char[message.size() + size + 1]; // +1 for null terminator
	std::memcpy(response, message.c_str(), message.size());
	if (body && size > 0)
		std::memcpy(response + message.size(), body, size);
	this->size = message.size() + size;
	response[message.size() + size] = '\0'; // null-terminate the response
	return response;
}

std::string HTTPResponse::read_file(const std::string& filepath, Client &client)
{
	int fd = open(filepath.c_str(), O_RDONLY);
	if (fd == -1)
	{
		return ("0");
	}
	struct stat st;
	fstat(fd, &st);
	client.bodyFd = fd;
	client.contentLength = st.st_size;
	std::ostringstream oss;
    oss << st.st_size;
    return oss.str();
}

bool HTTPResponse::error_response(const ServerConfig &serv_conf, Client &client)
{
	std::string error_page;
	std::stringstream ss;
	ss << this->status_code;
	std::string size = "0";
	std::string string_error_code = ss.str();
	client.headerbuffer = ("HTTP/1.1 " + string_error_code + " " + this->error_map[this->status_code] + "\r\n");
	try
	{
		char buf[500];
		// Before this line
		if (getcwd(buf, sizeof(buf)) != NULL && serv_conf.error_pages.count(this->status_code) > 0)
			error_page = std::string(buf) + serv_conf.error_pages.at(status_code);
		int fd = open(error_page.c_str(), O_RDONLY);
		if (fd == -1)
		{
			client.headerbuffer += "Content-Length: 0\r\n";
		}
		else
		{
			struct stat st;
			fstat(fd, &st);
			std::ostringstream ss;
			ss << st.st_size;
			client.headerbuffer += "Content-Length: " + ss.str() + "\r\n";
			client.headerbuffer += "Content-Type: text/html\r\n";
			client.contentLength = st.st_size;
			client.bodyFd = fd;
		}
	}
	catch(const std::out_of_range& e)
	{
		client.headerbuffer += "Content-Length: 0\r\n";
	}
	if (this->status_code == METHOD_NOT_ALLOWED && !this->allow.empty())
		client.headerbuffer += this->allow + "\r\n";
	client.headerbuffer += "Connection: close\r\n";
	client.headerbuffer += "Date: " + date() + "\r\n";
	client.headerbuffer += "Server: Webserv/1.0\r\n\r\n";
	return true;
}

bool HTTPResponse::methods_allowed(const LocationConfig &location, const std::string method)
{
	if (location.allow_methods.empty())
		return true; // if no methods are specified, all methods are allowed
	for (size_t i = 0; i < location.allow_methods.size(); i++)
	{
		if (location.allow_methods[i] == method)
			return true;
	}
	this->allow = "Allow: ";
	for (size_t i = 0; i < location.allow_methods.size(); i++)
	{
		if (i == location.allow_methods.size() - 1)
			this->allow += location.allow_methods[i];
		else
			this->allow += location.allow_methods[i] + ", ";
	}
	return false;
}

std::string HTTPResponse::resolve_path(const HTTPRequest &request, const ServerConfig& serv_conf)
{
	std::string best_match_root;
	size_t best_match_len = 0;
	LocationConfig best_match_location;
	size_t i;
	char buf[1000];
	if (getcwd(buf, sizeof(buf)) == NULL) {
		perror("getcwd failed");
		return "";
	}
//	std::cout << serv_conf.locations[0].path << std::endl;
	for (i = 0; i < serv_conf.locations.size(); i++)
	{
		const std::string& loc_path = serv_conf.locations[i].path;
		if (request.uri.compare(0, loc_path.size(), loc_path) == 0 || loc_path.compare(0, loc_path.size(), request.uri + "/") == 0)
		{
			if (loc_path.size() > best_match_len)
			{
				if (serv_conf.locations[i].root.empty())
					best_match_root = serv_conf.root;
				else
					best_match_root = serv_conf.locations[i].root;
				best_match_len = loc_path.size();
				best_match_location = serv_conf.locations[i];
				this->indexes = serv_conf.locations[i].index_files; // store index files for this location
				this->autoindex = serv_conf.locations[i].autoindex; // store autoindex setting for this location
				this->directorylisting = serv_conf.locations[i].directory_listing; // store directory listing setting for this location
				this->redirection = serv_conf.locations[i].redirect; // store redirection for this location
			}
		}
	}
	if (methods_allowed(best_match_location, request.method) == false)
	{
		this->status_code = METHOD_NOT_ALLOWED; // return 405 if method is not allowed for this location
		return "";
	}
	if (best_match_len > 0)
	{
		// Remove location prefix from URI
		std::string rel_path = request.uri.substr(serv_conf.locations[0].path.size());
		if (!rel_path.empty() && rel_path[0] == '/')
			rel_path = rel_path.substr(1);
		return buf + best_match_root + rel_path;
	}
	// No location matched, use server root
	std::string rel_path = request.uri;
	if (!rel_path.empty() && rel_path[0] == '/')
		rel_path = rel_path.substr(1);
	return buf + serv_conf.root + rel_path;
}

bool HTTPResponse::check_file(const HTTPRequest &request, const ServerConfig& serv_conf)
{
		this->filepath = resolve_path(request, serv_conf);
		if (this->filepath.empty())
		{
			this->status_code = METHOD_NOT_ALLOWED;
			return false;
		}
		if (stat(this->filepath.c_str(), &s) != 0)
		{
			if (errno == EACCES)
				this->status_code = PERMISSION_DENIED;
			else if (errno == ENOENT || errno == ENOTDIR)
				this->status_code = NOT_FOUND;
			else
				this->status_code = INTERNAL_SERVER_ERROR;
		}
		else if (S_ISDIR(s.st_mode)) // <-- check for directory FIRST
		{
			this->is_dir = true;
			if (this->autoindex && !this->indexes.empty())
			{
				size_t i;
				for (i = 0; i < this->indexes.size(); i++)
				{
					if (access((filepath + "/" + this->indexes[i]).c_str(), F_OK | R_OK) == 0)
					{
						filepath += "/" + this->indexes[i];
						this->status_code = OK; // return index.html and appropriate status 200 if directory has index.html file
						break;
					}
					else if (access((filepath + "/" + this->indexes[i]).c_str(), F_OK) == 0)
						this->status_code = PERMISSION_DENIED;
					else
						this->status_code = PERMISSION_DENIED;
				}
				if (i == this->indexes.size() && this->status_code != PERMISSION_DENIED)
					this->status_code = NOT_FOUND; // return 404 if directory does not have index.html file
			}
			else if (this->autoindex && this->indexes.empty())
				this->status_code = PERMISSION_DENIED;
			if ((directorylisting && status_code == PERMISSION_DENIED))
			{
				status_code = OK;
				precedence = true;
			}
			else if (status_code != OK && this->status_code != PERMISSION_DENIED)
				this->status_code = NOT_FOUND; // return 404 if directory does not have index.html file
			return true;
		}
		else if (!S_ISREG(s.st_mode)) // <-- checking for regular file AFTER directory
			this->status_code = PERMISSION_DENIED; // file is no regular entity
		else if (access(filepath.c_str(), R_OK | F_OK) != 0)
			this->status_code = PERMISSION_DENIED; // No read permission -> 403 Forbidden
		//std::cerr << "Resolved path: " << this->filepath << std::endl;
		return (false);
}

std::string HTTPResponse::list_directory(const std::string& dir_path, const std::string &uri, Client &client)
{
	std::string str_body = "<html><head><title>Index of " + uri + "</title></head><body>\n";
	str_body += "<h1>Index of " + uri + "</h1><ul>";
	DIR* dir = opendir(dir_path.c_str());
    if (!dir) 
	{
		this->body = new char[34];
		std::memcpy(this->body, "<h1>Unable to open directory</h1>", 34);
		return "34";
	}
	struct dirent* entry;
	while ((entry = readdir(dir)) != NULL) 
	{
		if (entry->d_name[0] == '.') // skip hidden files
			continue;
		std::string href;
		if (uri.at(uri.size() - 1) != '/')
			href = uri + "/" + entry->d_name;
		else
			href = uri + entry->d_name;
		str_body += "<li><a href=\"" + href + "\">" + entry->d_name + "</a></li>\n";
	}
	closedir(dir);
	str_body += "</ul></body></html>\n";
	client.body = str_body;
	client.contentLength = str_body.size();
	std::ostringstream oss;
    oss << str_body.size();
	return (oss.str());
}	

std::string insert_type(const std::string& ext)
{
	if (ext == "html" || ext == "htm")
		return "text/html";
	else if (ext == "css")
		return "text/css";
	else if (ext == "txt")
		return ("text/plain");
	else if (ext == "js")
		return "application/javascript";
	else if (ext == "json")
		return "application/json";
	else if (ext == "xml")
		return "application/xml";
	else if (ext == "png")
		return "image/png";
	else if (ext == "jpg" || ext == "jpeg")
		return "image/jpeg";
	else if (ext == "gif")
		return "image/gif";
	else if (ext == "svg")
		return "image/svg+xml";
	else
		return "application/octet-stream"; // default for unknown types
}

bool HTTPResponse::form_get_response(const HTTPRequest &request, const ServerConfig& serv_conf, Client &client)
{
	bool is_dir = false;
	if (this->status_code == OK)
		is_dir = check_file(request, serv_conf);
	if (this->status_code != OK) // form appropriate error response
		return (error_response(serv_conf, client));
	std::string size = "0";
	std::stringstream ss;
	ss << this->status_code;
	std::string string_error_code = ss.str();
	client.headerbuffer = "HTTP/1.1 " + string_error_code + " " + this->error_map[this->status_code] + "\r\n";
	if ((this->directorylisting && !this->autoindex && this->is_dir) || (this->directorylisting && precedence && this->autoindex && this->is_dir))
	{
		size = list_directory(this->filepath, request.uri, client);
		client.headerbuffer += "Content-Type: text/html\r\n";
	}
	else if ((this->autoindex && is_dir) || (this->status_code == OK && !is_dir))
	//if its autoindex or if its not directorylisting and status code is okay its either an existing index file or a regular file
	{
		std::string types_array[] = {"pdf", "zip", "tar", "gz", "rar", "txt", "csv", "docx", "xlsx", "pptx"};
		std::set<std::string> downloadable_types(types_array, types_array + sizeof(types_array) / sizeof(std::string));
		if (this->status_code != OK)
			return(error_response(serv_conf, client));
		size = read_file(this->filepath, client);
		size_t pos = filepath.find_last_of(".");
		std::string ext = filepath.substr(pos + 1);
		std::string content_type = insert_type(ext);
		if (downloadable_types.find(ext) == downloadable_types.end())
			client.headerbuffer += "Content-Type: " + content_type + "\r\n";
		else
		{
			size_t pos = filepath.find_last_of("/");
			std::string filename = filepath.substr(pos + 1);
			client.headerbuffer += "Content-Type: " + content_type + "\r\n";
			client.headerbuffer += "Content-Disposition: attachment; filename=\"" + filename + "\"" + "\r\n";
		}
	}
	else
	//trying to access anything else than a file or directory
	{
		if (is_dir && !this->autoindex && !this->directorylisting)
			this->status_code = PERMISSION_DENIED;
		else
			this->status_code = NOT_FOUND;
		return (error_response(serv_conf, client));
	}
	client.headerbuffer += "Content-Length: " + size + "\r\n";
	client.headerbuffer += "Connection: close\r\n";
	client.headerbuffer += "Date: " + date() + "\r\n";
	client.headerbuffer += "Server: Webserv/1.0\r\n\r\n";
	return true;
}

bool extract_file_data(const char* body, size_t body_size, const std::string& boundary,
                       std::string& filename, const char*& file_data, size_t& file_size)
{
    const char* end = body + body_size;

    // 1. Find "Content-Disposition"
	//std::cout << std::string(body, body + body_size) << std::endl;
	const char *content_disposition = "Content-Disposition";
    const char* disp = std::search(body, end, content_disposition, content_disposition + 19);
    if (disp == end) return false;
    // 2. Find filename="
	const char *filename_key = "filename=\"";
    const char* fname_start = std::search(disp, end, filename_key, filename_key + 10);
    if (fname_start == end) return false;
    fname_start += 10; // move past 'filename="'

    const char* fname_end = std::find(fname_start, end, '"');
    if (fname_end == end) return false;

    filename.assign(fname_start, fname_end); // binary Content
    // 3. Find beginning of content: first \r\n\r\n after headers
	const char *headers_end = "\r\n\r\n";
    const char* content_start = std::search(fname_end, end, headers_end, headers_end + 4);
    if (content_start == end) return false;
    content_start += 4;

    // 4. Find boundary after content
    std::string boundary_marker = "\r\n" + boundary + "--";
    const char* content_end = std::search(content_start, end, boundary_marker.c_str(), boundary_marker.c_str() + boundary_marker.length());
    if (content_end == end) return false;

	file_data = content_start;
    file_size = content_end - content_start;
    return true;
}

bool HTTPResponse::form_post_response(const HTTPRequest &request, const ServerConfig& serv_conf, Client &client)
{
	size_t i;
	std::string key = "boundary=";
	for(i = 0; i < request.headers.size(); i++)
	{
		if (!request.headers[i].compare(0, 13, "Content-Type:"))
			break;
	}
	if (i == request.headers.size())
	{
		this->status_code = BAD_REQUEST;
		return (error_response(serv_conf, client));
	}
	size_t pos = request.headers[i].find(";");
	if (pos == std::string::npos)
	{
		this->status_code = BAD_REQUEST;
		return (error_response(serv_conf, client));
	}
	size_t boundary_pos = request.headers[i].find(key);
	if (boundary_pos == std::string::npos)
	{
		this->status_code = BAD_REQUEST;
		return (error_response(serv_conf, client));
	}
	std::string boundary = "--" + request.headers[i].substr(boundary_pos + key.length());
	std::string filename;
	const char* file_data = NULL;
	size_t file_size = 0;
	extract_file_data(request.body, request.body_size, boundary, filename, file_data, file_size);
	size_t j;
	if (request.uri != "/uploads/")
	{
		this->status_code = PERMISSION_DENIED;
		return (error_response(serv_conf, client));
	}
	for(j = 0; j < serv_conf.locations.size() && serv_conf.locations[j].path.compare(0, 9, "/uploads/"); j++);
	//std::cout << "Upload location index: " <<  serv_conf.locations[j].upload_store << std::endl;
	if (j == serv_conf.locations.size())
	{
		this->status_code = NOT_IMPLEMENTED; // return 501 if no upload location is configured
		return (error_response(serv_conf, client));
	}
	if (!methods_allowed(serv_conf.locations[j], request.method))
	{
		this->status_code = METHOD_NOT_ALLOWED;
		return (error_response(serv_conf, client));
	}
	char buf[1000];
	getcwd(buf, sizeof(buf));
	std::string filepath = buf + serv_conf.locations[j].upload_store;
	if (serv_conf.locations[j].upload_store.empty() || access(filepath.c_str(), W_OK) != 0)
	{
		this->status_code = INTERNAL_SERVER_ERROR;
		return (error_response(serv_conf, client));
	}
	std::ofstream file ((filepath + filename).c_str(), std::ios::out | std::ios::binary);
	if (file.is_open())
	{
		//std::cout << "Writing file: " << (serv_conf.locations[j].upload_store + filename) << std::endl;
		file.write(file_data, file_size);
		file.close();
	}
	else
	{
		client.headerbuffer = "HTTP/1.1 303 See Other\r\n";
		client.headerbuffer += "Location: /uploadfailure.html\r\n";
		client.headerbuffer += "Content-Length: 0\r\n";
		client.headerbuffer += "Connection: close\r\n";
		client.headerbuffer += "Date: " + date() + "\r\n";
		client.headerbuffer += "Server: Webserv/1.0\r\n\r\n";
		return true; // return 303 See Other if file could not be opened for writing
	}
	client.headerbuffer = "HTTP/1.1 303 See Other\r\n";
	client.headerbuffer +="Location: /uploadsuccess.html\r\n";
	client.headerbuffer +="Content-Length: 0\r\n";
	client.headerbuffer +="Connection: close\r\n";
	client.headerbuffer +="Date: " + date() + "\r\n";
	client.headerbuffer +="Server: Webserv/1.0\r\n\r\n";
	return true;
}

bool HTTPResponse::form_delete_response(const HTTPRequest &request, const ServerConfig& serv_conf, Client &client)
{
	//if following the "oly text files uploadable" we only need to check the uploads directory for deletion sice everything else is off the table
	check_file(request, serv_conf);
	if (this->status_code == OK)
	{
		if (remove(this->filepath.c_str()) != 0)
		{
			this->status_code = NOT_FOUND; // return 500 if file could not be deleted
			return (error_response(serv_conf, client));
		}
		else
		{
			std::stringstream ss;
			ss << this->status_code;
			std::string string_error_code = ss.str();
			client.headerbuffer = "HTTP/1.1 " + string_error_code + " " + this->error_map[this->status_code] + "\r\n";
			client.headerbuffer += "Content-Type: text/plain\r\n";
			client.headerbuffer += "Content-Length: 0\r\n";
			client.headerbuffer += "Connection: close\r\n";
			client.headerbuffer += "Date: " + date() + "\r\n";
			client.headerbuffer += "Server: Webserv/1.0\r\n\r\n";
			return true;
		}
	}
	else
		return (error_response(serv_conf, client));
	return true;
}

// size_t HTTPResponse::parse_cgi_output(Client &client)
// {
// 	ssize_t body_size = 0;
// 	size_t pos = client.headerbuffer.find("Content-Length: ");
// 	if (pos != std::string::npos) {
// 		pos += strlen("Content-Length: "); // move past the key
// 		size_t end = client.headerbuffer.find("\r\n", pos); // find end of line
// 		if (end != std::string::npos) {
// 			std::string lengthStr = client.headerbuffer.substr(pos, end - pos);
// 			std::stringstream ss(lengthStr);
//        		ss >> body_size;
// 		}
// 	}
// 	if (body_size < 0)
// 		this->status_code = INTERNAL_SERVER_ERROR;
// 	if (body_size == 0)
// 		client.contentLength  = 0;
// 	else
// 		client.contentLength = body_size;
// 	std::cout << body_size <<std::endl;
// 	//std::cout << std::endl;
// 	return (body_size);
// }

bool HTTPResponse::form_cgi_response(const HTTPRequest& request, const ServerConfig& serv_conf, Client &client)
{
	CGIHandler cgi_handler;
	size_t i;

	for (i = 0; i < serv_conf.locations.size(); i++)
		if (serv_conf.locations[i].path.compare(0, 9, "/cgi-bin/") == 0)
			break;
	if (i == serv_conf.locations.size())
		return false; // no CGI location found
	if (cgi_handler.is_cgi_request(request, serv_conf.locations[i])) 
	{
		if (std::find(serv_conf.locations[i].allow_methods.begin(), serv_conf.locations[i].allow_methods.end(), "POST") == serv_conf.locations[i].allow_methods.end())
		{
			this->status_code = METHOD_NOT_ALLOWED;
			return (error_response(serv_conf, client));
		}
		std::string script_path = cgi_handler.get_cgi_path(request.uri, serv_conf.locations[i].path, serv_conf.locations[i].cgi_path);
		if (script_path.empty())
		{
			this->status_code = INTERNAL_SERVER_ERROR;
			return (error_response(serv_conf, client));
		}
		this->status_code = cgi_handler.process_cgi_request(request, const_cast<LocationConfig&>(serv_conf.locations[i]), serv_conf, script_path, client);
		if (this->status_code == OK) {
			std::ostringstream ss;
			client.headerbuffer += "Connection: close\r\n";
			client.headerbuffer += "Date: " + date() + "\r\n";
			client.headerbuffer += "Server: Webserv/1.0\r\n";
			ss.str("");
			ss.clear();
			ss << this->status_code;
			client.headerbuffer.insert(0, "HTTP/1.1 " + ss.str() + " " + this->error_map[this->status_code] + "\r\n");
			return true;
		}
		else
			error_response(serv_conf, client);
    }
	return false;
}

bool HTTPResponse::redirect_response(const HTTPRequest& request, const ServerConfig& serv_conf, Client &client)
{
	std::string redirect_location = resolve_path(request, serv_conf);
	if (stat(redirect_location.c_str(), &s) == 0)
	{
		if (S_ISDIR(s.st_mode) && !request.uri.empty() && request.uri.at(request.uri.size() - 1) != '/') 
		{
			this->redirection.first = 301; // 301 Moved Permanently
			this->redirection.second = request.uri + "/";
		}
	}
	if (this->redirection.first != -1 && !this->redirection.second.empty())
	{
		this->status_code = this->redirection.first; // set status code to redirection code
		client.headerbuffer = "Location: " + this->redirection.second + "\r\n"; // add Location header
		client.headerbuffer += "Content-Length: 0\r\n";
		client.headerbuffer += "Connection: close\r\n";
		client.headerbuffer += "Date: " + date() + "\r\n";
		client.headerbuffer += "Server: Webserv/1.0\r\n\r\n";
		std::stringstream ss;
		ss << this->status_code;
		std::string string_error_code = ss.str();
		client.headerbuffer.insert(0, "HTTP/1.1 " + string_error_code + " " + this->error_map[this->status_code] + "\r\n");
		return true; // return true if a redirect response is needed
	}
	return false;
}

bool HTTPResponse::form_response(const HTTPRequest& request, const ServerConfig& serv_conf, Client &client)
{
	if (this->status_code != OK)
		return (error_response(serv_conf, client)); // if status code is not OK, return error response
	this->query_string = request.query_string; // store query string from request URI
	if (redirect_response(request, serv_conf, client) == true)
		return (true); // if a redirect response is needed, return true
	if (form_cgi_response(request, serv_conf, client) == true)
		return (true);
	else if (request.method == "GET")
		return (form_get_response(request, serv_conf, client));
	else if (request.method == "POST")
		return (form_post_response(request, serv_conf, client));
	else if (request.method == "DELETE")
		return (form_delete_response(request, serv_conf, client));
	else if (request.method == "HEAD")
	{
		this->status_code = OK; // return 200 OK for HEAD requests
		client.headerbuffer = "Content-Type: text/html\r\n";
		client.headerbuffer += "Content-Length: 0\r\n";
		client.headerbuffer += "Connection: close\r\n";
		client.headerbuffer += "Date: " + date() + "\r\n";
		client.headerbuffer += "Server: Webserv/1.0\r\n\r\n";
		std::stringstream ss;
		ss << this->status_code;
		std::string string_error_code = ss.str();
		client.headerbuffer.insert(0, "HTTP/1.1 " + string_error_code + " " + this->error_map[this->status_code] + "\r\n");
		client.body_exists = false;
		return true;
	}
	return true;
}