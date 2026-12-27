#pragma once
#include "stack.h"
#include "doubly_linkedlist.h"
#include <iostream>
#include <iomanip>
#include "CircularQueue.h"
#include <cmath>
#include "helper.h"

class GameEngine {
public:
    int32_t room_id;
    uint8_t status;
    int32_t tick_count;
    int32_t sun; // currency for plants
    int32_t brains; // currency for zombies
    int32_t next_entity_id;

    // 5x9 2D Array
    Tile grid[GRID_ROWS][GRID_COLS];
    bool has_lawnmower[GRID_ROWS];

    // Doubly Linked Lists per lane
    DoublyLinkedList<Zombie> zombieLanes[GRID_ROWS];
    DoublyLinkedList<Projectile> peaLanes[GRID_ROWS];

    // Undo Stack
    Stack<PlantMove> moveStack;

    GameEngine(int32_t id = 1, int32_t startSun = 250, int32_t startBrains = 250)
        : room_id(id), status(STATUS_ACTIVE), tick_count(0),
          sun(startSun), brains(startBrains), next_entity_id(1) {
        for (int r = 0; r < GRID_ROWS; r++) {
            has_lawnmower[r] = true;
            for (int c = 0; c < GRID_COLS; c++) {
                grid[r][c] = { PLANT_NONE, 0, 0 };
            }
        }
    }

    void placeplant(int r, int c, PlantType plant_type) {
        if (status != STATUS_ACTIVE) return;
        if (r >= GRID_ROWS || c >= GRID_COLS || r < 0 || c < 0) return;
        if (grid[r][c].plant_type != PLANT_NONE) return;

        int cost = getPlantCost(plant_type);
        if (sun >= cost) {
            sun -= cost;
            grid[r][c].plant_type = plant_type;
            switch (plant_type) {
                case PLANT_SUNFLOWER:
                    grid[r][c].hp = 100;
                    grid[r][c].cooldown = 10;
                    break;
                case PLANT_PEASHOOTER:
                    grid[r][c].hp = 100;
                    grid[r][c].cooldown = 4;
                    break;
                case PLANT_WALLNUT:
                    grid[r][c].hp = 1000;
                    grid[r][c].cooldown = 0;
                    break;
                case PLANT_SNOW_PEA:
                    grid[r][c].hp = 100;
                    grid[r][c].cooldown = 4;
                    break;
                case PLANT_REPEATER:
                    grid[r][c].hp = 100;
                    grid[r][c].cooldown = 4;
                    break;
                case PLANT_POTATO_MINE:
                    grid[r][c].hp = 100;
                    grid[r][c].cooldown = 15; // ticks for arming
                    break;
                case PLANT_CHERRY_BOMB:
                    grid[r][c].hp = 100;
                    grid[r][c].cooldown = 2;
                    break;
                default:
                    break;
            }
            moveStack.push({ (uint8_t)r, (uint8_t)c, (uint8_t)plant_type, cost });
        }
    }

    void undoLastMove() {
        if (status != STATUS_ACTIVE) return;
        PlantMove lastMove;
        if (moveStack.pop(lastMove)) {
            int r = lastMove.row;
            int c = lastMove.col;
            PlantType plant_type = (PlantType)lastMove.plant_type;
            if (r < GRID_ROWS && c < GRID_COLS && r >= 0 && c >= 0) {
                if (grid[r][c].plant_type == plant_type) {
                    sun += lastMove.sun_refund;
                    grid[r][c].plant_type = PLANT_NONE;
                    grid[r][c].hp = 0;
                    grid[r][c].cooldown = 0;
                }
            }
        }
    }

