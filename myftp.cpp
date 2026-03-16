#include <sys/socket.h>
#include <iostream>
#include <arpa/inet.h>
#include <unistd.h>
#include "myftpserver.h"
#include <string>
#include <fstream>
#include <cstring>
#include <limits>
#include <cstdio>

#define PORT 60007
#define SERVER_IP "172.19.49.101"

int main() {

    int sockfd = socket(AF_INET, SOCK_STREAM, 0); // Creates a socket and stores file descriptor
    if (sockfd == -1) { // Check for error
        perror("Error creating socket");
        exit(EXIT_FAILURE);
    }
	std::cout << "Successfully created socket" << std::endl;

    // Creating ipv4 address struct
    struct sockaddr_in sockaddr;
    sockaddr.sin_family = AF_INET; // Specifying internet address family to be ipv4
    sockaddr.sin_port = htons(PORT); // Host -> Network
	inet_pton(AF_INET, SERVER_IP, &sockaddr.sin_addr); // Converts to ip addr to bin

    int status = connect(sockfd, (const struct sockaddr*)&sockaddr, sizeof(sockaddr)); //
    if (status == -1) {
        perror("Error connecting to server");
        close(sockfd);
        exit(EXIT_FAILURE);
    }
	const int buf_size = 1028;
	char buffer[buf_size] = {0};
	std::cout << "Successfully connected to server" << std::endl;
	while (true) {
		std::cout << "myftp>";
		std::string input;
		std::getline(std::cin >> std::ws, input);
		//std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		//std::cin.clear();
		int count;
		if (input.find("get") == 0) {
			count = send(sockfd, input.c_str(), input.size(), 0);
			if (count == -1) continue;
			count = recv(sockfd, buffer, buf_size, 0);
			if ((std::string)buffer == "&ERROR&") {
				std::cout << "There was an error getting file" << std::endl;
			} else {
				std::ofstream recfile(&input[4], std::fstream::out);
				recfile.write(buffer, count);
				recfile.close();
			}
		} else if (input.find("put") == 0) {

			count = send(sockfd, input.c_str(), input.size(), 0); // Send command
			std::ifstream sendfile(input.substr(4), std::ios::binary); // Open in binary mode

			int error = -1;
			if (!sendfile || sendfile.fail()) {
				send(sockfd, &error, sizeof(error), 0);
				std::cout << "Error opening file. Try again." << std::endl;
				continue;
			}

			sendfile.seekg(0, std::ios::end);
			int fileSize = sendfile.tellg();
			sendfile.seekg(0, std::ios::beg);
			send(sockfd, &fileSize, sizeof(fileSize), 0);


			while (!sendfile.eof()) {
				sendfile.read(buffer, buf_size);
				int bytesRead = sendfile.gcount(); // Get actual bytes read
				send(sockfd, buffer, bytesRead, 0);
				memset(buffer, 0, buf_size);
			}

			sendfile.close();
			std::cout << "File sent successfully." << std::endl;
		} else if (input.find("delete") == 0) {
			count = send(sockfd, input.c_str(), input.size(), 0);
			count = recv(sockfd, buffer, buf_size, 0);
			if ((std::string)buffer == "ERROR") {
				std::cout << "Error deleting file" << std::endl;
			}
		} else if (input.find("ls") == 0) {
			count = send(sockfd, input.c_str(), input.size(), 0);
			count = recv(sockfd, buffer, buf_size, 0);
			std::cout << buffer << std::endl;
		} else if (input.find("cd") == 0) {
			count = send(sockfd, input.c_str(), input.size(), 0);
			count = recv(sockfd, buffer, buf_size, 0);
			std::cout << buffer << std::endl;
		} else if (input.find("mkdir") == 0) {
			count = send(sockfd, input.c_str(), input.size(), 0);
			count = recv(sockfd, buffer, buf_size, 0);
			if ((std::string)buffer == "ERROR") {
				std::cout << "Error making directory" << std::endl;
			}
		} else if (input.find("pwd") == 0) {
			count = send(sockfd, input.c_str(), input.size(), 0);
			count = recv(sockfd, buffer, buf_size, 0);
			std::cout << buffer << std::endl;
		} else if (input.find("quit") == 0) {
			count = send(sockfd, "quit", sizeof("quit"), 0);
			close(sockfd);
			std::cout << "Socket closed successfully" << std::endl;
			exit(0);
		}

		memset(buffer, 0, buf_size);
	}
    return 0;

}
