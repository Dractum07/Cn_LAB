
#include <iostream>
#include <winsock2.h>
#include <string>
#include <cstdlib>
using namespace std;

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in receiver{};
    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(8080);
    receiver.sin_addr.s_addr = inet_addr("127.0.0.1");

    DWORD timeout = 2000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
               (const char*)&timeout, sizeof(timeout));

    int sequence = 0;

    cout << "ONE BIT ARQ - SENDER\n";

    for (int i = 0; i < 5; i++) {
        string message;
        cout << "\nEnter message for frame " << i + 1 << ": ";
        cin >> message;

        string frame = to_string(sequence) + ":" + message;
        bool acknowledged = false;

        while (!acknowledged) {
            sendto(sock, frame.c_str(), frame.length(), 0,
                   (sockaddr*)&receiver, sizeof(receiver));

            cout << "Sending Frame: " << frame << endl;

            char ack[100] = {};
            sockaddr_in from{};
            int fromLen = sizeof(from);

            int bytes = recvfrom(sock, ack, sizeof(ack) - 1, 0,
                                 (sockaddr*)&from, &fromLen);

            if (bytes > 0) {
                ack[bytes] = '\0';
                int ackNo = atoi(ack);

                if (ackNo == 1 - sequence) {
                    cout << "ACK " << ackNo << " received\n";
                    acknowledged = true;
                } else {
                    cout << "Wrong ACK. Retransmitting...\n";
                }
            } else {
                cout << "Timeout! Retransmitting frame...\n";
            }
        }

        sequence = 1 - sequence;
    }

    cout << "\nAll frames sent successfully!\n";

    closesocket(sock);
    WSACleanup();
    return 0;
}
