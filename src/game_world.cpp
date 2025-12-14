#include "game_world.h"
#include "story.h"
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <vector>

// --- HELPER FUNCTIONS ---

void CarveRect(GameData& d, int x, int y, int w, int h) {
    for(int iy = y; iy < y + h; iy++) {
        for(int ix = x; ix < x + w; ix++) {
            if(ix >= 1 && ix < d.levelW - 1 && iy >= 1 && iy < d.levelH - 1) {
                d.map[iy][ix].type = 0;
            }
        }
    }
}

void CarveLine(GameData& d, int x, int y, int length, bool vertical, int width) {
    if (vertical) CarveRect(d, x, y, width, length);
    else CarveRect(d, x, y, length, width);
}

struct Point { int x, y; };

// --- ZONES ---
void Gen_HighBay(GameData& d, int x, int y, int w, int h) {
    CarveRect(d, x, y, w, h);
    for (int ix = x + 1; ix < x + w - 1; ix += 2) { 
        for (int iy = y + 2; iy < y + h - 2; iy++) {
            d.map[iy][ix].type = 1;
        }
        if (rand() % 3 == 0) {
            int gapY = y + 2 + rand() % (h - 4);
            d.map[gapY][ix].type = 0;
        }
    }
}

void Gen_Processing(GameData& d, int x, int y, int w, int h) {
    CarveRect(d, x, y, w, h);
    int density = (w * h) / 15; 
    for(int i=0; i<density; i++) {
        int ox = x + 1 + rand() % (w - 2);
        int oy = y + 1 + rand() % (h - 2);
        d.map[oy][ox].type = 1;
    }
}

void Gen_SnakeSystem(GameData& d, int x, int y, int w, int h) {
    for(int iy = y; iy < y+h; iy++) for(int ix = x; ix < x+w; ix++) d.map[iy][ix].type = 1;
    int cy = y + 1; int cx = x + 1; bool right = true;
    while (cy < y + h - 1) {
        d.map[cy][cx].type = 0;
        if (right) { if (cx < x + w - 2) cx++; else { cy++; right = false; } } 
        else { if (cx > x + 1) cx--; else { cy++; right = true; } }
    }
}

void Gen_SecureRoom(GameData& d, int x, int y, int w, int h, std::vector<Point>& signalSpots) {
    CarveRect(d, x + 1, y + 1, w - 2, h - 2);
    int side = rand() % 4;
    if (side == 0) d.map[y][x + w/2].type = 0; 
    else if (side == 1) d.map[y + h - 1][x + w/2].type = 0;
    else if (side == 2) d.map[y + h/2][x].type = 0;
    else d.map[y + h/2][x + w - 1].type = 0;
    signalSpots.push_back({x + w/2, y + h/2});
}

// --- MAIN ALGO ---
void Algo_Warehouse_Proc(GameData& d, std::vector<Point>& potentialSignalSpots) {
    for(int y=0; y<d.levelH; y++) for(int x=0; x<d.levelW; x++) d.map[y][x] = {1, 1.0f};

    int arterySpacingX = 10 + rand() % 8;
    int arterySpacingY = 8 + rand() % 6;
    int arteryWidth = 2; 

    for(int y=2; y < d.levelH - 2; y += arterySpacingY) CarveLine(d, 2, y, d.levelW - 4, false, arteryWidth);
    for(int x=2; x < d.levelW - 2; x += arterySpacingX) CarveLine(d, x, 2, d.levelH - 4, true, arteryWidth);
    
    CarveRect(d, 1, 1, d.levelW-2, 2); CarveRect(d, 1, d.levelH-3, d.levelW-2, 2);
    CarveRect(d, 1, 1, 2, d.levelH-2); CarveRect(d, d.levelW-3, 1, 2, d.levelH-2);

    for(int y=2; y < d.levelH - arterySpacingY; y += arterySpacingY) {
        for(int x=2; x < d.levelW - arterySpacingX; x += arterySpacingX) {
            int zx = x + arteryWidth; int zy = y + arteryWidth;
            int zw = arterySpacingX - arteryWidth; int zh = arterySpacingY - arteryWidth;
            if (zw < 3 || zh < 3) continue;
            int typeRoll = rand() % 100;
            
            if (d.currentChapter == 0) {
                if (typeRoll < 10) Gen_SecureRoom(d, zx, zy, zw, zh, potentialSignalSpots);
                else if (typeRoll < 80) Gen_Processing(d, zx, zy, zw, zh);
                else Gen_HighBay(d, zx, zy, zw, zh);
            } else if (d.currentChapter == 1) {
                if (typeRoll < 20) Gen_SecureRoom(d, zx, zy, zw, zh, potentialSignalSpots);
                else if (typeRoll < 80) Gen_HighBay(d, zx, zy, zw, zh);
                else Gen_SnakeSystem(d, zx, zy, zw, zh);
            } else {
                if (typeRoll < 35) Gen_SecureRoom(d, zx, zy, zw, zh, potentialSignalSpots);
                else if (typeRoll < 70) Gen_SnakeSystem(d, zx, zy, zw, zh);
                else Gen_HighBay(d, zx, zy, zw, zh);
            }
        }
    }
    
    int corruptionAmt = (d.currentChapter + 1) * 12;
    for(int i=0; i<corruptionAmt; i++) {
        int cx = rand() % (d.levelW - 6) + 3; int cy = rand() % (d.levelH - 6) + 3;
        for(int s=0; s<25; s++) {
            if (cx>1 && cx<d.levelW-1 && cy>1 && cy<d.levelH-1) { d.map[cy][cx].type = 0; d.map[cy][cx+1].type = 0; }
            if(rand()%2) cx += (rand()%3)-1; else cy += (rand()%3)-1;
        }
    }
}

