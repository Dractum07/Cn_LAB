
#include <iostream>
#include <winsock2.h>
#include <string>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket, clientSocket;
    sockaddr_in server, client;
    int clientSize = sizeof(client);

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&server, sizeof(server));
    listen(serverSocket, 1);

    cout << "Waiting for sender..." << endl;

    clientSocket = accept(serverSocket, (sockaddr*)&client, &clientSize);

    char buffer[100];
    int bytes = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);

    if (bytes > 0) {
        buffer[bytes] = '\0';
        string received = buffer;

        cout << "Received Hamming Code: " << received << endl;

        if (received.length() != 7 || received.find_first_not_of("01") != string::npos) {
            cout << "Invalid Hamming Code" << endl;
        } else {
            int h[8] = {0};

            for (int i = 1; i <= 7; i++)
                h[i] = received[i - 1] - '0';

            int s1 = h[1] ^ h[3] ^ h[5] ^ h[7];
            int s2 = h[2] ^ h[3] ^ h[6] ^ h[7];
            int s4 = h[4] ^ h[5] ^ h[6] ^ h[7];

            int errorPosition = s1 + (s2 * 2) + (s4 * 4);

            if (errorPosition == 0) {
                cout << "No Error Detected" << endl;
            } else {
                cout << "Error Detected at Position: " << errorPosition << endl;
                h[errorPosition] ^= 1;
                cout << "Error Corrected" << endl;
            }

            cout << "Corrected Hamming Code: ";
            for (int i = 1; i <= 7; i++)
                cout << h[i];

            cout << "\nOriginal Data: ";
            cout << h[3] << h[5] << h[6] << h[7] << endl;
        }
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
