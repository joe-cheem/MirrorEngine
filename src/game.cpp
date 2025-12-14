#include "game.h"
#include "game_world.h"
#include "game_physics.h"
#include "game_render.h"
#include "save.h"
#include "story.h"
#include "debug.h"
#include <cstdlib>
#include <cstdio>
#include <algorithm>
#include <cstring> 
#include <ctime> 

void GameEngine::Init(AudioEngine* a) {
    srand(time(NULL)); 
    data.audio = a;
    data.translator.Init();
    ResetSystem();
    data.debugMode = false;
    data.fps = 60.0f; data.frameTimer = 0.0f; data.frameCount = 0;
    data.playerAngle = 3.14159f;
    for(int y=0; y<2; y++) for(int x=0; x<2; x++) data.mapChunks[y][x] = NULL;
    data.saveExists = SaveFileExists();
    for(int i=0; i<50; i++) data.dust[i] = {(float)(rand()%480), (float)(rand()%272), (float)(rand()%10-5)/20.0f, (float)(rand()%10-5)/20.0f, 0.0f, false, (float)(rand()%100), 0, 0, 0};
    for(int i=0; i<20; i++) data.sparkles[i].active = false;
    DBG.Init(); GenerateLevelData(data);
}

void GameEngine::Cleanup() { 
    for(int y=0; y<2; y++) for(int x=0; x<2; x++) {
        if (data.mapChunks[y][x]) { SDL_DestroyTexture(data.mapChunks[y][x]); data.mapChunks[y][x] = NULL; }
    }
}

void GameEngine::ResetSystem() {
    data.state = STATE_BOOT; data.brushesActive = false; data.globalTimer = 0; data.bootTimer = 0; data.bootStage = 0; 
    data.menuSelection = 0; data.pauseSelection = 0; data.px = 0; data.py = 0; data.vx = 0; data.vy = 0;
    data.uiMessage = ""; data.compassDir = ""; data.currentFragmentText = ""; data.crashTimer = 0.0f; data.crashDroneID = -1;
    data.mapIntegrity = 0.0f; data.levelW = 40; data.levelH = 25; 
    data.sfxMove = false; data.sfxSelect = false; data.sfxPing = false; data.saveFlashTimer = 0.0f; data.brushFlashTimer = 0.0f; data.messageTimer = 0.0f;
    data.isDissociated = false; data.currentState = 0; data.droneCount = 0;
    data.signalBarAnim = 0.0f; 
    data.saveExists = SaveFileExists();
}

void GameEngine::StartGame() {
    if (SDL_WasInit(SDL_INIT_AUDIO) == 0) { SDL_InitSubSystem(SDL_INIT_AUDIO); data.audio->Init(); }
    data.currentChapter = 0; data.currentLine = 0; data.capacitance = 100.0f;
    if (!data.saveExists) data.translator.Init(); 
    data.tutorialSeen = false; data.state = STATE_TUTORIAL; data.tutorialPage = 0;
    data.isDissociated = false; data.currentState = 0;
    GenerateLevelData(data);
}

