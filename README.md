# Distributed FTP Server

A client-server FTP application built with TCP sockets in C++. The server handles file operations from a connected client using a simple text-based command protocol.

## Features

- **File transfer**: `get` and `put` commands for downloading/uploading files
- **File management**: `delete`, `ls`, `mkdir`, `cd`, `pwd` for remote filesystem operations
- **Binary-safe transfers**: `put` uses chunked binary transfer with size prefixing
- **TCP socket communication**: Built on POSIX sockets with IPv4

## Architecture

- **`myftpserver`** -- Listens for a single client connection and processes commands in a loop. Uses C++17 `<filesystem>` for directory operations. Supports sequential client connections (one client at a time).
- **`myftp`** -- Interactive client that connects to the server and provides a `myftp>` prompt for issuing commands.

## Building

```bash
make        # builds both myftpserver and myftp
make clean  # removes binaries and object files
```

Requires a C++ compiler with C++17 support (uses `<filesystem>`).

## Usage

1. Start the server:
   ```bash
   ./myftpserver
   ```

2. In another terminal, start the client:
   ```bash
   ./myftp
   ```

3. Available commands at the `myftp>` prompt:
   - `get <filename>` -- Download a file from the server
   - `put <filename>` -- Upload a file to the server
   - `delete <filename>` -- Delete a file on the server
   - `ls` -- List files in the server's current directory
   - `cd <directory>` -- Change the server's working directory
   - `mkdir <directory>` -- Create a directory on the server
   - `pwd` -- Print the server's working directory
   - `quit` -- Disconnect from the server

## Configuration

The server IP and port are defined as preprocessor macros at the top of each source file. Change `SERVER_IP` and `PORT` before compiling to match your network setup:

```cpp
#define PORT 60007
#define SERVER_IP "127.0.0.1"
```
