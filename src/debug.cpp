#include "debug.h"
#include <cstdio>
#include <cstdarg>
#include <cstring>

// Define the global instance
DebugSystem DBG;

void DebugSystem::Init() {
    visible = false;
    fps = 60.0f;
    frameTimer = 0.0f;
    frameCount = 0;
    dynamicRamUsed = 0;
    dynamicRamFree = 0;
    
    timeUpdate = 0; timeRender = 0;
    drawCalls = 0; visibleTiles = 0; batchedWalls = 0; visibleDrones = 0;

    logHead = 0;
    for(int i=0; i<MAX_LOG_LINES; i++) logs[i][0] = '\0';
}

void DebugSystem::Toggle() { visible = !visible; }

void DebugSystem::Log(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vsnprintf(logs[logHead], LOG_LINE_LEN, fmt, args);
    va_end(args);
    logHead = (logHead + 1) % MAX_LOG_LINES;
}

void DebugSystem::StartTimer() {
    tStart = SDL_GetPerformanceCounter();
}

float DebugSystem::EndTimer() {
    Uint64 tEnd = SDL_GetPerformanceCounter();
    return (float)((tEnd - tStart) * 1000.0 / SDL_GetPerformanceFrequency());
}

void DebugSystem::Update(float dt) {
    frameTimer += dt;
    frameCount++;
    if (frameTimer >= 1.0f) {
        fps = frameCount / frameTimer;
        frameCount = 0;
        frameTimer = 0;
    }
}

void DebugSystem::Draw(SDL_Renderer* r, FontSystem& font, int screenW, int screenH) {
    if (!visible) return;

    int startX = screenW - 160;
    int startY = 0;

    SDL_Rect bg = {startX, startY, 160, 110}; 
    SDL_SetRenderDrawColor(r, 0, 0, 0, 200);
    SDL_RenderFillRect(r, &bg);

    SDL_SetTextureColorMod(font.texture, 0, 255, 0);
    
    char buffer[64];
    int y = startY + 5;

    sprintf(buffer, "FPS: %.1f", fps);
    font.Draw(r, buffer, startX + 5, y); y += 10;

    SDL_SetTextureColorMod(font.texture, 255, 255, 0);
    sprintf(buffer, "UPD: %.2f ms", timeUpdate);
    font.Draw(r, buffer, startX + 5, y); y += 10;
    
    sprintf(buffer, "DRW: %.2f ms", timeRender);
    font.Draw(r, buffer, startX + 5, y); y += 10;

    SDL_SetTextureColorMod(font.texture, 0, 255, 255);
    sprintf(buffer, "DrwCalls: %d", drawCalls);
    font.Draw(r, buffer, startX + 5, y); y += 10;
    
    sprintf(buffer, "Tiles: %d", visibleTiles);
    font.Draw(r, buffer, startX + 5, y); y += 10;
    
    sprintf(buffer, "Walls: %d", batchedWalls);
    font.Draw(r, buffer, startX + 5, y); y += 10;

    // LOG CONSOLE
    int logY = screenH - (MAX_LOG_LINES * 10) - 5;
    SDL_Rect logBg = {0, logY - 5, 250, (MAX_LOG_LINES * 10) + 5};
    SDL_SetRenderDrawColor(r, 0, 0, 0, 150);
    SDL_RenderFillRect(r, &logBg);

    SDL_SetTextureColorMod(font.texture, 200, 200, 200); 
    
    for(int i=0; i<MAX_LOG_LINES; i++) {
        int idx = (logHead + i) % MAX_LOG_LINES;
        if (logs[idx][0] != '\0') {
            font.Draw(r, logs[idx], 5, logY + (i * 10));
        }
    }
}