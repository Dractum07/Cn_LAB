
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstdint>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

bool sendAll(SOCKET s, const char* data, int len) {
    int sent = 0;
    while (sent < len) {
        int n = send(s, data + sent, len - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }
    return true;
}

bool recvExact(SOCKET s, char* data, int len) {
    int received = 0;
    while (received < len) {
        int n = recv(s, data + received, len - received, 0);
        if (n <= 0) return false;
        received += n;
    }
    return true;
}

bool recvLine(SOCKET s, string& line) {
    line.clear();
    char c;
    while (line.size() < 1024) {
        if (!recvExact(s, &c, 1)) return false;
        if (c == '\n') return true;
        line += c;
    }
    return false;
}

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed\n";
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(5000);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Bind failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    listen(serverSocket, 5);

    cout << "Server waiting for client...\n";

    SOCKET clientSocket = accept(serverSocket, NULL, NULL);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Accept failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected!\n";

    char buffer[1024] = {};

    int n = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);

    if (n <= 0) {
        cout << "Hello message not received\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    buffer[n] = '\0';
    cout << "Client says: " << buffer << endl;

    string reply = "Hello from Server";
    sendAll(clientSocket, reply.c_str(), (int)reply.size());

    string header;

    if (!recvLine(clientSocket, header)) {
        cout << "File header not received\n";
    } else {
        istringstream iss(header);
        string filename;
        uint64_t filesize;

        if (!(iss >> filename >> filesize) ||
            filename == "." || filename == ".." ||
            filename.find_first_of("/\\") != string::npos) {
            cout << "Invalid file information\n";
        } else {
            ofstream file("received_" + filename, ios::binary);

            if (!file) {
                cout << "Cannot create output file\n";
            } else {
                uint64_t remaining = filesize;
                bool success = true;

                while (remaining > 0) {
                    int chunk = (remaining > sizeof(buffer))
                        ? sizeof(buffer) : (int)remaining;

                    if (!recvExact(clientSocket, buffer, chunk)) {
                        success = false;
                        break;
                    }

                    file.write(buffer, chunk);
                    remaining -= chunk;
                }

                file.close();

                if (success)
                    cout << "File received successfully: received_"
                         << filename << endl;
                else
                    cout << "File transfer failed\n";
            }
        }
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
