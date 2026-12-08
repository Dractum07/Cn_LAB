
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

    SOCKET serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in serverAddr{}, clientAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(5000);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr));

    int clientLen = sizeof(clientAddr);
    const int totalPackets = 6;
    int expected = 0;
    bool dropped = false;

    cout << "Receiver started. Waiting for packets...\n";

    while (expected < totalPackets) {
        char buffer[1024] = {};

        int bytes = recvfrom(serverSocket, buffer, sizeof(buffer) - 1,
            0, (sockaddr*)&clientAddr, &clientLen);

        if (bytes == SOCKET_ERROR)
            continue;

        string message(buffer);
        stringstream ss(message);

        string type, payload;
        int seq;

        getline(ss, type, '|');
        ss >> seq;
        getline(ss, payload);

        if (type == "DATA") {
            cout << "\nReceived DATA Packet: " << seq;

            if (seq == 2 && !dropped) {
                cout << " -> Simulated packet loss";
                dropped = true;
            }
            else if (seq == expected) {
                cout << " -> Accepted";
                expected++;
            }
            else {
                cout << " -> Discarded (Out of order)";
            }

            string ack = "ACK|" + to_string(expected);

            sendto(serverSocket, ack.c_str(), ack.size(), 0,
                (sockaddr*)&clientAddr, clientLen);

            cout << "\nSent Cumulative ACK: " << expected << endl;
        }
    }

    cout << "\nAll packets received successfully!\n";

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
