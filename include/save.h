#ifndef SAVE_H
#define SAVE_H

#include "game_types.h"
#include "story.h" 

const int SAVE_BUFFER_SIZE = 262144; 

struct __attribute__((packed)) SaveProfile {
    bool valid;
    bool tutorialSeen;
    int currentChapter;
    int currentLine;
    int collected;
    
    float px, py;
    float vx, vy;
    float capacitance;
    float currentSpeed;
    float playerAngle;
    bool brushesActive;
    bool isDissociated;
    int currentState; 
    
    // NEW: Flags that this save file is a "Revisit" start point
    bool startNewCycle; 
    
    bool unlockedWords[K_COUNT]; 
    Tile map[MAX_MAP_H][MAX_MAP_W];
    Entity drones[20];
    int droneCount;
    int levelW;
    int levelH;
};

int PerformFileSystemOp(SaveProfile& profile, bool isSaving);
bool SaveFileExists();
void EnsureSaveDirectory();

#endif