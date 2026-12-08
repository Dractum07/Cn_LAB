
#include <iostream>
#include <string>
#include <cstring>
#include <cstdlib>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#endif

using namespace std;

int main() {
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
#else
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
#endif

    #ifdef _WIN32
    if (sock == INVALID_SOCKET) {
#else
    if (sock < 0) {
#endif
        cout << "Socket creation failed\n";
        return 1;
    }

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(9000);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (sockaddr*)&server, sizeof(server)) < 0) {
        cout << "Bind failed. Port may already be in use.\n";
        return 1;
    }

    const int TOTAL = 8;

    bool received[TOTAL] = {};
    bool dropped = false;
    int base = 0;

    cout << "\nSelective Repeat Receiver Started\n";
    cout << "Waiting for frames...\n\n";

    while (base < TOTAL) {
        char buffer[1024] = {};
        sockaddr_in sender{};

#ifdef _WIN32
        int senderLen = sizeof(sender);
#else
        socklen_t senderLen = sizeof(sender);
#endif

        int n = recvfrom(sock, buffer, sizeof(buffer) - 1, 0,
                         (sockaddr*)&sender, &senderLen);

        if (n <= 0)
            continue;

        buffer[n] = '\0';
        string message(buffer);

        if (message.rfind("DATA|", 0) != 0)
            continue;

        size_t pos = message.find('|', 5);
        if (pos == string::npos)
            continue;

        int seq = stoi(message.substr(5, pos - 5));
        string data = message.substr(pos + 1);

        if (seq < 0 || seq >= TOTAL)
            continue;

        cout << "Received Frame " << seq << endl;

        if (seq == 2 && !dropped) {
            cout << "Frame 2 intentionally dropped!\n\n";
            dropped = true;
            continue;
        }

        if (!received[seq]) {
            received[seq] = true;
            cout << "Buffered Frame " << seq << endl;
        } else {
            cout << "Duplicate Frame " << seq << endl;
        }

        string ack = "ACK|" + to_string(seq);

        sendto(sock, ack.c_str(), ack.size(), 0,
               (sockaddr*)&sender, senderLen);

        cout << "Sent ACK for Frame " << seq << endl;

        while (base < TOTAL && received[base]) {
            cout << "Delivered Frame " << base << " to upper layer\n";
            base++;
        }

        cout << endl;
    }

    cout << "All frames received successfully!\n";

#ifdef _WIN32
    closesocket(sock);
    WSACleanup();
#else
    close(sock);
#endif

    return 0;
}
