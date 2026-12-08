
#include <iostream>
#include <string>
#include <cstring>
#include <winsock2.h>
#include <ws2tcpip.h>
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

    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(5000);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    string message;

    while (true) {
        cout << "\nEnter message (exit to stop): ";
        getline(cin, message);

        if (message == "exit")
            break;

        int crc = calculateCRC(message);

        string packet = message;
        packet.push_back((char)crc);

        cout << "Generated CRC: " << hex << crc << dec << endl;

        char choice;
        cout << "Introduce error? (y/n): ";
        cin >> choice;
        cin.ignore();

        if ((choice == 'y' || choice == 'Y') && !packet.empty()) {
            packet[0] ^= 1;
            cout << "One bit intentionally changed!" << endl;
        }

        sendto(sock, packet.data(), (int)packet.size(), 0,
               (sockaddr*)&server, sizeof(server));

        cout << "Packet sent successfully!" << endl;
    }

    closesocket(sock);
    WSACleanup();

    return 0;
}
