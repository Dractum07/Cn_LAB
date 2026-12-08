
#include <iostream>
#include <winsock2.h>
#include <string>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET clientSocket;
    sockaddr_in server;

    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);

    string ip;
    cout << "Enter Receiver IP Address: ";
    cin >> ip;

    server.sin_addr.s_addr = inet_addr(ip.c_str());

    if (connect(clientSocket, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Connection Failed" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    string data;
    cout << "Enter 4-bit data: ";
    cin >> data;

    if (data.length() != 4 || data.find_first_not_of("01") != string::npos) {
        cout << "Invalid Input" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 0;
    }

    int h[8] = {0};

    h[3] = data[0] - '0';
    h[5] = data[1] - '0';
    h[6] = data[2] - '0';
    h[7] = data[3] - '0';

    h[1] = h[3] ^ h[5] ^ h[7];
    h[2] = h[3] ^ h[6] ^ h[7];
    h[4] = h[5] ^ h[6] ^ h[7];

    string code = "";

    for (int i = 1; i <= 7; i++)
        code += char(h[i] + '0');

    cout << "Generated Hamming Code: " << code << endl;

    int choice;
    cout << "Enter 1 to send correct code or 2 to introduce an error: ";
    cin >> choice;

    if (choice == 2) {
        int position;
        cout << "Enter error position (1-7): ";
        cin >> position;

        if (position < 1 || position > 7) {
            cout << "Invalid position" << endl;
            closesocket(clientSocket);
            WSACleanup();
            return 0;
        }

        code[position - 1] = code[position - 1] == '0' ? '1' : '0';
    }

    cout << "Transmitted Code: " << code << endl;

    send(clientSocket, code.c_str(), code.length(), 0);

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
