#pragma once
#include <cstdint>
#include <cstring>
#include "gamengine.h"
#include "HashTable.h"
#include "CircularQueue.h"
#include "helper.h"

enum PlayerRole : uint8_t {
    ROLE_NONE    = 0,
    ROLE_PLANTS  = 1,
    ROLE_ZOMBIES = 2
};

enum PacketType : uint8_t { 
    PKT_CREATE_ROOM = 1,
    PKT_JOIN_ROOM   = 2,
    PKT_PLACE_PLANT = 3,
    PKT_UNDO_PLANT  = 4,
    PKT_SPAWN_ZOMBIE = 5,
    PKT_STATE_SYNC  = 6,
    PKT_ROOM_INFO   = 7
};

#pragma pack(push, 1) // diasbles compiler padding for the following structs to ensure consistent network packet sizes
struct ClientPacket { // sent whenver player kicks an action
    uint8_t type;       // PacketType
    int32_t room_id;
    uint8_t row;
    uint8_t col;
    uint8_t unit_type;  // PlantType or ZombieType
};

struct RoomInfoPacket { // sent after join or create room while room id and role 
    uint8_t type;       // PKT_ROOM_INFO
    int32_t room_id;
    uint8_t role;       // PlayerRole
    uint8_t success;    // 1 = ok, 0 = fail
};

struct StateSyncPacket {
    uint8_t type;       // PKT_STATE_SYNC
    int32_t room_id;
    uint8_t status;
    int32_t tick_count;
    int32_t sun;
    int32_t brains;
    bool has_lawnmower[GRID_ROWS];
    Tile grid[GRID_ROWS][GRID_COLS];
    uint16_t zombie_count;
    uint16_t pea_count;
    Zombie zombies[64];
    Projectile peas[64];
};
#pragma pack(pop)

struct PlayerCommand {
    int socket_fd;
    ClientPacket pkt;
};

struct PlayerSession {
    int socket_fd;
    int32_t room_id;
    uint8_t role;
};

struct GameRoom {
    int32_t room_id;
    int plant_socket;
    int zombie_socket;
    GameEngine engine;
    CircularQueue<PlayerCommand> cmdQueue;

    GameRoom(int32_t id, int pSock)
        : room_id(id), plant_socket(pSock), zombie_socket(-1),
          engine(id, 250, 250), cmdQueue(64) {}
};

class RoomManager {
public:
    HashTable<GameRoom*> rooms;         // O(1) room_id -> GameRoom*
    HashTable<PlayerSession> sessions;  // O(1) socket_fd -> PlayerSession
    int32_t next_room_id;
    // Keep track of active room IDs for ticking without STL
    int32_t activeRoomIds[64];
    int activeRoomCount;

    RoomManager() : rooms(101), sessions(211), next_room_id(1001), activeRoomCount(0) {}

    ~RoomManager() {
        for (int i = 0; i < activeRoomCount; i++) {
            GameRoom* r = nullptr;
            if (rooms.search(activeRoomIds[i], r) && r) {
                delete r;
            }
        }
    }

    RoomInfoPacket createRoom(int clientSock) {
        if (activeRoomCount >= 64) {
            return { PKT_ROOM_INFO, 0, ROLE_NONE, 0 };
        }

        int32_t id = next_room_id++;
        GameRoom* room = new GameRoom(id, clientSock);
        rooms.insert(id, room);
        activeRoomIds[activeRoomCount++] = id;
        PlayerSession sess{ clientSock, id, ROLE_PLANTS };
        sessions.insert(clientSock, sess);

        return { PKT_ROOM_INFO, id, ROLE_PLANTS, 1 };
    }

    RoomInfoPacket joinRoom(int clientSock, int32_t roomId) {
        GameRoom* room = nullptr;
        if (!rooms.search(roomId, room) || !room) {
            return { PKT_ROOM_INFO, roomId, ROLE_NONE, 0 };
        }
        if (room->zombie_socket != -1) {
            return { PKT_ROOM_INFO, roomId, ROLE_NONE, 0 }; // room full
        }

        room->zombie_socket = clientSock;
        PlayerSession sess{ clientSock, roomId, ROLE_ZOMBIES };
        sessions.insert(clientSock, sess);

        return { PKT_ROOM_INFO, roomId, ROLE_ZOMBIES, 1 };
    }

    void enqueueCommand(int clientSock, const ClientPacket& pkt) { // find sender room and pushes into the room
        PlayerSession sess;
        if (!sessions.search(clientSock, sess)) return;
        GameRoom* room = nullptr;
        if (!rooms.search(sess.room_id, room) || !room) return;
        room->cmdQueue.enqueue({ clientSock, pkt });
    }

    void handleDisconnect(int clientSock) {
        PlayerSession sess;
        if (!sessions.search(clientSock, sess)) return;

        GameRoom* room = nullptr;
        if (rooms.search(sess.room_id, room) && room) {
            if (room->plant_socket == clientSock) room->plant_socket = -1;
            if (room->zombie_socket == clientSock) room->zombie_socket = -1;
        }
        sessions.remove(clientSock);
    }

    void processRoomCommands(GameRoom* room) {
        PlayerCommand cmd;
        while (room->cmdQueue.dequeue(cmd)) {
            PlayerSession sess;
            if (!sessions.search(cmd.socket_fd, sess)) continue;

            if (sess.role == ROLE_PLANTS) {
                if (cmd.pkt.type == PKT_PLACE_PLANT) {
                    room->engine.placeplant(cmd.pkt.row, cmd.pkt.col, static_cast<PlantType>(cmd.pkt.unit_type));
                } else if (cmd.pkt.type == PKT_UNDO_PLANT) {
                    room->engine.undoLastMove();
                }
            } else if (sess.role == ROLE_ZOMBIES) {
                if (cmd.pkt.type == PKT_SPAWN_ZOMBIE) {
                    room->engine.spawnZombie(cmd.pkt.row, static_cast<ZombieType>(cmd.pkt.unit_type));
                }
            }
        }
    }

    StateSyncPacket buildStatePacket(GameRoom* room) {
        StateSyncPacket out{};
        out.type = PKT_STATE_SYNC;
        out.room_id = room->room_id;
        out.status = room->engine.status;
        out.tick_count = room->engine.tick_count;
        out.sun = room->engine.sun;
        out.brains = room->engine.brains;

        std::memcpy(out.has_lawnmower, room->engine.has_lawnmower, sizeof(out.has_lawnmower));
        std::memcpy(out.grid, room->engine.grid, sizeof(out.grid));

        uint16_t zCount = 0;
        uint16_t pCount = 0;

        for (int r = 0; r < GRID_ROWS; r++) {
            for (auto* z = room->engine.zombieLanes[r].getHead(); z && zCount < 64; z = z->next) {
                out.zombies[zCount++] = z->data;
            }
            for (auto* p = room->engine.peaLanes[r].getHead(); p && pCount < 64; p = p->next) {
                out.peas[pCount++] = p->data;
            }
        }

        out.zombie_count = zCount;
        out.pea_count = pCount;
        return out;
    }
};