#include <iostream>
#include <string>
#include <vector>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

const int PORT = 8000;

SOCKET serverSocket;
vector<SOCKET> clients;
CRITICAL_SECTION lock_;
volatile bool running = true;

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

bool recvLine(SOCKET s, string& data) {
    data.clear();
    char ch;
    while (data.size() < 1000) {
        if (recv(s, &ch, 1, 0) <= 0) return false;
        if (ch == '\n') return true;
        if (ch != '\r') data += ch;
    }
    return false;
}

void broadcast(const string& msg, SOCKET except) {
    EnterCriticalSection(&lock_);
    for (size_t i = 0; i < clients.size(); i++)
        if (clients[i] != except)
            sendLine(clients[i], msg);
    LeaveCriticalSection(&lock_);
}

DWORD WINAPI handleClient(LPVOID arg) {
    SOCKET s = (SOCKET)arg;
    string name, msg;

    if (recvLine(s, name)) {
        cout << name << " joined (thread " << GetCurrentThreadId() << ")"
             << endl;
        broadcast(name + " joined the chat", s);

        while (recvLine(s, msg) && msg != "exit") {
            cout << name << ": " << msg << endl;
            broadcast(name + ": " + msg, s);
        }

        cout << name << " left" << endl;
        broadcast(name + " left the chat", s);
    }

    EnterCriticalSection(&lock_);
    for (size_t i = 0; i < clients.size(); i++) {
        if (clients[i] == s) {
            clients.erase(clients.begin() + i);
            break;
        }
    }
    LeaveCriticalSection(&lock_);
    closesocket(s);
    return 0;
}

DWORD WINAPI readKeyboard(LPVOID) {
    string msg;
    while (getline(cin, msg)) {
        if (msg == "exit") break;
        broadcast("Server: " + msg, INVALID_SOCKET);
    }
    running = false;
    closesocket(serverSocket);
    return 0;
}

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed" << endl;
        return 1;
    }
    InitializeCriticalSection(&lock_);

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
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

    listen(serverSocket, 10);
    cout << "TCP chat server on port " << PORT
         << " (type a message, or exit to stop)" << endl;

    CloseHandle(CreateThread(NULL, 0, readKeyboard, NULL, 0, NULL));

    while (running) {
        SOCKET s = accept(serverSocket, NULL, NULL);
        if (s == INVALID_SOCKET) break;

        EnterCriticalSection(&lock_);
        clients.push_back(s);
        LeaveCriticalSection(&lock_);

        CloseHandle(CreateThread(NULL, 0, handleClient, (LPVOID)s, 0, NULL));
    }

    EnterCriticalSection(&lock_);
    for (size_t i = 0; i < clients.size(); i++)
        shutdown(clients[i], SD_BOTH);
    LeaveCriticalSection(&lock_);

    Sleep(300);
    cout << "Server stopped" << endl;
    WSACleanup();
    return 0;
}
