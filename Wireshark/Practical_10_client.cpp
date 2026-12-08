
#include <iostream>
#include <fstream>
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

int main(int argc, char* argv[]) {
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed\n";
        return 1;
    }

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(5000);

    string ip = "127.0.0.1";

    if (argc > 1)
        ip = argv[1];

    serverAddr.sin_addr.s_addr = inet_addr(ip.c_str());

if (serverAddr.sin_addr.s_addr == INADDR_NONE) {
    cout << "Invalid server IP address\n";
    closesocket(clientSocket);
    WSACleanup();
    return 1;
}

    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Connection failed\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to server!\n";

    string hello = "Hello from Client";
    sendAll(clientSocket, hello.c_str(), (int)hello.size());

    char buffer[1024] = {};

    int n = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);

    if (n <= 0) {
        cout << "Server reply not received\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    buffer[n] = '\0';
    cout << "Server says: " << buffer << endl;

    string filepath;

    if (argc > 2)
        filepath = argv[2];
    else {
        cout << "Enter file name to send: ";
        getline(cin, filepath);
    }

    ifstream file(filepath, ios::binary | ios::ate);

    if (!file) {
        cout << "File not found\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    uint64_t filesize = (uint64_t)file.tellg();
    file.seekg(0);

    size_t pos = filepath.find_last_of("/\\");
    string filename = (pos == string::npos) ? filepath : filepath.substr(pos + 1);

    string header = filename + " " + to_string(filesize) + "\n";

    if (!sendAll(clientSocket, header.c_str(), (int)header.size())) {
        cout << "File header sending failed\n";
    } else {
        bool success = true;

        while (file) {
            file.read(buffer, sizeof(buffer));
            streamsize count = file.gcount();

            if (count > 0 &&
                !sendAll(clientSocket, buffer, (int)count)) {
                success = false;
                break;
            }
        }

        if (success)
            cout << "File sent successfully!\n";
        else
            cout << "File transfer failed\n";
    }

    file.close();
    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
