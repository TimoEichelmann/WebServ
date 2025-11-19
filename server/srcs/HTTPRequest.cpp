#include "../includes/HTTPRequest.hpp"

HTTPRequest::HTTPRequest() : query_string(""), body(NULL), body_allowed(false), chunked(false), chunk_size(CHUNK_SIZE_UNSET), body_size(0), state(RequestLine), host_set(false)
{
	//Default Constructor
}


HTTPRequest::HTTPRequest(const HTTPRequest& other)
{
	//Copy Constructor
	this->method = other.method;
	this->uri = other.uri;
	this->version = other.version;
	this->headers = other.headers;
	this->body_size = other.body_size;
	this->body_allowed = other.body_allowed;
	this->chunked = other.chunked;
	this->chunk_size = other.chunk_size;
	this->query_string = other.query_string;
	if (other.body)
	{
		this->body = new char[other.body_size]; // +1 for null terminator
		std::memcpy(this->body, other.body, other.body_size);
	}
	else
	{
		this->body = NULL;
	}
	this->state = other.state;
}

HTTPRequest& HTTPRequest::operator=(const HTTPRequest& other)
{
	//Copy Assignment Constructor
	if (other.body)
	{
		this->body = new char[other.body_size]; // +1 for null terminator
		std::memcpy(this->body, other.body, other.body_size);
	}
	else
	{
		this->body = NULL;
	}
	return *this;
}

HTTPRequest::~HTTPRequest()
{
	//Destructor
	if (this->body)
	{	
		delete[] this->body;
		this->body = NULL;
	}
}

std::vector<char>::iterator find_delimiter(std::vector<char> &request)
{
	const char delimiter[] = "\r\n";
	std::vector<char>::iterator pos = std::search(request.begin(), request.end(), delimiter, delimiter + 2);
	return pos;
}

std::string read_next_line(std::vector<char> &request/*, bool chunked*/)
{
	std::string line;
	
	std::vector<char>::iterator pos = find_delimiter(request);
	if (pos == request.end())
		return "";
	if (pos == request.begin())
		line = "\r\n";
	else
		line = std::string(request.begin(), pos); //convert vector to string
	request.erase(request.begin(), pos + 2); //remove the line from the request
	return line;
}

bool HTTPRequest::is_valid_request_line(const std::string& line) 
{	
    size_t pos1 = line.find(' ');
    if (pos1 == std::string::npos || pos1 == 0)
		throw BAD_REQUEST;
    size_t pos2 = line.find(' ', pos1 + 1);
    if (pos2 == std::string::npos || pos2 == pos1 + 1)
		throw BAD_REQUEST;
	// Check for extra spaces
    if (line.find(' ', pos2 + 1) != std::string::npos )
		throw BAD_REQUEST;

    this->method = line.substr(0, pos1);
    this->uri = line.substr(pos1 + 1, pos2 - pos1 - 1);
    this->version = line.substr(pos2 + 1);

	if (this->uri.find("?") != std::string::npos)
	{
		size_t pos = this->uri.find("?");
		this->query_string = this->uri.substr(pos + 1);
		this->uri = this->uri.substr(0, pos);
	}
	// add potential checks for ressource access per method here and throw appropriate error code + write handler to catch and form response
    if (this->version != "HTTP/1.1")
		throw VERSION_NOT_SUPPORTED; 
	if (this->method != "GET" && this->method != "DELETE"
		&& this->method != "POST" && this->method != "HEAD")
		throw NOT_IMPLEMENTED;
	if (this->uri.find("..") != std::string::npos)
		throw PERMISSION_DENIED;
	if (this->uri[0] != '/')
		throw BAD_REQUEST;
	return true;
}

bool HTTPRequest::is_valid_header(std::string& line, size_t& header_size, std::vector<ServerConfig*>& portspecific_servers)
{
	header_size += line.size() + 2;
	if (header_size >= MAX_HEADER_SIZE)
		throw BAD_REQUEST;

	size_t pos = line.find(':');
	if (pos == 0 || pos == std::string::npos || pos == line.size() - 1)
		throw BAD_REQUEST;
	//removing all header-content preeceding LWS and replacing it with a single SP (RFC 4.2)
	while (line[pos + 1] == ' ' || line[pos + 1] == '\t')
		line.erase(pos + 1, 1);
	line.insert(pos + 1, " ", 1);
	for (size_t i = 0; i < line.size(); i++)
	{
		// Check for control characters which are not allowed since HTTP is a text based protocol
		if ((line[i] >= 0 && line[i] <= 31) || line[i] == 127)
			throw BAD_REQUEST;
	}

	if (line.substr(0, 14) == "Content-Length" || line.substr(0, 26) == "Transfer-Encoding: chunked") //body in requests is only allowed if one of these is present (RFC 4.3)
	{	
		this->body_allowed = true;
		if (line.substr(0, 18) == "Content-Length: 0")
			this->body_allowed = false;
		if (line.substr(0, 26) == "Transfer-Encoding: chunked") //in case this header is set Content-Length must be ignored (RFC 4.3)
		{
			this->body_size = 0;
			this->chunked = true;
		}
		else
			std::istringstream(line.substr(15)) >> this->body_size;
	}
	if (line.substr(0, 5) == "Host:")
	{
		this->host_set = true;
		std::string host = line.substr(pos +2);
		if (host.empty())
			this->serv_conf = portspecific_servers[0];
		else
		{
			size_t i;
			for (i = 0; i < portspecific_servers.size(); i++)
			{
				if (portspecific_servers[i]->server_name == host)
				{
					this->serv_conf = portspecific_servers[i];
					break;
				}
			}
			if (i == portspecific_servers.size() && !portspecific_servers.empty())
			{
				this->serv_conf = portspecific_servers[0]; // default serve
			}
			else if (portspecific_servers.size() == 0)
				throw std::runtime_error("No server config found for this port");
		}
	}
	return true;
}

