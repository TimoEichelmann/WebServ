#include "../includes/Common.hpp"
#include "../includes/Config.hpp"
#include "../includes/HTTPRequest.hpp"
#include "../includes/HTTPResponse.hpp"
#include "../includes/CGIHandler.hpp"

int main()
{
    // prepare dummy HTTP request
    HTTPRequest request;
    request.method = "POST";
    request.uri = "/test_cgi.py";
    request.version = "HTTP/1.1";
    request.headers.push_back("Host: localhost");
    request.body = (char *)"";

    // prepare dummy LocationConfig
    LocationConfig location;
    location.cgi_handlers[".py"] = "/usr/bin/python3";
    location.cgi_path = "/www/cgi-bin";

    // prepare dummy ServerConfig
    ServerConfig server;
    server.server_name = "localhost";
    server.listen_ip = "127.0.0.1";

    //path to my test CGI script
    std::string script_path = "www/cgi-bin/test_cgi.py";

    CGIHandler cgi_handler;

    //build env for CGI
    std::vector<std::string> env = cgi_handler.build_cgi_env(request, location, server, script_path);

    // interpreter from cgi_handlers
    std::string interpreter = location.cgi_handlers[".py"];

    //Run CGI
    std::string cgi_output;
    int status = cgi_handler.run_cgi(interpreter, script_path, env, request.body, cgi_output);
    std::cout << "CGI status: " << status << std::endl;
    std::cout << "CGI output:\n" << cgi_output << std::endl;
    return 0;
}