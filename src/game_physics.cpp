#include "game_physics.h"
#include "game_world.h" 
#include <cmath>
#include <algorithm>
#include <cstring>

static float AngleDiff(float a, float b) {
    float diff = a - b;
    while (diff <= -3.14159f) diff += 6.283185f;
    while (diff > 3.14159f) diff -= 6.283185f;
    return diff;
}

static bool IsWall(int tx, int ty, const GameData& d) {
    if (tx < 0 || tx >= d.levelW || ty < 0 || ty >= d.levelH) return true; 
    return (d.map[ty][tx].type == 1); 
}

static void SpawnSparkle(GameData& d, float x, float y, const char* text = nullptr) {
    for(int i=0; i<20; i++) {
        if (!d.sparkles[i].active) {
            d.sparkles[i].active = true; d.sparkles[i].x = x; d.sparkles[i].y = y; 
            d.sparkles[i].life = 1.0f; d.sparkles[i].text = text; 
            return;
        }
    }
}

void UpdatePhysics(GameData& d, InputSystem& input, float dt) {
    if (dt > 0.05f) dt = 0.05f; float ts = dt * 60.0f; 

    // 1. PARTICLES
    for(int i=0; i<20; i++) { 
        if (d.sparkles[i].active) { 
            if (d.sparkles[i].text) d.sparkles[i].life -= 0.015f * ts; 
            else { d.sparkles[i].life -= 0.03f * ts; d.sparkles[i].y -= 0.03f * ts; d.sparkles[i].x += sin(d.globalTimer*0.2f + i)*0.02f*ts; }
            if (d.sparkles[i].life <= 0) d.sparkles[i].active = false; 
        } 
    }

    // 2. INPUT
    d.currentState = 0; float base_acc = 0.018f; d.acc_mult = 1.0f; float friction_mult = 0.82f; float visibility = 1.0f; 
    float inX = input.analogX; float inY = input.analogY;
    if (input.Held(BTN_UP)) inY = -1.0f; if (input.Held(BTN_DOWN)) inY = 1.0f;
    if (input.Held(BTN_LEFT)) inX = -1.0f; if (input.Held(BTN_RIGHT)) inX = 1.0f;
    
    float inputMagnitude = sqrt(inX*inX + inY*inY);
    bool isNearSignal = false;
    for (int y=0; y<d.levelH; y++) for (int x=0; x<d.levelW; x++) { if (d.map[y][x].type == 2 && ((x-d.px)*(x-d.px) + (y-d.py)*(y-d.py) < 2.5f)) { isNearSignal = true; break; } }
    bool movementLocked = isNearSignal && input.Held(BTN_CROSS) && !d.isDissociated;
    
    if (d.isDissociated) {
        friction_mult = 0.99f; visibility = 5.0f; d.uiMessage = "DISSOCIATING: FIND ANCHOR";
        if (input.Held(BTN_L) && d.currentSpeed < 0.05f) { d.isDissociated = false; d.vx *= 0.1f; d.vy *= 0.1f; d.uiMessage = "RE-SYNC: ANCHOR FOUND"; d.sfxPing = true; }
    }
    
    if (!movementLocked && !d.isDissociated) {
        if (input.Held(BTN_R)) { d.currentState = 1; friction_mult = 0.94f; d.acc_mult = 1.5f; visibility = 2.2f; }
        else if (input.Held(BTN_L)) { d.currentState = -1; friction_mult = 0.55f; visibility = 0.6f; }
        if (inputMagnitude > 1.0f) { inX /= inputMagnitude; inY /= inputMagnitude; }
        float ca = base_acc * d.acc_mult * ts;
        if (std::abs(inX) > 0.15f) d.vx += inX * ca; if (std::abs(inY) > 0.15f) d.vy += inY * ca;
    } else {
        if (input.Held(BTN_R)) d.currentState = 1; else if (input.Held(BTN_L)) d.currentState = -1;
        if (movementLocked) { d.vx *= (1.0f - (0.2f * ts)); d.vy *= (1.0f - (0.2f * ts)); }
    }
    
    if (!movementLocked) { float decay = 1.0f - ((1.0f - friction_mult) * ts); if (decay < 0) decay = 0; d.vx *= decay; d.vy *= decay; }
    if (std::abs(d.vx) < 0.001f) d.vx = 0.0f; if (std::abs(d.vy) < 0.001f) d.vy = 0.0f;
    
    d.currentSpeed = sqrt(d.vx*d.vx + d.vy*d.vy);
    if (d.currentSpeed > 0.01f) d.playerAngle += AngleDiff(atan2(d.vy, d.vx) + 3.14159f, d.playerAngle) * 0.2f * ts; 
    
    // 3. COLLISION
    float rad = 0.35f; float EPS = 0.002f; bool crash = false;
    {
        float nX = d.px + d.vx * ts; int tY1 = (int)floor(d.py - rad + EPS); int tY2 = (int)floor(d.py + rad - EPS); bool hit = false;
        if (d.vx > 0) { int tX = (int)floor(nX + rad); if (IsWall(tX, tY1, d) || IsWall(tX, tY2, d)) { d.px = tX - rad - EPS; hit = true; } else d.px = nX; }
        else if (d.vx < 0) { int tX = (int)floor(nX - rad); if (IsWall(tX, tY1, d) || IsWall(tX, tY2, d)) { d.px = tX + 1.0f + rad + EPS; hit = true; } else d.px = nX; }
        if (hit && !d.isDissociated) { if (std::abs(d.vx) > 0.1f && d.crashTimer <= 0) { crash = true; d.vx = -d.vx * 0.8f; } else d.vx = 0.0f; } else if (hit) d.px = nX;
    }
    {
        float nY = d.py + d.vy * ts; int tX1 = (int)floor(d.px - rad + EPS); int tX2 = (int)floor(d.px + rad - EPS); bool hit = false;
        if (d.vy > 0) { int tY = (int)floor(nY + rad); if (IsWall(tX1, tY, d) || IsWall(tX2, tY, d)) { d.py = tY - rad - EPS; hit = true; } else d.py = nY; }
        else if (d.vy < 0) { int tY = (int)floor(nY - rad); if (IsWall(tX1, tY, d) || IsWall(tX2, tY, d)) { d.py = tY + 1.0f + rad + EPS; hit = true; } else d.py = nY; }
        if (hit && !d.isDissociated) { if (std::abs(d.vy) > 0.1f && d.crashTimer <= 0) { crash = true; d.vy = -d.vy * 0.8f; } else d.vy = 0.0f; } else if (hit) d.py = nY;
    }
    if (crash) { 
        d.capacitance -= 11.11f; d.crashTimer = 0.25f; d.crashDroneID = FindNearestDrone(d); d.crashX = d.px; d.crashY = d.py; 
        d.uiMessage = "CRASH: NOISE GENERATED"; d.messageTimer = 0.5f; d.sfxMove = true; 
        for(int i=0; i<d.droneCount; i++) {
            float dx = d.drones[i].x - d.px; float dy = d.drones[i].y - d.py;
            if (dx*dx + dy*dy < 400.0f) { d.drones[i].mode = 1; d.drones[i].targetX = d.px; d.drones[i].targetY = d.py; d.drones[i].interest = 1.0f; }
        }
        if (d.capacitance <= 0) { d.isDissociated = true; d.uiMessage = "SIGNAL LOST: DISSOCIATION"; d.messageTimer = 2.0f; } 
    }

    // 4. GAMEPLAY
    int cx = (int)floor(d.px); int cy = (int)floor(d.py);
    if (cx >= 0 && cx < d.levelW && cy >= 0 && cy < d.levelH) {
        if (d.brushesActive && d.currentSpeed > 0.01f) {
            float cleanPower = (d.currentState == -1) ? 0.08f : 0.04f;
            float prevGrime = d.map[cy][cx].grime; d.map[cy][cx].grime -= cleanPower * ts; if (d.map[cy][cx].grime < 0.0f) d.map[cy][cx].grime = 0.0f;
            if (prevGrime > 0.001f && d.map[cy][cx].grime <= 0.001f) {
                d.capacitance += 1.0f; if (d.capacitance > 100.0f) d.capacitance = 100.0f;
                d.sfxPing = true; SpawnSparkle(d, cx + 0.5f, cy + 0.5f, nullptr);
            }
        }
        if (d.map[cy][cx].type == 3) { 
            d.map[cy][cx].type = 0; const char* word = d.translator.UnlockNext(d.currentChapter);
            if (word) { d.uiMessage = "SYSTEM: SYNTAX UNLOCKED"; SpawnSparkle(d, 0, 0, word); } 
            else { d.uiMessage = "DATA RECOVERED: CACHE REFRESHED"; }
            d.messageTimer = 2.0f; d.sfxSelect = true; 
        }
    }

    // 5. DRONES
    float minDroneDist = 999.0f;
    bool isStandingStill = (d.currentSpeed < 0.005f);
    bool movingDiagonal = (std::abs(d.vx) > 0.01f && std::abs(d.vy) > 0.01f);
    d.lightRadius += ((2.5f + (d.capacitance / 100.0f) * 3.5f) - d.lightRadius) * 0.05f * ts;
    float baseEntropy = 0.005f; float speedTax = d.currentSpeed * 0.05f; float brushTax = d.brushesActive ? 0.01f : 0.0f;
    d.capacitance -= (baseEntropy + speedTax + brushTax) * ts; 

    for (int i=0; i<d.droneCount; i++) {
        Entity &e = d.drones[i];
        float toPx = d.px - e.x; float toPy = d.py - e.y; float distSq = toPx*toPx + toPy*toPy; float dist = sqrt(distSq);
        if (distSq < minDroneDist) minDroneDist = distSq;
        float detectRad = fmax(6.0f * visibility, 5.0f); float irritationDelta = 0.0f;

        if (e.mode == 1) { // ALERT
             if ((e.targetX-e.x)*(e.targetX-e.x) + (e.targetY-e.y)*(e.targetY-e.y) < 0.5f) { e.mode = 0; e.interest = 0.0f; if (d.crashDroneID == i) d.crashDroneID = -1; }
        }
        else if (dist < detectRad) {
            float proximityFactor = 1.0f - (dist / detectRad);
            irritationDelta += 0.005f * proximityFactor;
            if (movingDiagonal) irritationDelta += 0.03f; if (d.currentState == 1) irritationDelta += 0.04f;
            if (isStandingStill) irritationDelta += 0.05f; if (d.brushesActive) irritationDelta -= 0.02f; else irritationDelta += 0.01f;
        } else irritationDelta -= 0.01f;

        e.interest += irritationDelta * ts; e.interest = std::max(0.0f, std::min(1.2f, e.interest));
        if (d.mapIntegrity > 0.95f && e.interest > 0.85f) e.interest = 0.85f;
        if (e.mode != 1) { if (e.interest > 0.9f) e.mode = 3; else if (e.interest > 0.4f) e.mode = 2; else e.mode = 0; } 
        else { if ((e.targetX-e.x)*(e.targetX-e.x) + (e.targetY-e.y)*(e.targetY-e.y) < 0.5f) { e.mode = 0; if (d.crashDroneID == i) d.crashDroneID = -1; } }

        // --- AUTONOMOUS PATROL LOGIC ---
        float tX = e.x, tY = e.y, mS = 0.0f;
        
        if (e.mode == 0) { // IDLE / PATROL
            if (abs(e.x - e.targetX) < 1.0f && abs(e.y - e.targetY) < 1.0f) {
                 int attempts = 0;
                 bool found = false;
                 while(attempts < 20) { // More attempts to find valid floor
                     int rx = rand() % d.levelW;
                     int ry = rand() % d.levelH;
                     // Must be floor AND far enough away to constitute a "journey"
                     float dToTarget = sqrt(pow(rx - e.x, 2) + pow(ry - e.y, 2));
                     if (d.map[ry][rx].type == 0 && dToTarget > 5.0f) {
                         e.targetX = rx + 0.5f; 
                         e.targetY = ry + 0.5f;
                         found = true;
                         break;
                     }
                     attempts++;
                 }
                 // Fallback: If stuck or map too tight, target Player to force interaction
                 if (!found) {
                     e.targetX = d.px;
                     e.targetY = d.py;
                 }
            }
            
            tX = e.targetX; tY = e.targetY;
            mS = 0.015f; 
            
            // Randomized bobbing frequency to desync drones
            float bobFreq = 0.03f + (e.animOffset * 0.005f); 
            tX += sin(d.globalTimer * bobFreq + e.animOffset) * 0.4f;
            tY += cos(d.globalTimer * (bobFreq * 0.8f) + e.animOffset) * 0.4f;
        }
        else if (e.mode == 1) { tX = e.targetX; tY = e.targetY; mS = 0.035f; } 
        else if (e.mode == 2) { d.capacitance -= 0.02f * ts; if (dist > 0.1f) { tX = d.px - (toPx/dist * 4.0f); tY = d.py - (toPy/dist * 4.0f); mS = 0.025f; } } 
        else if (e.mode == 3) { d.capacitance -= 0.25f * ts; tX = d.px; tY = d.py; mS = 0.06f; } 

        float dx = tX - e.x; float dy = tY - e.y; float dLen = sqrt(dx*dx + dy*dy);
        if (dLen > 0.1f) { e.vx += (dx / dLen) * mS * ts; e.vy += (dy / dLen) * mS * ts; }
        e.vx *= (1.0f - (0.1f * ts)); e.vy *= (1.0f - (0.1f * ts));
        
        for(int j=0; j<d.droneCount; j++) { if (i==j) continue; float rx = d.drones[j].x - e.x; float ry = d.drones[j].y - e.y; float rD = rx*rx + ry*ry; if (rD < 1.0f && rD > 0.001f) { float rL = sqrt(rD); e.vx -= (rx/rL)*0.02f*ts; e.vy -= (ry/rL)*0.02f*ts; } }
        
        e.x += e.vx * ts; e.y += e.vy * ts;
        if (e.x < 1) { e.x=1; e.vx=0; } if (e.x > d.levelW-2) { e.x=d.levelW-2; e.vx=0; }
        if (e.y < 1) { e.y=1; e.vy=0; } if (e.y > d.levelH-2) { e.y=d.levelH-2; e.vy=0; }
    }
    if (d.capacitance <= 0) d.state = STATE_GAMEOVER;
}