// Helper to spawn a drone with randomized offset
void SpawnDrone(GameData& d, float x, float y) {
    if (d.droneCount < 20) {
        // Random Anim Offset (0.0 to 6.28)
        float animOffset = (float)(rand() % 628) / 100.0f; 
        
        // CRITICAL FIX: Initialize TargetX/TargetY to Self (x,y).
        // The physics engine detects "at target" and picks a new random one immediately.
        d.drones[d.droneCount++] = { x, y, 0,0,0,false, animOffset, 0, x, y };
    }
}

void PlaceObjectsGuaranteed(GameData& d, std::vector<Point>& preferredSignals, int signalsNeeded, int fragmentsNeeded, int dronesNeeded) {
    std::vector<Point> allFloors; allFloors.reserve(d.levelW * d.levelH / 2);
    for(int y=1; y<d.levelH-1; y++) for(int x=1; x<d.levelW-1; x++) if (d.map[y][x].type == 0) allFloors.push_back({x, y});
    if (allFloors.empty()) return;

    d.px = allFloors[0].x + 0.5f; d.py = allFloors[0].y + 0.5f;
    
    std::vector<Point> distantFloors;
    for(const auto& p : allFloors) { if (sqrt(pow(p.x - d.px, 2) + pow(p.y - d.py, 2)) > 15.0f) distantFloors.push_back(p); }
    std::vector<Point>& pool = distantFloors.size() > 20 ? distantFloors : allFloors;

    int signalsPlaced = 0;
    for(const auto& p : preferredSignals) {
        if (signalsPlaced >= signalsNeeded) break;
        if (sqrt(pow(p.x - d.px, 2) + pow(p.y - d.py, 2)) > 15.0f && d.map[p.y][p.x].type == 0) {
            d.map[p.y][p.x].type = 2; signalsPlaced++;
            
            // Check guard spawn location validity
            if (d.map[p.y][p.x + 1].type == 0) SpawnDrone(d, p.x + 1, p.y); 
            else if (d.map[p.y][p.x - 1].type == 0) SpawnDrone(d, p.x - 1, p.y); 
            else SpawnDrone(d, p.x, p.y); // Stack on signal if nowhere else
        }
    }
    
    while(signalsPlaced < signalsNeeded && !pool.empty()) {
        int idx = rand() % pool.size(); Point p = pool[idx];
        if (d.map[p.y][p.x].type == 0) {
            d.map[p.y][p.x].type = 2; signalsPlaced++;
            SpawnDrone(d, p.x, p.y); // Spawn on top to be safe
        }
        pool.erase(pool.begin() + idx);
    }

    int fragsPlaced = 0;
    while(fragsPlaced < fragmentsNeeded && !pool.empty()) {
        int idx = rand() % pool.size(); Point p = pool[idx];
        if (d.map[p.y][p.x].type == 0) { d.map[p.y][p.x].type = 3; fragsPlaced++; }
        pool.erase(pool.begin() + idx);
    }

    // Spawn roaming drones
    while(d.droneCount < dronesNeeded && !pool.empty()) {
        int idx = rand() % pool.size(); Point p = pool[idx];
        if (d.map[p.y][p.x].type == 0) SpawnDrone(d, p.x + 0.5f, p.y + 0.5f);
        pool.erase(pool.begin() + idx);
    }
}

void GenerateLevelData(GameData& d) {
    if (d.currentChapter == 0) { d.levelW = 40; d.levelH = 25; }
    else if (d.currentChapter == 1) { d.levelW = 55; d.levelH = 35; }
    else { d.levelW = 70; d.levelH = 50; }

    int targetDrones = storyBook[d.currentChapter].drone_count;
    int reqWhispers = storyBook[d.currentChapter].required_whispers;
    int reqFragments = 2; 

    d.droneCount = 0; d.collected = 0; d.listenProgress = 0; 
    d.uiMessage = "SYSTEM ONLINE"; d.crashDroneID = -1; d.crashTimer = 0;

    std::vector<Point> preferredSignals;
    Algo_Warehouse_Proc(d, preferredSignals);
    PlaceObjectsGuaranteed(d, preferredSignals, reqWhispers, reqFragments, targetDrones);
}

void FindSafeSpawn(const GameData& d, float& x, float& y) { } 

int FindNearestDrone(const GameData& d) {
    int id = -1; float minDist = 99999.0f;
    for(int i=0; i<d.droneCount; i++) {
        float dx = d.px - d.drones[i].x; float dy = d.py - d.drones[i].y;
        float dist = dx*dx + dy*dy; if (dist < minDist) { minDist = dist; id = i; }
    }
    return id;
}