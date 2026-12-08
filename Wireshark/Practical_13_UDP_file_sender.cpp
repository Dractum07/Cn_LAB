#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstring>
#include <cstdint>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

const int PORT = 6000;
const int CHUNK = 1024;
const int HEADER = 5;

SOCKET sock;
sockaddr_in receiver;
uint32_t sequenceNo = 0;
int retransmissions = 0;

bool sendPacket(char type, const char* data, int len) {
    char packet[HEADER + CHUNK];
    uint32_t netSeq = htonl(sequenceNo);

    packet[0] = type;
    memcpy(packet + 1, &netSeq, 4);
    if (len > 0) memcpy(packet + HEADER, data, len);

    for (int attempt = 0; attempt < 10; attempt++) {
        if (attempt > 0) retransmissions++;

        sendto(sock, packet, HEADER + len, 0,
               (sockaddr*)&receiver, sizeof(receiver));

        char ack[HEADER];
        sockaddr_in from{};
        int fromLen = sizeof(from);
        int n = recvfrom(sock, ack, sizeof(ack), 0,
                         (sockaddr*)&from, &fromLen);

        if (n == HEADER && ack[0] == 'A' &&
            memcmp(ack + 1, &netSeq, 4) == 0) {
            sequenceNo++;
            return true;
        }
    }
    return false;
}

bool sendFile(const string& path) {
    ifstream file(path.c_str(), ios::binary | ios::ate);
    if (!file) {
        cout << "File not found: " << path << endl;
        return true;
    }
    uint64_t filesize = (uint64_t)file.tellg();
    file.seekg(0);

    size_t pos = path.find_last_of("/\\");
    string filename = (pos == string::npos) ? path : path.substr(pos + 1);
    string info = filename + " " + to_string(filesize);

    cout << "\nSending " << filename << " (" << filesize << " bytes)" << endl;
    if (!sendPacket('M', info.c_str(), (int)info.size())) return false;

    char buffer[CHUNK];
    int packets = 0;
    while (file) {
        file.read(buffer, CHUNK);
        int count = (int)file.gcount();
        if (count > 0) {
            if (!sendPacket('D', buffer, count)) return false;
            packets++;
        }
    }

    if (!sendPacket('E', NULL, 0)) return false;
    cout << "Sent successfully in " << packets << " data packets" << endl;
    return true;
}

int main(int argc, char* argv[]) {
    string ip = argc > 1 ? argv[1] : "127.0.0.1";

    vector<string> files;
    for (int i = 2; i < argc; i++) files.push_back(argv[i]);
    if (files.empty()) {
        files.push_back("sample_script.py");
        files.push_back("sample_text.txt");
        files.push_back("sample_audio.mp3");
        files.push_back("sample_video.mp4");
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

    memset(&receiver, 0, sizeof(receiver));
    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(PORT);
    receiver.sin_addr.s_addr = inet_addr(ip.c_str());

    if (receiver.sin_addr.s_addr == INADDR_NONE) {
        cout << "Invalid receiver IP address" << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    DWORD timeout = 1000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
               (const char*)&timeout, sizeof(timeout));

    bool ok = true;
    for (size_t i = 0; ok && i < files.size(); i++)
        ok = sendFile(files[i]);

    if (ok) ok = sendPacket('Q', NULL, 0);

    if (ok)
        cout << "\nTransfer finished. Retransmissions: "
             << retransmissions << endl;
    else
        cout << "\nNo acknowledgement. Is the receiver running?" << endl;

    closesocket(sock);
    WSACleanup();
    return ok ? 0 : 1;
}