unsigned int hex_to_decimal(std::string& line) {
	size_t pos = line.find(";");
	if (pos != std::string::npos)
		line = line.substr(0, pos);
    std::stringstream ss;
    ss << std::hex << line;
    unsigned int value;
    ss >> value;
    return value;
}

bool	HTTPRequest::parse_chunked_body(std::vector<char> &request, ServerConfig serv_conf)
{
	std::vector<char> tmp_body;

	while (this->state != Done)
	{
		if (chunk_size == CHUNK_SIZE_UNSET)
		{
			std::vector<char>::iterator pos = find_delimiter(request);
			if (pos == request.end())
				return false;
			std::string num(request.begin(), pos + 2);
			chunk_size = hex_to_decimal(num);
			request.erase(request.begin(), pos + 2); //remove the line from the request
		}
		if (chunk_size == 0 && find_delimiter(request) == request.begin())
		{
			if (tmp_body.size() > serv_conf.client_max_body_size)
				throw PAYLOAD_TOO_LARGE;
			this->state = Done;
			this->body = new char[tmp_body.size()];
			std::memcpy(this->body, &tmp_body[0], tmp_body.size());
			this->body_size = tmp_body.size();
			this->state = Done;
		}
		if (chunk_size != 0 && chunk_size != CHUNK_SIZE_UNSET)
		{
			std::vector<char>::iterator pos = find_delimiter(request);
			if (chunk_size != static_cast<size_t>(pos - request.begin()))
				return (false);
			tmp_body.resize(tmp_body.size() + chunk_size);
			std::copy(request.begin(), request.begin() + chunk_size, tmp_body.end() - chunk_size);
			request.erase(request.begin(), pos + 2);
			chunk_size = CHUNK_SIZE_UNSET;
		}
	}
	return true;
}

bool HTTPRequest::parse_request(std::vector<char> &request, std::vector<ServerConfig*>& portspecific_servers)
{
	size_t header_size = 0;
	//this->serv_conf = portspecific_servers[0];

	while (this->state != Done && this->state != Body/*&& this->state != Error*/) 
	{
		std::string line = read_next_line(request/*, this->chunked*/);
		if (line.empty())
			return false;
		switch (this->state) {
			case RequestLine:
				if (line == "\r\n"){}; //ingore preceding empty line (RFC 2616/4.1)
				if (is_valid_request_line(line))
					this->state = Header;
				else
					return false;
				break;
			case Header:
				if (line == "\r\n") 
				{
					if (this->method == "POST" && this->body_allowed)
						this->state = Body;
					else
						this->state = Done;
				} 
				else if (is_valid_header(line, header_size, portspecific_servers))
				{
					// store header
					this->headers.push_back(line);
				}
				break;
			case Body:
				break;
			case Done:
				break;

		}
	}
	if (this->state == Body)
	{
		if (this->chunked)
		{
			if (!parse_chunked_body(request, *serv_conf))
				return false;
			//reading and resuming control up until 0\r\n
		}
		else
		{
			if (this->body_size > serv_conf->client_max_body_size)
				throw PAYLOAD_TOO_LARGE;
			if (this->body_size > request.size())
			{
				return false;
			}
			this->body = new char[this->body_size];
			std::copy(request.begin(), request.begin() + this->body_size, this->body);
			this->state = Done;
		}
	}
	//std::cout << "URI: " << this->uri << std::endl;
	//std::cout << "Version: " << this->version << std::endl;
	//std::cout << "Headers: " << std::endl;
	//for (size_t i = 0; i < this->headers.size(); i++){
	//	std::cout << this->headers[i] << std::endl;
	// }
	//std::cout << "bodyallowed:" << this->body_allowed << std::endl;
	//std::cout << "Body: " << this->body << "\n\n" << std::endl;
	if (this->state == Done)
	{
		int flag = 0;
		for (size_t i = 0; i < this->headers.size(); i++)
		{
			if (this->headers[i].compare(0, 6, "Host: ") == 0)
				flag = 1;
		}
		if (flag == 0)
			throw BAD_REQUEST;
		return true;	
	}
	return false;
}
