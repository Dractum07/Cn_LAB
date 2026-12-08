
#include <iostream>
#include <winsock2.h>
#include <string>
using namespace std;

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in server{}, sender{};
    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(sock, (sockaddr*)&server, sizeof(server));

    int expected = 0;
    int received = 0;

    cout << "ONE BIT ARQ - RECEIVER\n";
    cout << "Waiting for frames...\n";

    while (received < 5) {
        char buffer[1024] = {};
        int senderLen = sizeof(sender);

        int bytes = recvfrom(sock, buffer, sizeof(buffer) - 1, 0,
                             (sockaddr*)&sender, &senderLen);

        if (bytes > 0) {
            buffer[bytes] = '\0';

            string frame(buffer);
            int seq = frame[0] - '0';
            string data = frame.substr(2);

            if (seq == expected) {
                cout << "\nFrame received: " << frame << endl;
                cout << "Data accepted: " << data << endl;

                expected = 1 - expected;
                received++;
            } else {
                cout << "\nDuplicate frame discarded: " << frame << endl;
            }

            string ack = to_string(expected);

            sendto(sock, ack.c_str(), ack.length(), 0,
                   (sockaddr*)&sender, senderLen);

            cout << "ACK sent: " << ack << endl;
        }
    }

    cout << "\nAll frames received successfully!\n";

    closesocket(sock);
    WSACleanup();
    return 0;
}
