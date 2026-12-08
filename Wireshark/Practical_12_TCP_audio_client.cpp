#include <iostream>
#include <fstream>
#include <string>
#include <cstdint>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

const int PORT = 5000;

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

int main(int argc, char* argv[]) {
    string ip = argc > 1 ? argv[1] : "127.0.0.1";
    string filepath = argc > 2 ? argv[2] : "sample_audio.mp3";

    ifstream file(filepath.c_str(), ios::binary | ios::ate);
    if (!file) {
        cout << "File not found: " << filepath << endl;
        return 1;
    }
    uint64_t filesize = (uint64_t)file.tellg();
    file.seekg(0);

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed" << endl;
        return 1;
    }

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed" << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = inet_addr(ip.c_str());

    if (serverAddr.sin_addr.s_addr == INADDR_NONE) {
        cout << "Invalid server IP address" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Connection failed. Start the server first." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }
    cout << "Connected to server " << ip << ":" << PORT << endl;

    size_t pos = filepath.find_last_of("/\\");
    string filename = (pos == string::npos) ? filepath
                                            : filepath.substr(pos + 1);
    string header = filename + " " + to_string(filesize) + "\n";

    bool success = sendAll(clientSocket, header.c_str(), (int)header.size());

    char buffer[4096];
    while (success && file) {
        file.read(buffer, sizeof(buffer));
        int count = (int)file.gcount();
        if (count > 0)
            success = sendAll(clientSocket, buffer, count);
    }

    if (success) {
        cout << "Sent " << filename << " (" << filesize << " bytes)" << endl;
        string reply;
        if (recvLine(clientSocket, reply))
            cout << "Server says: " << reply << endl;
    } else {
        cout << "File transfer failed" << endl;
    }

    file.close();
    closesocket(clientSocket);
    WSACleanup();
    return success ? 0 : 1;
}
