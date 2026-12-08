
#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

int calculateCRC(string data) {
    int crc = 0;

    for (unsigned char ch : data) {
        crc ^= ch;

        for (int i = 0; i < 8; i++) {
            if (crc & 0x80)
                crc = ((crc << 1) ^ 0x07) & 0xFF;
            else
                crc = (crc << 1) & 0xFF;
        }
    }

    return crc;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in server, client;

    server.sin_family = AF_INET;
    server.sin_port = htons(5000);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(sock, (sockaddr*)&server, sizeof(server));

    cout << "CRC Receiver Started..." << endl;
    cout << "Waiting for packets..." << endl;

    while (true) {
        char buffer[1024];

        int clientSize = sizeof(client);

        int bytes = recvfrom(sock, buffer, sizeof(buffer), 0,
                             (sockaddr*)&client, &clientSize);

        if (bytes <= 0)
            continue;

        if (bytes < 1) {
            cout << "Invalid packet" << endl;
            continue;
        }

        string packet(buffer, bytes);

        string message = packet.substr(0, bytes - 1);

        int receivedCRC =
            (unsigned char)packet[bytes - 1];

        int calculatedCRC = calculateCRC(message);

        cout << "\nPacket Received" << endl;
        cout << "Message: " << message << endl;

        cout << "Received CRC: "
             << hex << receivedCRC << dec << endl;

        cout << "Calculated CRC: "
             << hex << calculatedCRC << dec << endl;

        if (receivedCRC == calculatedCRC)
            cout << "Result: No Error Detected" << endl;
        else
            cout << "Result: Error Detected!" << endl;
    }

    closesocket(sock);
    WSACleanup();

    return 0;
}
