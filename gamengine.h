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
    //5x9 2D Array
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
    void placeplant(int r, int c, PlantType plant_type){
        if(status != STATUS_ACTIVE) return;
        if(r >= GRID_ROWS || c >= GRID_COLS || r < 0 || c < 0) return;
        if(grid[r][c].plant_type != PLANT_NONE) return;
        if(sun>=getPlantCost(plant_type)){
            sun -= getPlantCost(plant_type);
            grid[r][c].plant_type = plant_type;
            switch (plant_type)
            {
            case PLANT_SUNFLOWER:
                grid[r][c].hp = 100;
                grid[r][c].cooldown = 0;
                break;
            case PLANT_PEASHOOTER:
                grid[r][c].hp = 100;
                grid[r][c].cooldown = 0;
                break;
            case PLANT_WALLNUT:
                grid[r][c].hp = 1000;
                grid[r][c].cooldown = 0;
                break;
            case PLANT_SNOW_PEA:
                grid[r][c].hp = 100;
                grid[r][c].cooldown = 0;
                break;
            case PLANT_REPEATER:
                grid[r][c].hp = 100;
                grid[r][c].cooldown = 0;
                break;
            case PLANT_POTATO_MINE:
                grid[r][c].hp = 100;
                grid[r][c].cooldown = 15; // Assuming 15 ticks for arming
                break;
            case PLANT_CHERRY_BOMB:
                grid[r][c].hp = 100;
                grid[r][c].cooldown = 0;
                break;
            default:
                break;
           } 
            moveStack.push({(uint8_t)r, (uint8_t)c, (uint8_t)plant_type, 0}); // for undo functionality, sun_refund is set to 0 for now
        }
    }
    void undoLastMove(){
        if(status != STATUS_ACTIVE) return;
        PlantMove lastMove;
        if(moveStack.pop(lastMove)){
            int r = lastMove.row;
            int c = lastMove.col;
            PlantType plant_type = (PlantType)lastMove.plant_type;
            if(r < GRID_ROWS && c < GRID_COLS && r >= 0 && c >= 0){
                sun += getPlantCost(plant_type);
                grid[r][c].plant_type = PLANT_NONE;
                grid[r][c].hp = 0;
                grid[r][c].cooldown = 0;
            }
        }
    }
    void spawnZombie(int r, ZombieType zombie){
        if(status != STATUS_ACTIVE) return;
        if(r >= GRID_ROWS || r < 0) return;
        int32_t id = next_entity_id++;
        if(brains>=getZombieCost(zombie)){
            brains -= getZombieCost(zombie);
        Zombie z{};
        z.id = next_entity_id++;
        z.type = zombie;
        z.row = static_cast<uint8_t>(r);
        z.x = 8.8f;
        z.used_bfs = false;
        z.has_vaulted = false;
        switch (zombie){
            case ZOMBIE_REGULAR:
                z.hp = 100;
                z.speed = 0.1f;
                z.damage = 10;
                z.slow_ticks = 0;
                break;
            case ZOMBIE_CONEHEAD:
                z.hp = 200;
                z.speed = 0.1f;
                z.damage = 10;
                z.slow_ticks = 0;
                break;
            case ZOMBIE_BUCKETHEAD:
                z.hp = 300;
                z.speed = 0.1f;
                z.damage = 10;
                z.slow_ticks = 0;
                break;
            case ZOMBIE_NEWSPAPER:
                z.hp = 150;
                z.speed = 0.1f;
                z.damage = 10;
                z.slow_ticks = 0;
                break;

            case ZOMBIE_POLE_VAULTER:
                z.hp = 100;
                z.speed = 0.1f;
                z.damage = 10;
                z.slow_ticks = 0;
                break;
            case ZOMBIE_SMART_SWITCHER:
                z.hp = 100;
                z.speed = 0.1f;
                z.damage = 10;
                z.slow_ticks = 0;
                break;
            case ZOMBIE_GARGANTUAR:
                z.hp = 500;
                z.speed = 0.1f;
                z.damage = 20;
                z.slow_ticks = 0;
                break;
            default:
                return;
        }
        zombieLanes[r].pushBack(z);
        }

    }
    // explodes the 3x3 area around the cherry bomb, removing any  damaging zombies in that area
    void triggerCherryBombDFS(int startRow, int Startcol,int r , int c,bool visited[GRID_ROWS][GRID_COLS]){
        if(r < 0 || r >= GRID_ROWS || c < 0 || c >= GRID_COLS) return;
        if(abs(r - startRow) > 1 || abs(c - Startcol) > 1) return;
        if(visited[r][c]) return; // already visited this tile
        visited[r][c] = true;
        for(int i=0;i<GRID_ROWS;i++){
            DLLNode<Zombie>* node = zombieLanes[i].getHead();
            while(node){
                Zombie &z = node->data;
                if(z.row == r && static_cast<int>(std::floor(z.x)) == c){
                    DLLNode<Zombie>* nextNode = node->next;
                    zombieLanes[i].removeNode(node);
                    node = nextNode;
                } else {
                    node = node->next;
                }
            }
        }
        triggerCherryBombDFS(startRow, Startcol, r-1, c, visited);
        triggerCherryBombDFS(startRow, Startcol, r+1, c, visited);
        triggerCherryBombDFS(startRow, Startcol, r, c-1, visited);
        triggerCherryBombDFS(startRow, Startcol, r, c+1, visited);
    }
    struct Gridcell{
        int row;
        int col;
    };
    int findopenlanebfs(int startrow,int c){
        bool visited[GRID_ROWS][GRID_COLS] = { false };
        CircularQueue<GridCell> q(GRID_ROWS * GRID_COLS); // Capacity = 45
        q.enqueue({startrow, c});
        visited[startrow][c] = true;
        int dr[4] = { -1, 1, 0, 0 };
        int dc[4] = { 0, 0, -1, 1 };
        GridCell curr;
        while(!q.isEmpty()){
            q.dequeue(curr);
            int r = curr.row;
            int col = curr.col;
            if (curr.r != startrow && grid[curr.r][curr.c].plant_type != PLANT_WALLNUT) {
            return curr.r;
        }
            for(int i=0;i<4;i++){
                int newr = r + dr[i];
                int newc = col + dc[i];
                if(newr>=0 and newr<GRID_ROWS and newc>=0 and newc<GRID_COLS and !visited[newr][newc]){
                    if(grid[newr][newc].plant_type !=PLANT_WALLNUT ){
                        visited[newr][newc] = true;
                        q.enqueue({newr,newc});
                }

            }
            }
        }
        return -1;// not found 
    }
    void tick(){
        if(status != STATUS_ACTIVE) return;
        tick_count++;
        // every 5 ticks give 25 sun and 25 brains so neither player stucks at zero 
        if(tick_count % 5 == 0) {
            sun += 25;
            brains += 25;
        }
        for(int r=0;r<GRID_ROWS;r++){
            for(int c=0;c<GRID_COLS;c++){
                if(grid[r][c].plant_type != PLANT_NONE){
                    Tile &t = grid[r][c];
                    if (t.plant_type == PLANT_NONE) continue;

                if (t.cooldown > 0) t.cooldown--;

                if (t.plant_type == PLANT_SUNFLOWER && t.cooldown == 0) {
                    sun += 25;
                    t.cooldown = 10;
                } else if (t.plant_type == PLANT_PEASHOOTER && t.cooldown == 0) {
                    if (!zombieLanes[r].isEmpty()) {
                        Projectile p{ next_entity_id++, static_cast<uint8_t>(r),static_cast<float>(c) + 0.5f, 0.8f, 25 };
                        peaLanes[r].pushBack(p);
                        t.cooldown = 4;
                    }
                } else if (t.plant_type == PLANT_CHERRY_BOMB && t.cooldown == 0) {
                    bool visited[GRID_ROWS][GRID_COLS] = { false };
                    triggerCherryBombDFS(r, c, r, c, visited);
                    t = { PLANT_NONE, 0, 0 };
                }
            }
        }

    }

};