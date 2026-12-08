#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

const int PORT = 9500;

SOCKET sock;
sockaddr_in serverAddr;
volatile bool leaving = false;

void sendMessage_(const string& msg) {
    sendto(sock, msg.c_str(), (int)msg.size(), 0,
           (sockaddr*)&serverAddr, sizeof(serverAddr));
}

DWORD WINAPI receiveMessages(LPVOID) {
    char buffer[1100];

    while (!leaving) {
        sockaddr_in from{};
        int fromLen = sizeof(from);
        int n = recvfrom(sock, buffer, sizeof(buffer), 0,
                         (sockaddr*)&from, &fromLen);

        if (n < 0) {
            if (!leaving) cout << "Server is not reachable" << endl;
            ExitProcess(leaving ? 0 : 1);
        }

        string line(buffer, n);
        cout << line << endl;
        if (line == "Server stopped") ExitProcess(0);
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

    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET) {
        cout << "Socket creation failed" << endl;
        WSACleanup();
        return 1;
    }

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = inet_addr(ip.c_str());

    cout << "Joining as " << name << " (type exit to leave)" << endl;
    sendMessage_("JOIN|" + name);

    CloseHandle(CreateThread(NULL, 0, receiveMessages, NULL, 0, NULL));

    string msg;
    while (getline(cin, msg)) {
        if (msg == "exit") break;
        sendMessage_("MSG|" + msg);
    }

    leaving = true;
    sendMessage_("LEAVE|");
    closesocket(sock);
    WSACleanup();
    return 0;
}
