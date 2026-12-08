#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstring>
#include <cstdint>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

const int PORT = 6000;
const int CHUNK = 1024;
const int HEADER = 5;

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed" << endl;
        return 1;
    }

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET) {
        cout << "Socket creation failed" << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in receiver{};
    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(PORT);
    receiver.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (sockaddr*)&receiver, sizeof(receiver)) == SOCKET_ERROR) {
        cout << "Bind failed" << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    cout << "UDP file receiver waiting on port " << PORT << "..." << endl;

    uint32_t expected = 0;
    ofstream file;
    string filename;
    uint64_t filesize = 0, written = 0;

    while (true) {
        char packet[HEADER + CHUNK];
        sockaddr_in sender{};
        int senderLen = sizeof(sender);

        int n = recvfrom(sock, packet, sizeof(packet), 0,
                         (sockaddr*)&sender, &senderLen);
        if (n < HEADER) continue;

        char type = packet[0];
        uint32_t netSeq;
        memcpy(&netSeq, packet + 1, 4);
        uint32_t seq = ntohl(netSeq);

        if (seq > expected) continue;

        char ack[HEADER];
        ack[0] = 'A';
        memcpy(ack + 1, &netSeq, 4);
        sendto(sock, ack, HEADER, 0, (sockaddr*)&sender, senderLen);

        if (seq < expected) continue;
        expected++;

        int len = n - HEADER;

        if (type == 'M') {
            istringstream iss(string(packet + HEADER, len));
            if (!(iss >> filename >> filesize) ||
                filename == "." || filename == ".." ||
                filename.find_first_of("/\\:") != string::npos) {
                cout << "Invalid file information" << endl;
                break;
            }
            file.open(("received_" + filename).c_str(), ios::binary);
            if (!file) {
                cout << "Cannot create output file" << endl;
                break;
            }
            written = 0;
            cout << "\nReceiving " << filename << " from "
                 << inet_ntoa(sender.sin_addr) << " (" << filesize
                 << " bytes)" << endl;
        } else if (type == 'D') {
            file.write(packet + HEADER, len);
            written += len;
        } else if (type == 'E') {
            file.close();
            cout << (written == filesize ? "Saved received_"
                                         : "INCOMPLETE received_")
                 << filename << " (" << written << " bytes)" << endl;
        } else if (type == 'Q') {
            cout << "\nAll files received." << endl;
            break;
        }
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