    void spawnZombie(int r, ZombieType zombie) {
        if (status != STATUS_ACTIVE) return;
        if (r >= GRID_ROWS || r < 0) return;

        int cost = getZombieCost(zombie);
        if (brains >= cost) {
            brains -= cost;
            Zombie z{};
            z.id = next_entity_id++;
            z.type = zombie;
            z.row = static_cast<uint8_t>(r);
            z.x = 8.8f;
            z.used_bfs = false;
            z.has_vaulted = false;
            z.slow_ticks = 0;

            switch (zombie) {
                case ZOMBIE_REGULAR:
                    z.hp = 100;
                    z.speed = 0.25f;
                    z.damage = 20;
                    break;
                case ZOMBIE_CONEHEAD:
                    z.hp = 200;
                    z.speed = 0.25f;
                    z.damage = 20;
                    break;
                case ZOMBIE_BUCKETHEAD:
                    z.hp = 350;
                    z.speed = 0.20f;
                    z.damage = 25;
                    break;
                case ZOMBIE_NEWSPAPER:
                    z.hp = 160;
                    z.speed = 0.22f;
                    z.damage = 20;
                    break;
                case ZOMBIE_POLE_VAULTER:
                    z.hp = 150;
                    z.speed = 0.35f;
                    z.damage = 20;
                    break;
                case ZOMBIE_SMART_SWITCHER:
                    z.hp = 140;
                    z.speed = 0.30f;
                    z.damage = 20;
                    break;
                case ZOMBIE_GARGANTUAR:
                    z.hp = 600;
                    z.speed = 0.15f;
                    z.damage = 100;
                    break;
                default:
                    return;
            }
            zombieLanes[r].pushBack(z);
        }
    }

    // explodes the 3x3 area around the cherry bomb, removing zombies in that area
    void triggerCherryBombDFS(int startRow, int startCol, int r, int c, bool visited[GRID_ROWS][GRID_COLS]) {
        if (r < 0 || r >= GRID_ROWS || c < 0 || c >= GRID_COLS) return;
        if (std::abs(r - startRow) > 1 || std::abs(c - startCol) > 1) return;
        if (visited[r][c]) return;

        visited[r][c] = true;

        DLLNode<Zombie>* node = zombieLanes[r].getHead();
        while (node) {
            Zombie& z = node->data;
            if (static_cast<int>(std::floor(z.x)) == c) {
                node = zombieLanes[r].removeNode(node);
            } else {
                node = node->next;
            }
        }

        triggerCherryBombDFS(startRow, startCol, r - 1, c, visited);
        triggerCherryBombDFS(startRow, startCol, r + 1, c, visited);
        triggerCherryBombDFS(startRow, startCol, r, c - 1, visited);
        triggerCherryBombDFS(startRow, startCol, r, c + 1, visited);
    }

    struct GridCell {
        int row;
        int col;
    };

