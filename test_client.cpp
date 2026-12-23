#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include "RoomManager.h"

#pragma comment(lib, "ws2_32.lib")

// Helper to make sure we read the full packed struct even if TCP splits it
bool recvAll(SOCKET sock, char* buffer, int totalBytes) {
    int received = 0;
    while (received < totalBytes) {
        int n = recv(sock, buffer + received, totalBytes - received, 0);
        if (n <= 0) return false;
        received += n;
    }
    return true;
}

int main() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed.\n";
        return 1;
    }

    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) {
        std::cerr << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    if (connect(sock, reinterpret_cast<sockaddr*>(&serverAddr), sizeof(serverAddr)) == SOCKET_ERROR) {
        std::cerr << "Failed to connect to 127.0.0.1:8080. Is server.exe running?\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    std::cout << "Connected to PvZ server!\n";
    std::cout << "1. Create Room (Plants)\n";
    std::cout << "2. Join Room (Zombies)\n";
    std::cout << "Choice: ";

    int choice = 0;
    std::cin >> choice;

    ClientPacket req{};
    if (choice == 1) {
        req.type = PKT_CREATE_ROOM;
    } else if (choice == 2) {
        req.type = PKT_JOIN_ROOM;
        std::cout << "Enter Room ID: ";
        std::cin >> req.room_id;
    } else {
        std::cerr << "Invalid choice.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    if (send(sock, reinterpret_cast<const char*>(&req), sizeof(req), 0) == SOCKET_ERROR) {
        std::cerr << "Failed to send room request.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    RoomInfoPacket info{};
    if (!recvAll(sock, reinterpret_cast<char*>(&info), sizeof(info)) || info.success == 0) {
        std::cerr << "Room request failed (room not found or full).\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    std::cout << "Joined Room " << info.room_id
              << " as " << (info.role == ROLE_PLANTS ? "PLANTS" : "ZOMBIES") << "\n";

    // Send one test move right away
    ClientPacket move{};
    move.room_id = info.room_id;
    move.row = 2;

    if (info.role == ROLE_PLANTS) {
        move.type = PKT_PLACE_PLANT;
        move.col = 1;
        move.unit_type = PLANT_PEASHOOTER;
        std::cout << "[Sent] Place Peashooter at (2, 1)\n";
    } else {
        move.type = PKT_SPAWN_ZOMBIE;
        move.col = 8;
        move.unit_type = ZOMBIE_REGULAR;
        std::cout << "[Sent] Spawn Normal Zombie in row 2\n";
    }

    send(sock, reinterpret_cast<const char*>(&move), sizeof(move), 0);

    // Listen for live 250ms StateSyncPacket broadcasts
    StateSyncPacket state{};
    while (recvAll(sock, reinterpret_cast<char*>(&state), sizeof(state))) {
        std::cout << "[Room " << state.room_id << "] "
                  << "Tick: " << state.tick_count
                  << " | Sun: " << state.sun
                  << " | Brains: " << state.brains
                  << " | Zombies: " << state.zombie_count
                  << " | Peas: " << state.pea_count
                  << " | Status: " << static_cast<int>(state.status)
                  << "\n";
    }

    std::cout << "Disconnected from server.\n";
    closesocket(sock);
    WSACleanup();
    return 0;
}