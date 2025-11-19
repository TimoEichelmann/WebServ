# WebServ

## Overview
WebServ is a lightweight HTTP server written in pure C++ using non-blocking sockets and the `poll()` system call for asynchronous, event-driven client handling.  
It supports serving static files, file uploads/downloads, routing, and handling multiple concurrent clients.  
The server accepts a configuration file similar to Nginx to define routes, methods, error pages, and server settings.

## Features
- Non-blocking sockets with `poll()`-based multiplexing  
- Concurrent request handling  
- HTTP/1.1 request parsing (methods, headers, body)  
- Static file serving  
- File uploads and downloads  
- Configurable routes and server blocks  
- Graceful error handling and custom error pages  
- Directory listing (if enabled)  
- Autoindexing (if enabled)  
- Redirection (if enabled)  
- Configurable security measures (allowed HTTP methods, max request body size)  
- Optional CGI execution for specific routes (example: Python CGI script)  

## Approach
The server:
1. Accepts incoming connections  
2. Tracks each client using file descriptors monitored by `poll()`  
3. Receives data incrementally (supports partial requests)  
4. Parses HTTP requests once a full message is received  
5. Routes the request based on the configuration file  
6. Generates and sends the appropriate HTTP response  
7. Cleans up closed connections  

Because all network I/O runs through a single `poll()` loop, the server can handle multiple clients efficiently without multi-threading.

## Usage
Compile:
```bash
make
```

Run:
```bash

./webserv [optional_config_file]
```

If no config file is provided, a default configuration is used.

## Authors
Timo Eichelmann, [Helen Sirenko](https://github.com/hsirenko)