    int findopenlanebfs(int startrow, int c) {
        bool visited[GRID_ROWS][GRID_COLS] = { false };
        CircularQueue<GridCell> q(GRID_ROWS * GRID_COLS);
        q.enqueue({ startrow, c });
        visited[startrow][c] = true;

        int dr[4] = { -1, 1, 0, 0 };
        int dc[4] = { 0, 0, -1, 1 };

        GridCell curr;
        while (!q.isEmpty()) {
            q.dequeue(curr);
            int r = curr.row;
            int col = curr.col;

            if (r != startrow && grid[r][col].plant_type != PLANT_WALLNUT) {
                return r;
            }

            for (int i = 0; i < 4; i++) {
                int newr = r + dr[i];
                int newc = col + dc[i];
                if (newr >= 0 && newr < GRID_ROWS && newc >= 0 && newc < GRID_COLS && !visited[newr][newc]) {
                    if (grid[newr][newc].plant_type != PLANT_WALLNUT) {
                        visited[newr][newc] = true;
                        q.enqueue({ newr, newc });
                    }
                }
            }
        }
        return -1;
    }
    // 1 frame simulation of the game state
    void tick() {
        if (status != STATUS_ACTIVE) return;
        tick_count++;

        // every 5 ticks give 25 sun and 25 brains
        if (tick_count % 5 == 0) {
            sun += 25;
            brains += 25;
        }

        // 1. Update plants on the 5x9 grid
        for (int r = 0; r < GRID_ROWS; r++) {
            for (int c = 0; c < GRID_COLS; c++) {
                Tile& t = grid[r][c];
                if (t.plant_type == PLANT_NONE) continue;

                if (t.cooldown > 0) t.cooldown--;

                if (t.plant_type == PLANT_SUNFLOWER && t.cooldown == 0) {
                    sun += 25;
                    t.cooldown = 10;
                } else if (t.plant_type == PLANT_PEASHOOTER && t.cooldown == 0) {
                    if (!zombieLanes[r].isEmpty()) {
                        Projectile p{ next_entity_id++, PROJ_PEA, static_cast<uint8_t>(r), static_cast<float>(c) + 0.5f, 0.8f, 25 };
                        peaLanes[r].pushBack(p);
                        t.cooldown = 4;
                    }
                } else if (t.plant_type == PLANT_SNOW_PEA && t.cooldown == 0) {
                    if (!zombieLanes[r].isEmpty()) {
                        Projectile p{ next_entity_id++, PROJ_FROZEN_PEA, static_cast<uint8_t>(r), static_cast<float>(c) + 0.5f, 0.8f, 20 };
                        peaLanes[r].pushBack(p);
                        t.cooldown = 4;
                    }
                } else if (t.plant_type == PLANT_REPEATER && t.cooldown == 0) {
                    if (!zombieLanes[r].isEmpty()) {
                        Projectile p1{ next_entity_id++, PROJ_PEA, static_cast<uint8_t>(r), static_cast<float>(c) + 0.4f, 0.8f, 25 };
                        Projectile p2{ next_entity_id++, PROJ_PEA, static_cast<uint8_t>(r), static_cast<float>(c) + 0.7f, 0.8f, 25 };
                        peaLanes[r].pushBack(p1);
                        peaLanes[r].pushBack(p2);
                        t.cooldown = 4;
                    }
                } else if (t.plant_type == PLANT_CHERRY_BOMB && t.cooldown == 0) {
                    bool visited[GRID_ROWS][GRID_COLS] = { false };
                    triggerCherryBombDFS(r, c, r, c, visited);
                    t = { PLANT_NONE, 0, 0 };
                }
            }
        }

        // 2. Move peas and check hits
        for (int r = 0; r < GRID_ROWS; r++) {
            DLLNode<Projectile>* pNode = peaLanes[r].getHead();
            while (pNode) {
                pNode->data.x += pNode->data.speed;

                if (pNode->data.x >= GRID_COLS) {
                    pNode = peaLanes[r].removeNode(pNode);
                    continue;
                }

                DLLNode<Zombie>* zNode = zombieLanes[r].getHead();
                bool hit = false;
                while (zNode) {
                    if (std::abs(pNode->data.x - zNode->data.x) <= 0.45f) {
                        zNode->data.hp -= pNode->data.damage;

                        if (pNode->data.type == PROJ_FROZEN_PEA) {
                            zNode->data.slow_ticks = 6;
                        }

                        if (zNode->data.type == ZOMBIE_NEWSPAPER && zNode->data.hp > 0 && zNode->data.hp < 80) {
                            zNode->data.speed = 0.45f;
                            zNode->data.damage = 35;
                        }

                        if (zNode->data.hp <= 0) {
                            zombieLanes[r].removeNode(zNode);
                        }
                        hit = true;
                        break;
                    }
                    zNode = zNode->next;
                }

                if (hit) {
                    pNode = peaLanes[r].removeNode(pNode);
                } else {
                    pNode = pNode->next;
                }
            }
        }

        // 3. Move zombies, eat plants, trigger abilities & lawnmowers
        for (int r = 0; r < GRID_ROWS; r++) {
            DLLNode<Zombie>* zNode = zombieLanes[r].getHead();
            while (zNode) {
                Zombie& z = zNode->data;
                int col = static_cast<int>(std::floor(z.x));

                if (col >= 0 && col < GRID_COLS && grid[r][col].plant_type != PLANT_NONE) {
                    // Armed potato mine blows up on contact
                    if (grid[r][col].plant_type == PLANT_POTATO_MINE && grid[r][col].cooldown == 0) {
                        z.hp -= 300;
                        grid[r][col] = { PLANT_NONE, 0, 0 };
                        if (z.hp <= 0) {
                            zNode = zombieLanes[r].removeNode(zNode);
                            continue;
                        }
                    }

                    // Pole vaulter jumps over the first plant
                    if (z.type == ZOMBIE_POLE_VAULTER && !z.has_vaulted) {
                        z.has_vaulted = true;
                        z.speed = 0.22f;
                        z.x = static_cast<float>(col) - 0.3f;
                        zNode = zNode->next;
                        continue;
                    }

                    // Smart switcher uses BFS when blocked by a wallnut
                    if (z.type == ZOMBIE_SMART_SWITCHER && grid[r][col].plant_type == PLANT_WALLNUT && !z.used_bfs) {
                        int newRow = findopenlanebfs(r, col);
                        if (newRow != -1) {
                            z.used_bfs = true;
                            z.row = static_cast<uint8_t>(newRow);
                            DLLNode<Zombie>* movingNode = zNode;
                            zNode = zNode->next;
                            zombieLanes[r].detachNode(movingNode);
                            zombieLanes[newRow].attachBack(movingNode);
                            continue;
                        }
                    }

                    // Bite the plant
                    grid[r][col].hp -= z.damage;
                    if (grid[r][col].hp <= 0) {
                        grid[r][col] = { PLANT_NONE, 0, 0 };
                        brains += 15;
                    }
                    zNode = zNode->next;
                } else {
                    float moveSpeed = (z.slow_ticks > 0) ? (z.speed * 0.5f) : z.speed;
                    if (z.slow_ticks > 0) z.slow_ticks--;

                    z.x -= moveSpeed;

                    if (z.x <= 0.0f) {
                        if (has_lawnmower[r]) {
                            has_lawnmower[r] = false;
                            zombieLanes[r].clear();
                            break;
                        } else {
                            status = STATUS_ZOMBIES_WIN;
                            return;
                        }
                    }
                    zNode = zNode->next;
                }
            }
        }
    }

