#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstdint>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

const int PORT = 5001;

bool sendAll(SOCKET s, const char* data, int len) {
    int sent = 0;
    while (sent < len) {
        int n = send(s, data + sent, len - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }
    return true;
}

bool recvLine(SOCKET s, string& line) {
    line.clear();
    char c;
    while (line.size() < 1024) {
        if (recv(s, &c, 1, 0) <= 0) return false;
        if (c == '\n') return true;
        line += c;
    }
    return false;
}

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed" << endl;
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed" << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Bind failed" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    listen(serverSocket, 5);
    cout << "Video server waiting on port " << PORT << "..." << endl;

    sockaddr_in clientAddr{};
    int clientSize = sizeof(clientAddr);
    SOCKET clientSocket = accept(serverSocket, (sockaddr*)&clientAddr,
                                 &clientSize);
    if (clientSocket == INVALID_SOCKET) {
        cout << "Accept failed" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected from " << inet_ntoa(clientAddr.sin_addr)
         << ":" << ntohs(clientAddr.sin_port) << endl;

    string header;
    if (!recvLine(clientSocket, header)) {
        cout << "File header not received" << endl;
    } else {
        istringstream iss(header);
        string filename;
        uint64_t filesize;

        if (!(iss >> filename >> filesize) ||
            filename == "." || filename == ".." ||
            filename.find_first_of("/\\:") != string::npos) {
            cout << "Invalid file information" << endl;
        } else {
            ofstream file(("received_" + filename).c_str(), ios::binary);
            if (!file) {
                cout << "Cannot create output file" << endl;
            } else {
                cout << "Receiving " << filename << " (" << filesize
                     << " bytes)" << endl;

                char buffer[4096];
                uint64_t total = 0;

                while (total < filesize) {
                    uint64_t left = filesize - total;
                    int want = left > sizeof(buffer)
                        ? (int)sizeof(buffer) : (int)left;
                    int n = recv(clientSocket, buffer, want, 0);
                    if (n <= 0) break;
                    file.write(buffer, n);
                    total += n;
                }
                file.close();

                string reply = (total == filesize)
                    ? "Video file received successfully\n"
                    : "Video file transfer failed\n";
                cout << reply;
                cout << "Saved as received_" << filename << " (" << total
                     << " bytes)" << endl;
                sendAll(clientSocket, reply.c_str(), (int)reply.size());
            }
        }
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();
    return 0;
}
