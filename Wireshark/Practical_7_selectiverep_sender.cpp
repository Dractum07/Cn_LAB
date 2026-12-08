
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
#include <sys/time.h>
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

    sockaddr_in receiver{};
    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(9000);
    receiver.sin_addr.s_addr = inet_addr("127.0.0.1");

#ifdef _WIN32
    DWORD timeout = 1000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
               (const char*)&timeout, sizeof(timeout));
#else
    timeval timeout{1, 0};
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
               &timeout, sizeof(timeout));
#endif

    const int TOTAL = 8;
    const int WINDOW = 4;

    bool acked[TOTAL] = {};
    int base = 0;
    int next = 0;

    cout << "\nSelective Repeat Sender Started\n";

    while (base < TOTAL) {

        while (next < TOTAL && next < base + WINDOW) {
            string message = "DATA|" + to_string(next) +
                             "|Packet_" + to_string(next);

            sendto(sock, message.c_str(), message.size(), 0,
                   (sockaddr*)&receiver, sizeof(receiver));

            cout << "Sent Frame " << next << endl;
            next++;
        }

        char buffer[1024] = {};
        sockaddr_in from{};

#ifdef _WIN32
        int fromLen = sizeof(from);
#else
        socklen_t fromLen = sizeof(from);
#endif

        int n = recvfrom(sock, buffer, sizeof(buffer) - 1, 0,
                         (sockaddr*)&from, &fromLen);

        if (n > 0) {
            buffer[n] = '\0';
            string response(buffer);

            if (response.rfind("ACK|", 0) == 0) {
                int seq = stoi(response.substr(4));

                if (seq >= 0 && seq < TOTAL && !acked[seq]) {
                    acked[seq] = true;
                    cout << "Received ACK for Frame " << seq << endl;
                }

                while (base < TOTAL && acked[base]) {
                    base++;
                }
            }
        } else {
            cout << "\nTimeout! Retransmitting unacknowledged frames.\n";

            for (int i = base; i < next; i++) {
                if (!acked[i]) {
                    string message = "DATA|" + to_string(i) +
                                     "|Packet_" + to_string(i);

                    sendto(sock, message.c_str(), message.size(), 0,
                           (sockaddr*)&receiver, sizeof(receiver));

                    cout << "Retransmitted Frame " << i << endl;
                }
            }
        }
    }

    cout << "\nAll frames acknowledged successfully!\n";

#ifdef _WIN32
    closesocket(sock);
    WSACleanup();
#else
    close(sock);
#endif

    return 0;
}