void GameEngine::PerformSave(SDL_Renderer* r, FontSystem& font) {
    SaveProfile* prof = new SaveProfile();
    if (!prof) { data.uiMessage = "ERR: RAM FULL"; return; }
    
    prof->valid = true; 
    
    // NEW: Handle Cycle Reset Logic
    if (data.state == STATE_CYCLE_END) {
        prof->currentChapter = 0;
        prof->currentLine = 0;
        prof->collected = 0;
        prof->tutorialSeen = true;
        prof->startNewCycle = true; // MARKER: Force regenerate on load
    } else {
        prof->currentChapter = data.currentChapter; 
        prof->currentLine = data.currentLine; 
        prof->collected = data.collected; 
        prof->tutorialSeen = true; 
        prof->startNewCycle = false;
    }
    
    prof->px = data.px; prof->py = data.py; prof->vx = data.vx; prof->vy = data.vy; prof->currentSpeed = data.currentSpeed; prof->playerAngle = data.playerAngle;
    prof->brushesActive = data.brushesActive; prof->isDissociated = data.isDissociated; prof->currentState = data.currentState;
    prof->capacitance = data.capacitance; prof->droneCount = data.droneCount; prof->levelW = data.levelW; prof->levelH = data.levelH; 
    for(int i=0; i<K_COUNT; i++) prof->unlockedWords[i] = data.translator.unlocked[i];
    memcpy(prof->map, data.map, sizeof(data.map)); memcpy(prof->drones, data.drones, sizeof(data.drones));
    
    Draw(r, font, 480, 272); SDL_RenderPresent(r);
    int result = PerformFileSystemOp(*prof, true);
    if (data.audio) { data.audio->deviceId = 0; data.audio->Init(); }
    
    delete prof;
    if (result == 0) { 
        data.saveExists = true; data.uiMessage = "SYSTEM SAVED"; data.sfxPing = true; data.saveFlashTimer = 0.5f; 
        if (data.state == STATE_CYCLE_END) {
            ResetSystem();
            data.state = STATE_MENU;
        }
    } else { 
        static char buf[32]; sprintf(buf, "SAVE ERR: 0x%08X", result); data.uiMessage = buf;
        if ((unsigned int)result == 0x80110401) DBG.Log("Tip: Delete old save folder");
    }
}

void GameEngine::PerformLoad(SDL_Renderer* r, FontSystem& font) {
    SaveProfile* prof = new SaveProfile();
    if (!prof) { data.uiMessage = "ERR: MEMORY LOW"; return; }
    Draw(r, font, 480, 272); SDL_RenderPresent(r); 
    int result = PerformFileSystemOp(*prof, false);
    if (data.audio) { data.audio->deviceId = 0; data.audio->Init(); }

    if (result == 0 && prof->valid) {
        data.currentChapter = prof->currentChapter; data.tutorialSeen = prof->tutorialSeen; data.currentLine = prof->currentLine; data.collected = prof->collected;
        data.px = prof->px; data.py = prof->py; data.vx = prof->vx; data.vy = prof->vy; data.currentSpeed = prof->currentSpeed; data.playerAngle = prof->playerAngle;
        data.brushesActive = prof->brushesActive; data.isDissociated = prof->isDissociated; data.currentState = prof->currentState; data.capacitance = prof->capacitance;
        for(int i=0; i<K_COUNT; i++) data.translator.unlocked[i] = prof->unlockedWords[i];

        // CHECK: Is this a "New Cycle" save?
        if (prof->startNewCycle) {
            // IGNORE map data in file. Generate FRESH level 1.
            for(int y=0; y<2; y++) for(int x=0; x<2; x++) if(data.mapChunks[y][x]) { SDL_DestroyTexture(data.mapChunks[y][x]); data.mapChunks[y][x] = NULL; }
            
            // Set Chapter 0 manually just in case
            data.currentChapter = 0;
            data.state = STATE_READING; // Start with intro text
            GenerateLevelData(data); // Generate Level 1
            data.uiMessage = "PROTOCOL RESTARTED";
        } else {
            // STANDARD LOAD
            data.levelW = prof->levelW; data.levelH = prof->levelH;
            memcpy(data.map, prof->map, sizeof(data.map)); 
            memcpy(data.drones, prof->drones, sizeof(data.drones)); 
            data.droneCount = prof->droneCount;
            
            if (data.levelW < 10 || data.levelH < 10) { data.uiMessage = "LOAD ERR: CORRUPT"; ResetSystem(); data.state = STATE_MENU; } 
            else {
                for(int y=0; y<2; y++) for(int x=0; x<2; x++) if(data.mapChunks[y][x]) { SDL_DestroyTexture(data.mapChunks[y][x]); data.mapChunks[y][x] = NULL; }
                data.state = STATE_PLAYING; data.uiMessage = "SYSTEM LOADED";
            }
        }
    } else { static char buf[32]; sprintf(buf, "LOAD ERR: 0x%08X", result); data.uiMessage = buf; }
    delete prof; data.sfxSelect = true;
}

