#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

const int PORT = 8000;

volatile bool leaving = false;

bool sendLine(SOCKET s, const string& data) {
    string msg = data + "\n";
    int total = 0;
    while (total < (int)msg.size()) {
        int n = send(s, msg.c_str() + total, (int)msg.size() - total, 0);
        if (n <= 0) return false;
        total += n;
    }
    return true;
}

DWORD WINAPI receiveMessages(LPVOID arg) {
    SOCKET s = (SOCKET)arg;
    string line;
    char ch;

    while (recv(s, &ch, 1, 0) > 0) {
        if (ch == '\n') {
            cout << line << endl;
            line.clear();
        } else {
            line += ch;
        }
    }

    if (!leaving) {
        cout << "Server disconnected" << endl;
        ExitProcess(0);
    }
    return 0;
}

int main(int argc, char* argv[]) {
    string ip = argc > 1 ? argv[1] : "127.0.0.1";
    string name;

    if (argc > 2) {
        name = argv[2];
    } else {
        cout << "Enter your name: ";
        getline(cin, name);
    }

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed" << endl;
        return 1;
    }

    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == INVALID_SOCKET) {
        cout << "Socket creation failed" << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = inet_addr(ip.c_str());

    if (connect(s, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Connection failed. Start the server first." << endl;
        closesocket(s);
        WSACleanup();
        return 1;
    }

    cout << "Connected as " << name << " (type exit to leave)" << endl;
    sendLine(s, name);

    HANDLE receiver = CreateThread(NULL, 0, receiveMessages,
                                   (LPVOID)s, 0, NULL);

    string msg;
    while (getline(cin, msg)) {
        if (!sendLine(s, msg) || msg == "exit") break;
    }

    leaving = true;
    shutdown(s, SD_SEND);
    WaitForSingleObject(receiver, 1000);
    CloseHandle(receiver);
    closesocket(s);
    WSACleanup();
    return 0;
}
