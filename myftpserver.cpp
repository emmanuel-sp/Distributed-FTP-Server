#include <sys/socket.h>
#include <iostream>
#include <arpa/inet.h>
#include <unistd.h>
#include "myftpserver.h"
#include <cstring>
#include <string>
#include <fstream>
#include <filesystem>
#include <cstdio>

#define PORT 60007
#define SERVER_IP "172.19.49.101"

namespace fs = std::filesystem;

std::string get_stem(const fs::path& p) { return fs::path(p.string()).filename(); }
int main() {
    int buf_size = 1028;
    char * buffer = (char *)malloc(buf_size);
	std::string starting_directory = fs::current_path().string();
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    //addr.sin_addr.s_addr = INADDR_ANY;
	inet_pton(AF_INET, SERVER_IP, &addr.sin_addr);
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd == -1) {
        perror("Failure opening socket");
        exit(EXIT_FAILURE);
    }
	std::cout << "Server socket created!" << std::endl;
    int status = bind(sockfd, (const struct sockaddr *)&addr, sizeof(addr));
    if (status == -1) {
        close(sockfd);
        perror("Failure binding socket");
        exit(EXIT_FAILURE);
    }
	std::cout << "Server binded to port " << PORT << std::endl;
    status = listen(sockfd, 3);
    if (status == -1) {
        close(sockfd);
        perror("Failure listening");
        exit(EXIT_FAILURE);
    }
	std::cout << "Server listening on port " << PORT << std::endl;

    struct sockaddr_in clientaddr;
    socklen_t size = sizeof(clientaddr);
    while (true) {
        memset(buffer, 0, buf_size);
        int clientsockfd = accept(sockfd, (struct sockaddr *)&clientaddr, &size);
        if (clientsockfd == -1) {
            perror("Failure to connect with client");
            continue;
        }
		std::cout << "Server connected with client!" << std::endl;

        while (true) {
			memset(buffer, 0, buf_size);
            int count =  recv(clientsockfd, buffer, buf_size - 1, 0);
			if (count <= 0) {
				std::cout << "Error receiving from client! Disconnecting!" << std::endl;
				close(clientsockfd);
				break;
			}
			std::string input = buffer;

			if (input.find("get") == 0) {
				std::string file = (std::string)(buffer + 4);
				std::ifstream sendfile(file, std::ifstream::in);
				if (sendfile.fail()) {
					send(clientsockfd, "&ERROR&", sizeof("&ERROR&"), 0);
					continue;
				}
				sendfile.seekg(0, sendfile.end);
				int length = sendfile.tellg();
				sendfile.seekg(0, sendfile.beg);
				memset(buffer, 0, buf_size);
				sendfile.read(buffer, length);
				count = send(clientsockfd, buffer, length, 0);
				sendfile.close();
			} else if (input.find("put") == 0) {
				std::string filename = std::string(buffer + 4);


				int fileSize = 0;
				count = recv(clientsockfd, &fileSize, sizeof(fileSize), 0);
				if (fileSize == -1) {
					continue;
				}
				char buffer[1024];
				int totalReceived = 0;
				std::ofstream recfile(filename, std::ios::binary); // Open in binary mode
				while (totalReceived < fileSize) {
					int count = recv(clientsockfd, buffer, sizeof(buffer), 0);
					if (count <= 0) break; // Connection closed or error

					recfile.write(buffer, count);
					totalReceived += count;
				}

				recfile.close();
				std::cout << "File received successfully: " << filename << std::endl;
			} else if (input.find("delete") == 0) {
				std::string file = (std::string)(buffer + 7);
				std::string response;
				if (remove(file.c_str()) == 0) {
					response = "SUCCESS";
				} else {
					response = "FAIL";
				}
				count = send(clientsockfd, response.c_str(), response.size(), 0);
			} else if (input.find("ls") == 0) {
				int length = 0;
				std::string directories_str = "";
				for (const auto & entry : fs::directory_iterator(".")) {
					length += get_stem(entry).size() + 1;
					directories_str += (get_stem(entry) + " ");
				}
				if (length == 0) {
					directories_str = "No entries found!";
					length = 17;
				}
				count = send(clientsockfd, directories_str.c_str(), length, 0);
			} else if (input.find("cd") == 0) {
				std::string file = (std::string)(buffer + 3);
				std::string response;
				if (chdir(file.c_str()) == 0) {
					response = "Successfully changed directory!";
				} else {
					response = "Error changing directory!";
				}
				count = send(clientsockfd, response.c_str(), response.size(), 0);
			} else if (input.find("mkdir") == 0) {
				std::string directory = std::string(buffer + 6); // Extract directory name
				std::string response;

				try {
					if (fs::create_directory(directory)) {
						response = "SUCCESS";
					} else {
						response = "FAIL: Directory already exists or could not be created.";
					}
				} catch (const std::exception &e) {
					response = "FAIL: Exception occurred - " + std::string(e.what());
				}

				count = send(clientsockfd, response.c_str(), response.size(), 0);
				if (count == -1) {
					perror("Error sending response");
				}
			} else if (input.find("pwd") == 0) {
				int length = fs::current_path().string().size();
				count = send(clientsockfd, fs::current_path().c_str(), length, 0);
			} else if (input.find("quit") == 0) {
				close(clientsockfd);
				chdir(starting_directory.c_str());
				std::cout << "Client socket successfully closed!" << std::endl;
				break;
			} else {
				std::cout << "Command unrecognized! Try again!" << std::endl;
			}
        }
    }

    return 0;
}
