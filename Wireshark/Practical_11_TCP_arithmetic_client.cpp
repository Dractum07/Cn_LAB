
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
#include <limits>
using namespace std;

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
    SOCKET clientSocket;
    sockaddr_in serverAddr;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed\n";
        return 1;
    }

    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);

    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Connection failed. Start the server first.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to TCP Calculator Server\n";

    int category, operation;
    double a, b, angle;
    string request, response;

    while (true) {
        cout << "\n===== TCP CALCULATOR =====\n";
        cout << "1. Arithmetic Calculator\n";
        cout << "2. Trigonometry Calculator\n";
        cout << "3. Exit\n";
        cout << "Enter your choice: ";

        if (!(cin >> category)) {
            cin.clear();
            cin.ignore((numeric_limits<streamsize>::max)(), '\n');
            cout << "Invalid input\n";
            continue;
        }

        if (category == 3) {
            sendLine(clientSocket, "exit");
            break;
        }

        if (category == 1) {
            cout << "\n--- Arithmetic Calculator ---\n";
            cout << "1. Addition\n";
            cout << "2. Subtraction\n";
            cout << "3. Multiplication\n";
            cout << "4. Division\n";
            cout << "5. Modulus\n";
            cout << "Enter operation: ";

            if (!(cin >> operation) || operation < 1 || operation > 5) {
                cin.clear();
                cin.ignore((numeric_limits<streamsize>::max)(), '\n');
                cout << "Invalid operation\n";
                continue;
            }

            cout << "Enter first number: ";
            if (!(cin >> a)) {
                cin.clear();
                cin.ignore((numeric_limits<streamsize>::max)(), '\n');
                cout << "Invalid number\n";
                continue;
            }

            cout << "Enter second number: ";
            if (!(cin >> b)) {
                cin.clear();
                cin.ignore((numeric_limits<streamsize>::max)(), '\n');
                cout << "Invalid number\n";
                continue;
            }

            request = "1 " + to_string(operation) + " "
                    + to_string(a) + " " + to_string(b);
        }
        else if (category == 2) {
            cout << "\n--- Trigonometry Calculator ---\n";
            cout << "1. Sin\n";
            cout << "2. Cos\n";
            cout << "3. Tan\n";
            cout << "4. Cosec\n";
            cout << "5. Sec\n";
            cout << "6. Cot\n";
            cout << "Enter operation: ";

            if (!(cin >> operation) || operation < 1 || operation > 6) {
                cin.clear();
                cin.ignore((numeric_limits<streamsize>::max)(), '\n');
                cout << "Invalid operation\n";
                continue;
            }

            cout << "Enter angle in degrees: ";

            if (!(cin >> angle)) {
                cin.clear();
                cin.ignore((numeric_limits<streamsize>::max)(), '\n');
                cout << "Invalid angle\n";
                continue;
            }

            request = "2 " + to_string(operation) + " "
                    + to_string(angle);
        }
        else {
            cout << "Invalid choice\n";
            continue;
        }

        cin.ignore((numeric_limits<streamsize>::max)(), '\n');

        if (!sendLine(clientSocket, request)) {
            cout << "Sending data failed\n";
            break;
        }

        if (!receiveLine(clientSocket, response)) {
            cout << "Server disconnected\n";
            break;
        }

        cout << "\nServer Response: " << response << endl;
    }

    closesocket(clientSocket);
    WSACleanup();

    cout << "Client Disconnected\n";

    return 0;
}
