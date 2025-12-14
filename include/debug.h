#ifndef DEBUG_H
#define DEBUG_H
#include <SDL2/SDL.h>
#include "font.h"

const int MAX_LOG_LINES = 8;
const int LOG_LINE_LEN = 64;

struct DebugSystem {
    bool visible;
    float fps;
    float frameTimer;
    int frameCount;
    
    unsigned int dynamicRamUsed; 
    unsigned int dynamicRamFree;

    float timeUpdate;
    float timeRender;
    
    int drawCalls;
    int visibleTiles;
    int batchedWalls;
    int visibleDrones;

    char logs[MAX_LOG_LINES][LOG_LINE_LEN];
    int logHead;

    Uint64 tStart;

    void Init();
    void Toggle();
    void Log(const char* fmt, ...);
    void StartTimer();
    float EndTimer();
    void Update(float dt);
    void Draw(SDL_Renderer* r, FontSystem& font, int screenW, int screenH);
};

// The global instance is declared here, but defined in the .cpp
extern DebugSystem DBG;

#endif