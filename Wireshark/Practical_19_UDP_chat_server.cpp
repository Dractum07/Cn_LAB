#include <iostream>
#include <string>
#include <vector>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

const int PORT = 9500;

struct Client {
    sockaddr_in addr;
    string name;
};

SOCKET sock;
vector<Client> clients;
CRITICAL_SECTION lock_;
volatile bool running = true;

void sendTo(const sockaddr_in& to, const string& msg) {
    sendto(sock, msg.c_str(), (int)msg.size(), 0,
           (const sockaddr*)&to, sizeof(to));
}

int findClient(const sockaddr_in& a) {
    for (size_t i = 0; i < clients.size(); i++)
        if (clients[i].addr.sin_addr.s_addr == a.sin_addr.s_addr &&
            clients[i].addr.sin_port == a.sin_port)
            return (int)i;
    return -1;
}

void broadcast(const string& msg, int except) {
    for (size_t i = 0; i < clients.size(); i++)
        if ((int)i != except)
            sendTo(clients[i].addr, msg);
}

DWORD WINAPI readKeyboard(LPVOID) {
    string msg;
    while (getline(cin, msg)) {
        if (msg == "exit") break;
        EnterCriticalSection(&lock_);
        broadcast("Server: " + msg, -1);
        LeaveCriticalSection(&lock_);
    }
    EnterCriticalSection(&lock_);
    broadcast("Server stopped", -1);
    LeaveCriticalSection(&lock_);
    running = false;
    closesocket(sock);
    return 0;
}

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed" << endl;
        return 1;
    }
    InitializeCriticalSection(&lock_);

    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET) {
        cout << "Socket creation failed" << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Bind failed" << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    cout << "UDP chat server on port " << PORT
         << " (type a message, or exit to stop)" << endl;

    CloseHandle(CreateThread(NULL, 0, readKeyboard, NULL, 0, NULL));

    while (running) {
        char buffer[1024];
        sockaddr_in from{};
        int fromLen = sizeof(from);

        int n = recvfrom(sock, buffer, sizeof(buffer), 0,
                         (sockaddr*)&from, &fromLen);
        if (n <= 0) continue;

        string data(buffer, n);

        EnterCriticalSection(&lock_);
        int i = findClient(from);

        if (data.compare(0, 5, "JOIN|") == 0 && i < 0) {
            Client c;
            c.addr = from;
            c.name = data.substr(5);
            clients.push_back(c);
            cout << c.name << " joined from " << inet_ntoa(from.sin_addr)
                 << ":" << ntohs(from.sin_port) << endl;
            sendTo(from, "Welcome " + c.name);
            broadcast(c.name + " joined the chat", (int)clients.size() - 1);
        } else if (data.compare(0, 4, "MSG|") == 0 && i >= 0) {
            string line = clients[i].name + ": " + data.substr(4);
            cout << line << endl;
            broadcast(line, i);
        } else if (data.compare(0, 6, "LEAVE|") == 0 && i >= 0) {
            string name = clients[i].name;
            clients.erase(clients.begin() + i);
            cout << name << " left" << endl;
            broadcast(name + " left the chat", -1);
        }
        LeaveCriticalSection(&lock_);
    }

    cout << "Server stopped" << endl;
    WSACleanup();
    return 0;
}