    void printGrid() const {
        std::cout << "\n=== ROOM #" << room_id << " | TICK " << tick_count
                  << " | SUN: " << sun << " | BRAINS: " << brains << " ===\n";
        for (int r = 0; r < GRID_ROWS; r++) {
            std::cout << (has_lawnmower[r] ? "[M] " : "[ ] ");
            for (int c = 0; c < GRID_COLS; c++) {
                char cell[6] = "  .  ";
                switch (grid[r][c].plant_type) {
                    case PLANT_SUNFLOWER:   cell[1] = 'S'; break;
                    case PLANT_PEASHOOTER:  cell[1] = 'P'; break;
                    case PLANT_WALLNUT:     cell[1] = 'W'; break;
                    case PLANT_SNOW_PEA:    cell[1] = 'I'; break;
                    case PLANT_REPEATER:    cell[1] = 'R'; break;
                    case PLANT_POTATO_MINE: cell[1] = 'M'; break;
                    case PLANT_CHERRY_BOMB: cell[1] = 'C'; break;
                }

                for (auto* p = peaLanes[r].getHead(); p; p = p->next) {
                    if (static_cast<int>(std::floor(p->data.x)) == c) {
                        cell[2] = (p->data.type == PROJ_FROZEN_PEA) ? '~' : '*';
                        break;
                    }
                }

                for (auto* z = zombieLanes[r].getHead(); z; z = z->next) {
                    if (static_cast<int>(std::floor(z->data.x)) == c) {
                        cell[3] = (z->data.type == ZOMBIE_SMART_SWITCHER) ? 'B' : 'Z';
                        break;
                    }
                }
                std::cout << "[" << cell << "]";
            }
            std::cout << "\n";
        }
    }
};