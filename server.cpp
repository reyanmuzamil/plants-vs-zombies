#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <chrono>
#include "RoomManager.h"

#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed.\n";
        return 1;
    }

    SOCKET listenSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSock == INVALID_SOCKET) {
        std::cerr << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(8080);

    if (bind(listenSock, reinterpret_cast<sockaddr*>(&serverAddr), sizeof(serverAddr)) == SOCKET_ERROR) {
        std::cerr << "Bind failed.\n";
        closesocket(listenSock);
        WSACleanup();
        return 1;
    }

    listen(listenSock, SOMAXCONN);
    std::cout << "=== PvZ Multiplayer DSA Server running on port 8080 ===\n";

    RoomManager manager;
    SOCKET clientSockets[64];
    int clientCount = 0;

    auto lastTick = std::chrono::steady_clock::now();

    while (true) {
        fd_set readSet;
        FD_ZERO(&readSet);
        FD_SET(listenSock, &readSet);

        for (int i = 0; i < clientCount; i++) {
            FD_SET(clientSockets[i], &readSet);
        }

        timeval tv{};
        tv.tv_sec = 0;
        tv.tv_usec = 50000; // 50ms poll interval

        int activity = select(0, &readSet, nullptr, nullptr, &tv);

        // 1. Accept incoming client connection
        if (activity > 0 && FD_ISSET(listenSock, &readSet)) {
            SOCKET newSock = accept(listenSock, nullptr, nullptr);
            if (newSock != INVALID_SOCKET && clientCount < 64) {
                clientSockets[clientCount++] = newSock;
                std::cout << "[+] Client connected: socket " << newSock << "\n";
            }
        }

        // 2. Read binary packets from connected clients
        for (int i = 0; i < clientCount; i++) {
            SOCKET sock = clientSockets[i];
            if (FD_ISSET(sock, &readSet)) {
                ClientPacket pkt{};
                int bytes = recv(sock, reinterpret_cast<char*>(&pkt), sizeof(ClientPacket), 0);

                if (bytes <= 0) {
                    std::cout << "[-] Client disconnected: socket " << sock << "\n";
                    manager.handleDisconnect(static_cast<int>(sock));
                    closesocket(sock);
                    clientSockets[i] = clientSockets[--clientCount];
                    i--;
                    continue;
                }

                if (bytes == sizeof(ClientPacket)) {
                    if (pkt.type == PKT_CREATE_ROOM) {
                        RoomInfoPacket info = manager.createRoom(static_cast<int>(sock));
                        send(sock, reinterpret_cast<const char*>(&info), sizeof(info), 0);
                        std::cout << "[Room " << info.room_id << "] Created by Plants socket " << sock << "\n";
                    } else if (pkt.type == PKT_JOIN_ROOM) {
                        RoomInfoPacket info = manager.joinRoom(static_cast<int>(sock), pkt.room_id);
                        send(sock, reinterpret_cast<const char*>(&info), sizeof(info), 0);
                        if (info.success) {
                            std::cout << "[Room " << info.room_id << "] Zombies joined on socket " << sock << "\n";
                        }
                    } else {
                        manager.enqueueCommand(static_cast<int>(sock), pkt);
                    }
                }
            }
        }

        // 3. Every 250ms, drain CircularQueues, tick active rooms & broadcast state
        auto now = std::chrono::steady_clock::now();
        auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastTick).count();

        if (elapsedMs >= 250) {
            lastTick = now;
            for (int i = 0; i < manager.activeRoomCount; i++) {
                GameRoom* room = nullptr;
                if (!manager.rooms.search(manager.activeRoomIds[i], room) || !room) continue;

                manager.processRoomCommands(room);

                // Start ticking once both players have joined
                if (room->plant_socket != -1 && room->zombie_socket != -1) {
                    room->engine.tick();
                }

                StateSyncPacket state = manager.buildStatePacket(room);
                if (room->plant_socket != -1) {
                    send(room->plant_socket, reinterpret_cast<const char*>(&state), sizeof(state), 0);
                }
                if (room->zombie_socket != -1) {
                    send(room->zombie_socket, reinterpret_cast<const char*>(&state), sizeof(state), 0);
                }
            }
        }
    }

    closesocket(listenSock);
    WSACleanup();
    return 0;
}