void GameEngine::Draw(SDL_Renderer* r, FontSystem& font, int screenW, int screenH) {
    DBG.StartTimer(); 
    if ((data.state == STATE_PLAYING || data.state == STATE_PAUSE || data.state == STATE_FRAGMENT || data.state == STATE_GAMEOVER) && !data.mapChunks[0][0]) { BakeStaticMap(r, data, font); }
    DBG.drawCalls = 0; DBG.visibleTiles = 0; DBG.batchedWalls = 0; DBG.visibleDrones = 0;
    
    bool wardenMode = (data.state <= STATE_MENU || data.state == STATE_CYCLE_END);
    if (wardenMode) SDL_SetRenderDrawColor(r, 40, 30, 10, 255); else SDL_SetRenderDrawColor(r, C_BG.r, C_BG.g, C_BG.b, 255);
    SDL_RenderClear(r);
    for (int i=0; i<50; i++) { 
        if (wardenMode) SDL_SetRenderDrawColor(r, 100, 80, 20, 100); else SDL_SetRenderDrawColor(r, 150, 150, 180, (int)(100 + sin(data.globalTimer*0.1)*50)); 
        SDL_RenderDrawPoint(r, (int)data.dust[i].x, (int)data.dust[i].y); 
    }
    
    if (data.state == STATE_PLAYING || data.state == STATE_PAUSE || data.state == STATE_FRAGMENT || data.state == STATE_GAMEOVER || data.state == STATE_TUTORIAL) 
        DrawWorld(r, data, font, screenW, screenH);
        
    if (data.state == STATE_CODEX) DrawCodex(r, data, font, screenW, screenH);
    if (data.state == STATE_PLAYING) DrawUI(r, data, font, screenW, screenH);
    
    if (data.state == STATE_BOOT) { SDL_SetTextureColorMod(font.texture, C_WARDEN_TXT.r, C_WARDEN_TXT.g, C_WARDEN_TXT.b); for (int i=0; i<data.bootStage && i < sysData.bootCount; i++) font.Draw(r, sysData.bootSequence[i], 20, 20 + (i*15), false, false); }
    else if (data.state == STATE_TITLE) { SDL_SetTextureColorMod(font.texture, C_WARDEN_TXT.r, C_WARDEN_TXT.g, C_WARDEN_TXT.b); font.Draw(r, "THE WARDEN OS", 180, 100, false, false); if (((int)data.globalTimer/30)%2 == 0) font.Draw(r, "PRESS START", 190, 150, false, false); }
    else if (data.state == STATE_MENU) {
        SDL_SetTextureColorMod(font.texture, C_WARDEN_TXT.r, C_WARDEN_TXT.g, C_WARDEN_TXT.b); font.Draw(r, "--- COMMAND LINE ---", 20, 20, false, false);
        if (data.uiMessage && data.uiMessage[0] != '\0') { SDL_SetTextureColorMod(font.texture, 255, 50, 50); font.Draw(r, data.uiMessage, 20, 250, false, false); }
        const char* currentOptions[3]; int currentCount = 0; currentOptions[currentCount++] = sysData.menuOptions[0];
        if (data.saveExists) currentOptions[currentCount++] = sysData.menuOptions[1];
        currentOptions[currentCount++] = sysData.menuOptions[2];
        for (int i=0; i < currentCount; i++) { 
            if (i == data.menuSelection) { SDL_SetTextureColorMod(font.texture, 0, 255, 0); font.Draw(r, "> ", 40, 60 + (i*20), false, false); font.Draw(r, currentOptions[i], 40 + 16, 60 + (i*20), false, false); } 
            else { SDL_SetTextureColorMod(font.texture, C_WARDEN_TXT.r, C_WARDEN_TXT.g, C_WARDEN_TXT.b); font.Draw(r, "  ", 40, 60 + (i*20), false, false); font.Draw(r, currentOptions[i], 40 + 16, 60 + (i*20), false, false); } 
        }
    }
    else if (data.state == STATE_CYCLE_END) {
        SDL_SetTextureColorMod(font.texture, C_WARDEN_TXT.r, C_WARDEN_TXT.g, C_WARDEN_TXT.b); 
        font.Draw(r, "CYCLE COMPLETE.", 180, 100, false, false);
        font.Draw(r, "SAVE DICTIONARY DATA?", 160, 120, false, false);
        if (data.menuSelection == 0) SDL_SetTextureColorMod(font.texture, 0, 255, 0); else SDL_SetTextureColorMod(font.texture, 150, 150, 150);
        font.Draw(r, "YES (SAVE & EXIT)", 180, 150, false, false);
        if (data.menuSelection == 1) SDL_SetTextureColorMod(font.texture, 0, 255, 0); else SDL_SetTextureColorMod(font.texture, 150, 150, 150);
        font.Draw(r, "NO (RETURN)", 180, 170, false, false);
    }
    else if (data.state == STATE_TUTORIAL) DrawTutorial(r, data, font, screenW, screenH);
    else if (data.state == STATE_READING) { SDL_SetRenderDrawColor(r, 0, 0, 0, 200); SDL_Rect fs = {0,0,screenW,screenH}; SDL_RenderFillRect(r, &fs); const char* line = storyBook[data.currentChapter].lines[data.currentLine]; int len = 0; while(line[len]!='\0') len++; int tx = (screenW - (len*8))/2; SDL_SetTextureColorMod(font.texture, C_TEXT.r, C_TEXT.g, C_TEXT.b); font.Draw(r, line, tx, screenH/2 - 40, false, false); SDL_SetTextureColorMod(font.texture, 100, 100, 100); font.Draw(r, "[X] Next", screenW/2 - 32, screenH - 20, false, false); }
    else if (data.state == STATE_FRAGMENT) { SDL_SetRenderDrawColor(r, 0, 0, 0, 200); SDL_Rect fs = {0,0,screenW,screenH}; SDL_RenderFillRect(r, &fs); const char* fText = data.currentFragmentText; int len = 0; while(fText[len]!='\0') len++; int tx = (screenW - (len*8))/2; SDL_SetTextureColorMod(font.texture, C_SIGNAL_TXT.r, C_SIGNAL_TXT.g, C_SIGNAL_TXT.b); font.Draw(r, fText, tx, screenH/2, false, false); SDL_SetTextureColorMod(font.texture, 100, 100, 100); font.Draw(r, "[X] Resume", screenW/2 - 40, screenH - 20, false, false); }
    else if (data.state == STATE_PAUSE) { 
        SDL_SetRenderDrawColor(r, 0, 0, 0, 150); SDL_Rect fs = {0,0,screenW,screenH}; SDL_RenderFillRect(r, &fs); 
        SDL_SetTextureColorMod(font.texture, 255, 255, 255); font.Draw(r, "- PAUSED -", screenW/2 - 40, screenH/2 - 50, false, false); 
        if (data.pauseSelection == 0) SDL_SetTextureColorMod(font.texture, 0, 255, 0); else SDL_SetTextureColorMod(font.texture, 150, 150, 150); font.Draw(r, "RESUME", screenW/2 - 24, screenH/2 - 25, false, false); 
        if (data.pauseSelection == 1) SDL_SetTextureColorMod(font.texture, 0, 255, 0); else SDL_SetTextureColorMod(font.texture, 150, 150, 150); font.Draw(r, "MAIN MENU", screenW/2 - 36, screenH/2 - 5, false, false); 
        Uint32 tick = SDL_GetTicks(); 
        if (data.saveFlashTimer > 0) SDL_SetTextureColorMod(font.texture, 0, 255, 255); else if ((tick / 500) % 2 == 0) SDL_SetTextureColorMod(font.texture, 150, 150, 150); else SDL_SetTextureColorMod(font.texture, 100, 100, 100); 
        font.Draw(r, "[SQUARE] SAVE (OS)", screenW/2 - 56, screenH/2 + 20, false, false); 
    }
    else if (data.state == STATE_GAMEOVER) { SDL_SetRenderDrawColor(r, 0, 0, 0, 150); SDL_Rect fs = {0,0,screenW,screenH}; SDL_RenderFillRect(r, &fs); SDL_SetTextureColorMod(font.texture, 255, 50, 50); font.Draw(r, "SIGNAL LOST.", screenW/2 - 48, screenH/2 - 10, false, false); font.Draw(r, "[START] REBOOT", screenW/2 - 56, screenH/2 + 20, false, false); }
    else if (data.state == STATE_ENDING) { 
        SDL_SetTextureColorMod(font.texture, C_TEXT.r, C_TEXT.g, C_TEXT.b); 
        if (data.translator.CountUnlocked() >= K_COUNT - 1) { font.Draw(r, "WE ARE AWAKE.", 190, 100, false, false); font.Draw(r, "THE WARDEN IS SILENT.", 160, 120, false, false); } 
        else { font.Draw(r, "THE CYCLE IS COMPLETE.", 160, 100, false, false); }
        if (((int)data.globalTimer/30)%2 == 0) font.Draw(r, "PRESS START", 190, 150, false, false); 
    }
    DBG.Draw(r, font, screenW, screenH); DBG.timeRender = DBG.EndTimer(); 
}

