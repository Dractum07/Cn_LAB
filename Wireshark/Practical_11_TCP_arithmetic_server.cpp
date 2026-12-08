
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
#include <sstream>
#include <cmath>
#include <iomanip>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

const double PI = 3.14159265358979323846;

bool receiveLine(SOCKET s, string& data) {
    data.clear();
    char ch;

    while (true) {
        int n = recv(s, &ch, 1, 0);

        if (n <= 0)
            return false;

        if (ch == '\n')
            return true;

        if (ch != '\r')
            data += ch;

        if (data.size() > 1000)
            return false;
    }
}

bool sendLine(SOCKET s, const string& data) {
    string msg = data + "\n";
    int total = 0;

    while (total < (int)msg.size()) {
        int n = send(s, msg.c_str() + total,
                     (int)msg.size() - total, 0);

        if (n <= 0)
            return false;

        total += n;
    }

    return true;
}

int main() {
    WSADATA wsa;
    SOCKET serverSocket, clientSocket;
    sockaddr_in serverAddr, clientAddr;
    int clientSize = sizeof(clientAddr);

    WSAStartup(MAKEWORD(2, 2), &wsa);

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Bind failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    listen(serverSocket, 1);

    cout << "TCP Calculator Server Waiting...\n";

    clientSocket = accept(serverSocket, (sockaddr*)&clientAddr, &clientSize);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Accept failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client Connected Successfully\n";

    string request;

    while (receiveLine(clientSocket, request)) {
        if (request == "exit")
            break;

        stringstream ss(request);
        int category, operation;
        double a, b, angle, result = 0;
        string response;
        bool valid = true;

        if (!(ss >> category >> operation)) {
            response = "Invalid request";
        }
        else if (category == 1) {
            if (!(ss >> a >> b)) {
                response = "Invalid arithmetic input";
            }
            else {
                switch (operation) {
                    case 1: result = a + b; break;
                    case 2: result = a - b; break;
                    case 3: result = a * b; break;
                    case 4:
                        if (b == 0) valid = false;
                        else result = a / b;
                        break;
                    case 5:
                        if (b == 0) valid = false;
                        else result = fmod(a, b);
                        break;
                    default: response = "Invalid operation";
                }

                if (response.empty()) {
                    if (!valid)
                        response = "Error: Division or modulus by zero";
                    else {
                        stringstream out;
                        out << fixed << setprecision(6) << result;
                        response = "Result: " + out.str();
                    }
                }
            }
        }
        else if (category == 2) {
            if (!(ss >> angle)) {
                response = "Invalid angle";
            }
            else {
                double rad = angle * PI / 180.0;

                switch (operation) {
                    case 1: result = sin(rad); break;
                    case 2: result = cos(rad); break;

                    case 3:
                        if (fabs(cos(rad)) < 1e-12) valid = false;
                        else result = tan(rad);
                        break;

                    case 4:
                        if (fabs(sin(rad)) < 1e-12) valid = false;
                        else result = 1.0 / sin(rad);
                        break;

                    case 5:
                        if (fabs(cos(rad)) < 1e-12) valid = false;
                        else result = 1.0 / cos(rad);
                        break;

                    case 6:
                        if (fabs(sin(rad)) < 1e-12) valid = false;
                        else result = cos(rad) / sin(rad);
                        break;

                    default: response = "Invalid operation";
                }

                if (response.empty()) {
                    if (!valid)
                        response = "Undefined for this angle";
                    else {
                        stringstream out;
                        out << fixed << setprecision(6) << result;
                        response = "Result: " + out.str();
                    }
                }
            }
        }
        else {
            response = "Invalid category";
        }

        cout << "Client Request: " << request << endl;
        cout << "Server Response: " << response << endl;

        if (!sendLine(clientSocket, response))
            break;
    }

    cout << "Client Disconnected\n";

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
