
#include <iostream>
#include <string>
#include <sstream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(5000);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    const int totalPackets = 6;
    const int windowSize = 4;

    int base = 0;
    int nextSeq = 0;

    cout << "Go-Back-N Sender Started\n";
    cout << "Window Size: " << windowSize << endl;

    while (base < totalPackets) {

        while (nextSeq < base + windowSize &&
               nextSeq < totalPackets) {

            string packet = "DATA|" + to_string(nextSeq) +
                            "|Message" + to_string(nextSeq);

            sendto(clientSocket, packet.c_str(), packet.size(), 0,
                (sockaddr*)&serverAddr, sizeof(serverAddr));

            cout << "\nSent Packet: " << nextSeq << endl;

            nextSeq++;
            Sleep(100);
        }

        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(clientSocket, &readfds);

        timeval timeout;
        timeout.tv_sec = 2;
        timeout.tv_usec = 0;

        int result = select(0, &readfds, NULL, NULL, &timeout);

        if (result > 0) {
            char buffer[1024] = {};
            sockaddr_in receiverAddr{};
            int addrLen = sizeof(receiverAddr);

            int bytes = recvfrom(clientSocket, buffer,
                sizeof(buffer) - 1, 0,
                (sockaddr*)&receiverAddr, &addrLen);

            if (bytes == SOCKET_ERROR)
                continue;

            string message(buffer);
            stringstream ss(message);

            string type;
            int ack;

            getline(ss, type, '|');
            ss >> ack;

            if (type == "ACK" && ack > base && ack <= nextSeq) {
                base = ack;
                cout << "\nReceived Cumulative ACK: " << ack << endl;
            }
        }
        else if (result == 0) {
            cout << "\nTimeout! Go-Back-N Retransmission\n";

            for (int i = base; i < nextSeq; i++) {
                string packet = "DATA|" + to_string(i) +
                                "|Message" + to_string(i);

                sendto(clientSocket, packet.c_str(), packet.size(), 0,
                    (sockaddr*)&serverAddr, sizeof(serverAddr));

                cout << "Retransmitting Packet: " << i << endl;
                Sleep(100);
            }
        }
    }

    cout << "\nAll packets transmitted successfully!\n";

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