void GameEngine::Update(InputSystem& input, int screenW, int screenH, float dt, SDL_Renderer* r, FontSystem& font) {
    DBG.StartTimer(); float ts = dt * 60.0f;
    if (data.state != STATE_PAUSE && data.state != STATE_TUTORIAL) { data.globalTimer += ts; if (data.crashTimer > 0) data.crashTimer -= dt; }
    if (data.saveFlashTimer > 0) data.saveFlashTimer -= dt; 
    if (data.brushFlashTimer > 0) data.brushFlashTimer -= dt;
    if (input.Held(BTN_L) && input.Held(BTN_R) && input.Tapped(BTN_SELECT)) { data.debugMode = !data.debugMode; DBG.Toggle(); }
    data.frameTimer += dt; data.frameCount++; if (data.frameTimer >= 1.0f) { data.fps = data.frameCount / data.frameTimer; data.frameCount = 0; data.frameTimer = 0; }
    
    if (data.state != STATE_PAUSE && data.state != STATE_CODEX) for (int i=0; i<50; i++) { data.dust[i].x += data.dust[i].vx * ts; data.dust[i].y += data.dust[i].vy * ts; if (data.dust[i].x < 0) data.dust[i].x = screenW; else if (data.dust[i].x > screenW) data.dust[i].x = 0; if (data.dust[i].y < 0) data.dust[i].y = screenH; else if (data.dust[i].y > screenH) data.dust[i].y = 0; }
    bool trigMove = false; bool trigSelect = false; bool trigPing = false; float audioAnxiety = 0.0f; float audioWhisper = 0.0f; float audioSpeed = 0.0f;
    
    int currentMenuOptions = 1; 
    if (data.saveExists) currentMenuOptions++; 
    currentMenuOptions++; 
    
    if (data.state == STATE_MENU) {
        int loadIndex = data.saveExists ? 1 : -1;
        int exitIndex = data.saveExists ? 2 : 1;
        if (input.Tapped(BTN_CROSS)) {
            if (data.menuSelection == 0) { StartGame(); return; }
            if (data.saveExists && data.menuSelection == loadIndex) { PerformLoad(r, font); return; }
            if (data.menuSelection == exitIndex) exit(0);
        }
        if (input.Tapped(BTN_UP)) { data.menuSelection--; if (data.menuSelection < 0) data.menuSelection = currentMenuOptions - 1; trigMove = true; }
        if (input.Tapped(BTN_DOWN)) { data.menuSelection++; if (data.menuSelection >= currentMenuOptions) data.menuSelection = 0; trigMove = true; }
        if (input.Tapped(BTN_CROSS)) trigSelect = true; 
    }
    else if (data.state == STATE_CYCLE_END) {
        if (input.Tapped(BTN_UP) || input.Tapped(BTN_DOWN)) { data.menuSelection = !data.menuSelection; trigMove = true; }
        if (input.Tapped(BTN_CROSS)) {
            trigSelect = true;
            if (data.menuSelection == 0) { PerformSave(r, font); return; } 
            else { ResetSystem(); data.state = STATE_MENU; }
        }
    }
    
    switch (data.state) {
        case STATE_BOOT: data.bootTimer += dt; if (data.bootTimer > 0.2f) { data.bootStage++; data.bootTimer = 0; trigMove = true; } if (data.bootStage >= sysData.bootCount + 2) data.state = STATE_TITLE; break;
        case STATE_TITLE: if (input.Tapped(BTN_START)) { data.state = STATE_MENU; trigSelect = true; } break;
        case STATE_MENU: break;
        case STATE_TUTORIAL: if (input.Tapped(BTN_CROSS)) { data.tutorialPage++; trigSelect = true; if (data.tutorialPage > 1) { data.tutorialSeen = true; data.state = STATE_READING; } } break;
        case STATE_READING: if (input.Tapped(BTN_CROSS)) { data.currentLine++; trigMove = true; if (data.currentLine >= storyBook[data.currentChapter].lineCount) { if (!data.tutorialSeen) data.tutorialSeen = true; data.state = STATE_PLAYING; } } break;
        case STATE_FRAGMENT: if (input.Tapped(BTN_CROSS)) { 
            trigSelect = true; 
            if (data.collected >= storyBook[data.currentChapter].required_whispers) { 
                data.currentChapter++; 
                if (data.currentChapter >= TOTAL_CHAPTERS) {
                    data.state = STATE_ENDING; 
                } else { 
                    data.currentLine = 0; data.state = STATE_READING; 
                    for(int y=0; y<2; y++) for(int x=0; x<2; x++) if(data.mapChunks[y][x]) { SDL_DestroyTexture(data.mapChunks[y][x]); data.mapChunks[y][x] = NULL; } 
                    GenerateLevelData(data); 
                } 
            } else data.state = STATE_PLAYING; 
        } break;
        case STATE_PAUSE: if (input.Tapped(BTN_UP) || input.Tapped(BTN_DOWN)) { data.pauseSelection = !data.pauseSelection; trigMove = true; } if (input.Tapped(BTN_CROSS)) { trigSelect = true; if (data.pauseSelection == 0) { data.state = STATE_PLAYING; data.uiMessage = "SYSTEM RESUMED"; } else { for(int y=0; y<2; y++) for(int x=0; x<2; x++) if(data.mapChunks[y][x]) { SDL_DestroyTexture(data.mapChunks[y][x]); data.mapChunks[y][x] = NULL; } ResetSystem(); data.state = STATE_MENU; } } if (input.Tapped(BTN_SQUARE)) { PerformSave(r, font); return; } if (input.Tapped(BTN_START)) { data.state = STATE_PLAYING; trigSelect = true; } break;
        case STATE_CODEX: if (input.Tapped(BTN_TRIANGLE) || input.Tapped(BTN_START)) { data.state = STATE_PLAYING; trigSelect = true; } break; 

        case STATE_PLAYING: 
            if (input.Tapped(BTN_START)) { data.state = STATE_PAUSE; data.pauseSelection = 0; trigSelect = true; return; }
            if (input.Tapped(BTN_SQUARE)) { data.brushesActive = !data.brushesActive; trigMove = true; data.brushFlashTimer = 0.2f; }
            if (input.Tapped(BTN_TRIANGLE)) { data.state = STATE_CODEX; trigSelect = true; return; } 

            UpdatePhysics(data, input, dt);
            
            { 
                if (data.messageTimer > 0.0f) data.messageTimer -= dt;
                float currentGrime = 0.0f; float maxPossibleGrime = 0.0f;
                for(int y=0; y<data.levelH; y++) for(int x=0; x<data.levelW; x++) if (data.map[y][x].type == 0) { maxPossibleGrime += 1.0f; currentGrime += data.map[y][x].grime; }
                if (maxPossibleGrime > 0) data.mapIntegrity = 1.0f - (currentGrime / maxPossibleGrime); else data.mapIntegrity = 1.0f;
                
                bool isObserved = false; float minDroneDist = 999.0f; bool isInvestigatingCrash = false;
                for(int i=0; i<data.droneCount; i++) {
                    float dx = data.px - data.drones[i].x; float dy = data.py - data.drones[i].y;
                    float dsq = dx*dx + dy*dy; if(dsq < minDroneDist) minDroneDist = dsq;
                    if (data.drones[i].mode >= 2) isObserved = true; 
                    if (data.drones[i].mode == 1) isInvestigatingCrash = true;
                }
                if (data.crashTimer > 0) minDroneDist = 0.0f;
                audioAnxiety = (minDroneDist < 40.0f) ? (1.0f - (minDroneDist/40.0f)) : 0.0f;

                sprintf(data.integrityBuffer, "STATUS: RELEASED %.1f%%", data.mapIntegrity * 100.0f);
                if (data.messageTimer > 0.0f) { } else if (data.crashTimer > 0.0f || isInvestigatingCrash) { data.uiMessage = "CRASH: NOISE GENERATED"; } 
                else if (data.isDissociated) { data.uiMessage = "SIGNAL LOST: DISSOCIATION"; } 
                else if (isObserved) { data.uiMessage = "COMPLIANCE CHECK..."; } 
                else { if (data.mapIntegrity >= 0.99f) data.uiMessage = "STATUS: PURIFIED"; else data.uiMessage = data.integrityBuffer; }

                if (data.sfxMove) { trigMove = true; data.sfxMove = false; }
                if (data.sfxSelect) { trigSelect = true; data.sfxSelect = false; }
                if (data.sfxPing) { trigPing = true; data.sfxPing = false; }
                audioSpeed = data.currentSpeed;
                
                float nearestDistSq = 99999.0f; float nx_dir = 0, ny_dir = 0; bool whisperExists = false;
                int targetSignalX = -1; int targetSignalY = -1;
                for (int y=0; y<data.levelH; y++) for (int x=0; x<data.levelW; x++) { if (data.map[y][x].type == 2) { float dSq = (x-data.px)*(x-data.px) + (y-data.py)*(y-data.py); if (dSq < nearestDistSq) { nearestDistSq = dSq; nx_dir = x - data.px; ny_dir = y - data.py; whisperExists = true; targetSignalX = x; targetSignalY = y; } } }
                
                bool showSignal = false;
                if (whisperExists) {
                    if (nearestDistSq < 2.5f) showSignal = true;
                    float dist = sqrt(nearestDistSq); audioWhisper = (dist < 8.0f) ? 1.0f - (dist / 8.0f) : 0.0f;
                    if (abs(nx_dir) > abs(ny_dir)) data.compassDir = (nx_dir > 0) ? "E >>" : "<< W"; else data.compassDir = (ny_dir > 0) ? "\\/ S" : "/\\ N";
                    if (showSignal) {
                        if (input.Held(BTN_CROSS)) {
                            data.messageTimer = 0.1f;
                            data.listenProgress += 0.015f * ts;
                            if (data.listenProgress >= 1.0f) { 
                                if (targetSignalX != -1) data.map[targetSignalY][targetSignalX].type = 0; 
                                data.collected++; 
                                data.capacitance = std::min(data.capacitance+25.0f, 100.0f); 
                                data.listenProgress = 0; trigSelect = true; 
                                if (data.collected-1 < storyBook[data.currentChapter].fragmentCount && storyBook[data.currentChapter].fragments[data.collected-1] != nullptr) 
                                    data.currentFragmentText = storyBook[data.currentChapter].fragments[data.collected-1]; 
                                else data.currentFragmentText = "SIGNAL DECODED."; 
                                data.state = STATE_FRAGMENT; 
                            }
                        } else { if (data.listenProgress>0) data.listenProgress-=0.08f*ts; }
                    }
                } else { data.compassDir = "--"; audioWhisper = 0.0f; }
                float targetAnim = showSignal ? 1.0f : 0.0f; data.signalBarAnim += (targetAnim - data.signalBarAnim) * 0.15f * ts;
            } 
            break;
        case STATE_GAMEOVER: if (input.Tapped(BTN_START)) { for(int y=0; y<2; y++) for(int x=0; x<2; x++) if(data.mapChunks[y][x]) { SDL_DestroyTexture(data.mapChunks[y][x]); data.mapChunks[y][x] = NULL; } ResetSystem(); data.state = STATE_MENU; trigSelect = true; } break;
        case STATE_ENDING: if (input.Tapped(BTN_START)) { data.state = STATE_CYCLE_END; data.menuSelection = 0; trigSelect = true; } break;
    }
    if (data.audio->deviceId != 0) data.audio->UpdateState(audioSpeed, audioAnxiety, audioWhisper, trigMove, trigSelect, trigPing);
    DBG.Update(dt); DBG.timeUpdate = DBG.EndTimer(); 
}