#ifndef GAME_TYPES_H
#define GAME_TYPES_H

#include <SDL2/SDL.h>

// COMPACT SIZES for higher density
const int MAX_MAP_W = 80; 
const int MAX_MAP_H = 60;
const int TILE_SIZE = 8; 

extern const SDL_Color C_BG;      
extern const SDL_Color C_WARDEN_TXT; 
extern const SDL_Color C_TEXT;
extern const SDL_Color C_WHISPER;      
extern const SDL_Color C_DRONE_IDLE;
extern const SDL_Color C_DRONE_ALERT;
extern const SDL_Color C_FLOOR_CLEAN; 
extern const SDL_Color C_HUD_BG;
extern const SDL_Color C_BAR_FULL;
extern const SDL_Color C_BAR_LOW;
extern const SDL_Color C_SIGNAL_TXT;
extern const SDL_Color C_PURIFIED;

enum GameState { 
    STATE_BOOT, STATE_TITLE, STATE_MENU, 
    STATE_TUTORIAL, 
    STATE_READING, STATE_PLAYING, STATE_PAUSE, STATE_CODEX,
    STATE_FRAGMENT, STATE_ENDING, STATE_CYCLE_END, STATE_GAMEOVER 
};

struct __attribute__((packed)) Entity { 
    float x, y; 
    float vx, vy; 
    float interest; 
    bool alert; 
    float animOffset; 
    int mode; 
    float targetX, targetY; 
    float timer; // NEW: Individual timer for independent AI logic
};

struct __attribute__((packed)) Tile { int type; float grime; }; 

struct __attribute__((packed)) Particle {
    float x, y; float life; bool active; const char* text;
};

#include "dictionary.h" 

struct AudioEngine;

struct GameData {
    GameState state;
    AudioEngine* audio;
    TranslationSystem translator;
    
    SDL_Texture* mapChunks[2][2]; 
    
    bool debugMode;
    float fps; float globalTimer; float frameTimer; int frameCount;
    bool sfxMove; bool sfxSelect; bool sfxPing;
    float bootTimer; int bootStage; int menuSelection; int pauseSelection;
    const char* uiMessage; const char* compassDir; char integrityBuffer[32];
    int currentChapter; int currentLine; const char* currentFragmentText;
    int collected; float listenProgress;
    float px, py; float vx, vy; float acc = 0.015f; float currentSpeed; 
    float playerAngle; float capacitance; float lightRadius;     
    float acc_mult = 1.0f; float friction_mult = 1.0f; int currentState; 
    bool brushesActive; bool isDissociated;
    float crashTimer; int crashDroneID; float crashX, crashY;
    float saveFlashTimer; float brushFlashTimer; float messageTimer; 
    
    float signalBarAnim; 

    int levelW; int levelH; float mapIntegrity;
    bool tutorialSeen; int tutorialPage; bool saveExists; 
    Tile map[MAX_MAP_H][MAX_MAP_W];
    Entity dust[50]; Entity drones[20]; Particle sparkles[20]; 
    int droneCount;
};
#endif