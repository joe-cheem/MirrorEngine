#include "game_render.h"
#include "player_asset.h"
#include "debug.h" 
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include "story.h" 
#include <cstring>
#include <vector>

const int ENTITY_VISUAL_PX = 16;
const int ENTITY_HALF_PX = 8;

void InitRenderSystem() { }

void DrawRotatedSprite(SDL_Renderer* r, int centerX, int centerY, float angle) {
    float c = cos(angle); float s = sin(angle); int index = 0;
    for (int y = 0; y < ENTITY_VISUAL_PX; y++) {
        for (int x = 0; x < ENTITY_VISUAL_PX; x++) {
            unsigned char red = player_sprite[index++]; unsigned char green = player_sprite[index++]; unsigned char blue = player_sprite[index++]; unsigned char alpha = player_sprite[index++];
            if (alpha > 10) {
                float ox = x - 7.5f; float oy = y - 7.5f;
                float rx = ox * c - oy * s; float ry = ox * s + oy * c;
                SDL_SetRenderDrawColor(r, red, green, blue, alpha);
                SDL_RenderDrawPoint(r, centerX + (int)rx, centerY + (int)ry);
            }
        }
    }
}

void DrawSentence(SDL_Renderer* r, FontSystem& font, TranslationSystem& trans, const char* text, int x, int y) {
    char buffer[64];
    strncpy(buffer, text, 63);
    buffer[63] = '\0';
    char* token = strtok(buffer, " ");
    int cx = x;
    while (token != nullptr) {
        bool isAlien = false;
        const char* wordToDraw = trans.Resolve(token, isAlien);
        if (isAlien) SDL_SetTextureColorMod(font.texture, 255, 50, 50); else SDL_SetTextureColorMod(font.texture, 255, 255, 255);       
        if (!isAlien && (strcmp(token, "RELEASED") == 0 || strcmp(token, "PURIFIED") == 0)) SDL_SetTextureColorMod(font.texture, 0, 255, 255);
        font.Draw(r, wordToDraw, cx, y, isAlien, false);
        int len = 0; const char* w = wordToDraw; while(*w) { len++; w++; }
        cx += (len * 8) + 8; 
        token = strtok(nullptr, " ");
    }
}

struct SparkleRef { int id; float life; };

// STACKING NOTIFICATIONS
void DrawNotifications(SDL_Renderer* r, GameData& d, FontSystem& font, int screenW, int screenH) {
    if (d.signalBarAnim > 0.01f) {
        int barH = 16; int yPos = (int)(d.signalBarAnim * barH) - barH; 
        SDL_Rect tab = { screenW / 2 - 40, yPos, 80, barH };
        SDL_SetRenderDrawColor(r, 0, 20, 40, 240); SDL_RenderFillRect(r, &tab);
        SDL_SetRenderDrawColor(r, 0, 150, 200, 200); SDL_RenderDrawRect(r, &tab);
        SDL_SetTextureColorMod(font.texture, 255, 255, 255);
        int contentY = yPos + 4;
        if (d.listenProgress > 0.01f) {
            SDL_Rect progBg = { screenW / 2 - 30, contentY + 2, 60, 4 };
            SDL_Rect progFill = { screenW / 2 - 30, contentY + 2, (int)(60.0f * d.listenProgress), 4 };
            SDL_SetRenderDrawColor(r, 0, 0, 0, 255); SDL_RenderFillRect(r, &progBg);
            SDL_SetRenderDrawColor(r, 0, 255, 255, 255); SDL_RenderFillRect(r, &progFill);
        } else { font.Draw(r, "HOLD [X]", screenW / 2 - 32, contentY, false, false); }
    }
    
    // Gather active text sparkles
    std::vector<SparkleRef> activeText;
    for(int i=0; i<20; i++) {
        if (d.sparkles[i].active && d.sparkles[i].text) {
            activeText.push_back({i, d.sparkles[i].life});
        }
    }
    
    // Sort by Age (Life ASCENDING: Oldest first)
    // Low life = near death = oldest
    // High life = just spawned = newest
    std::sort(activeText.begin(), activeText.end(), [](const SparkleRef& a, const SparkleRef& b) {
        return a.life < b.life; 
    });

    // We want to show the NEWEST 3.
    // If array is [Old, Med, New, Newest], we want the last 3.
    int count = activeText.size();
    int startIdx = (count > 3) ? (count - 3) : 0;
    
    int yOffset = 0;
    // Iterate from oldest to newest in the window
    for(int i = startIdx; i < count; i++) {
        int idx = activeText[i].id;
        int alpha = (int)(d.sparkles[idx].life * 255.0f); if (alpha > 255) alpha = 255; if (alpha < 0) alpha = 0;
        
        // Calculate stack position (0=Bottom, 1=Middle, 2=Top)
        int stackPos = i - startIdx; 
        int yPos = screenH - 36 - (stackPos * 16); 

        SDL_SetTextureAlphaMod(font.texture, alpha);
        SDL_SetTextureColorMod(font.texture, 0, 255, 255);
        font.Draw(r, d.sparkles[idx].text, 10, yPos, false, false);
        SDL_SetTextureAlphaMod(font.texture, 255); 
    }
}

void DrawWorld(SDL_Renderer* r, GameData& d, FontSystem& font, int screenW, int screenH) {
    int ox = (screenW/2) - (int)(d.px * TILE_SIZE); int oy = (screenH/2) - (int)(d.py * TILE_SIZE);
    int startX = (int)d.px - (screenW/TILE_SIZE/2) - 2; int startY = (int)d.py - (screenH/TILE_SIZE/2) - 2;
    int endX = startX + (screenW/TILE_SIZE) + 4; int endY = startY + (screenH/TILE_SIZE) + 4;
    
    if (startX < 0) startX = 0; if (startY < 0) startY = 0; if (endX > d.levelW) endX = d.levelW; if (endY > d.levelH) endY = d.levelH;

    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    DBG.drawCalls = 0; DBG.visibleTiles = 0; DBG.batchedWalls = 0; DBG.visibleDrones = 0;

    // 1. FLOOR (Dynamic grime requires individual tiles)
    for(int y=startY; y<endY; y++) {
        for(int x=startX; x<endX; x++) {
            DBG.visibleTiles++;
            if (d.map[y][x].grime < 0.99f) {
                DBG.drawCalls++;
                float cf = 1.0f - d.map[y][x].grime;
                Uint8 rv = C_FLOOR_CLEAN.r + (Uint8)(cf * 100); Uint8 gv = C_FLOOR_CLEAN.g + (Uint8)(cf * 100); Uint8 bv = C_FLOOR_CLEAN.b + (Uint8)(cf * 155); 
                if (cf > 0.9f && ((x*y) + (int)d.globalTimer)%67 == 0) { rv=255; gv=255; bv=255; }
                SDL_SetRenderDrawColor(r, rv, gv, bv, (Uint8)(cf*255));
                SDL_Rect tr = {ox + x*TILE_SIZE, oy + y*TILE_SIZE, TILE_SIZE, TILE_SIZE}; 
                SDL_RenderFillRect(r, &tr);
            }
        }
    }
    
    // 2. WALLS (Chunked Textures)
    int chunkSizeTiles = 64;
    for(int cy=0; cy<2; cy++) {
        for(int cx=0; cx<2; cx++) {
            if (d.mapChunks[cy][cx]) {
                int chunkX_px = cx * chunkSizeTiles * TILE_SIZE; int chunkY_px = cy * chunkSizeTiles * TILE_SIZE;
                int screenX = ox + chunkX_px; int screenY = oy + chunkY_px;
                int chunkW_px = chunkSizeTiles * TILE_SIZE; int chunkH_px = chunkSizeTiles * TILE_SIZE;
                
                if (screenX + chunkW_px > 0 && screenX < screenW && screenY + chunkH_px > 0 && screenY < screenH) {
                    SDL_Rect dst = { screenX, screenY, chunkW_px, chunkH_px };
                    SDL_RenderCopy(r, d.mapChunks[cy][cx], NULL, &dst);
                    DBG.drawCalls++;
                }
            }
        }
    }

    // 3. ITEMS
    SDL_SetTextureColorMod(font.texture, 255, 255, 255);
    for(int y=startY; y<endY; y++) for(int x=startX; x<endX; x++) {
        if (d.map[y][x].type == 2) { 
            SDL_SetTextureColorMod(font.texture, C_WHISPER.r, C_WHISPER.g, C_WHISPER.b); 
            font.Draw(r, "?", ox + x*TILE_SIZE, oy + y*TILE_SIZE + (int)(sin(d.globalTimer*0.1)*1.5f), false, false); 
        }
        else if (d.map[y][x].type == 3) { 
            SDL_SetTextureColorMod(font.texture, 0, 255, 255); 
            font.Draw(r, "&", ox + x*TILE_SIZE, oy + y*TILE_SIZE + (int)(sin(d.globalTimer*0.2)*2.0f), false, false); 
        }
    }
    
    // 4. DRONES
    for (int i=0; i<d.droneCount; i++) {
        Entity &s = d.drones[i];
        if (s.x < startX-2 || s.x > endX+2 || s.y < startY-2 || s.y > endY+2) continue; 
        DBG.visibleDrones++;
        int dx = ox + (int)(s.x*TILE_SIZE); int dy = oy + (int)(s.y*TILE_SIZE);
        if (s.mode == 3) { SDL_SetTextureColorMod(font.texture, C_DRONE_ALERT.r, C_DRONE_ALERT.g, C_DRONE_ALERT.b); font.Draw(r, "O", dx+(rand()%2), dy+(rand()%2), false, false); } 
        else if (s.mode == 1) { SDL_SetTextureColorMod(font.texture, 255, 165, 0); font.Draw(r, "~", dx, dy, false, false); }
        else if (s.mode == 2) { SDL_SetTextureColorMod(font.texture, 255, 255, 0); font.Draw(r, "o", dx, dy, false, false); } 
        else { SDL_SetTextureColorMod(font.texture, C_DRONE_IDLE.r, C_DRONE_IDLE.g, C_DRONE_IDLE.b); font.Draw(r, "v", dx, dy, false, false); }
    }
    
    // 5. PLAYER
    int pBaseX = ox + (int)(d.px*TILE_SIZE);
    int pBaseY = oy + (int)(d.py*TILE_SIZE);
    if (d.crashTimer > 0.0f) { pBaseX += (rand() % 4) - 2; pBaseY += (rand() % 4) - 2; }
    DrawRotatedSprite(r, pBaseX, pBaseY, d.playerAngle);

    // 6. SPARKLES
    SDL_SetRenderDrawColor(r, 0, 255, 255, 255);
    for(int i=0; i<20; i++) {
        if(d.sparkles[i].active && !d.sparkles[i].text) {
            int sx = ox + (int)(d.sparkles[i].x * TILE_SIZE);
            int sy = oy + (int)(d.sparkles[i].y * TILE_SIZE);
            SDL_SetRenderDrawColor(r, 0, 255, 255, 255);
            SDL_RenderDrawPoint(r, sx, sy);
            SDL_RenderDrawPoint(r, sx-1, sy); SDL_RenderDrawPoint(r, sx+1, sy);
            SDL_RenderDrawPoint(r, sx, sy-1); SDL_RenderDrawPoint(r, sx, sy+1);
        }
    }
    SDL_SetTextureColorMod(font.texture, 255, 255, 255);
}

void DrawUI(SDL_Renderer* r, GameData& d, FontSystem& font, int screenW, int screenH) {
    const int FONT_W = 8;
    SDL_Rect uiBar = {0, screenH - 24, screenW, 24};
    SDL_SetRenderDrawColor(r, C_HUD_BG.r, C_HUD_BG.g, C_HUD_BG.b, C_HUD_BG.a);
    SDL_RenderFillRect(r, &uiBar);
    
    int shakeX = 0; int shakeY = 0;
    if (d.crashTimer > 0.0f) { shakeX = (rand() % 4) - 2; shakeY = (rand() % 4) - 2; }
    DrawSentence(r, font, d.translator, d.uiMessage, 10 + shakeX, screenH - 18 + shakeY);

    int unitX = screenW - 60; int statsY = screenH - 42;
    bool unitAlien = false; const char* unitText = d.translator.Resolve("KM/H", unitAlien);
    if (unitAlien) SDL_SetTextureColorMod(font.texture, 255, 50, 50); else SDL_SetTextureColorMod(font.texture, 200, 200, 200); 
    font.Draw(r, unitText, unitX, statsY, unitAlien, false);
    
    char speedBuf[32]; sprintf(speedBuf, "%.1f", d.currentSpeed * 25.0f);
    int speedLen = 0; while(speedBuf[speedLen]) speedLen++;
    int speedX = unitX - (speedLen * FONT_W) - 8;
    if (d.currentState == 1) SDL_SetTextureColorMod(font.texture, 255, 100, 100); else if (d.currentState == -1) SDL_SetTextureColorMod(font.texture, 100, 100, 255); else SDL_SetTextureColorMod(font.texture, 200, 200, 200);
    font.Draw(r, speedBuf, speedX, statsY, false, false);
    
    if (d.currentState != 0) {
        bool modeAlien = false;
        const char* modeText = (d.currentState == 1) ? d.translator.Resolve("VELOCITY", modeAlien) : d.translator.Resolve("ANCHORING", modeAlien);
        int mLen = 0; while(modeText[mLen]) mLen++;
        int modeX = speedX - (mLen * FONT_W) - 16;
        if (d.currentState == 1) SDL_SetTextureColorMod(font.texture, 255, 100, 100); else SDL_SetTextureColorMod(font.texture, 100, 100, 255);
        font.Draw(r, modeText, modeX, statsY, modeAlien, false);
    }

    if (d.compassDir && d.compassDir[0] != '\0') { SDL_SetTextureColorMod(font.texture, C_WHISPER.r, C_WHISPER.g, C_WHISPER.b); font.Draw(r, d.compassDir, screenW - 40, screenH - 18, false, false); }

    int brushX = screenW - 190; int brushY = screenH - 18;
    bool brushWordAlien = false; bool statusWordAlien = false;
    const char* txtBrush = d.translator.Resolve("BRUSH", brushWordAlien);
    const char* txtStatus = d.translator.Resolve(d.brushesActive ? "ENGAGED" : "RETRACTED", statusWordAlien);
    int brushLabelLen = 0; while(txtBrush[brushLabelLen]) brushLabelLen++;
    int statusX = brushX + (brushLabelLen * FONT_W) + 8;

    if (brushWordAlien) SDL_SetTextureColorMod(font.texture, 255, 50, 50); else SDL_SetTextureColorMod(font.texture, 150, 150, 150); 
    font.Draw(r, txtBrush, brushX, brushY, brushWordAlien, false);
    
    if (d.brushesActive) { if (d.brushFlashTimer > 0) SDL_SetTextureColorMod(font.texture, 255, 255, 255); else if (statusWordAlien) SDL_SetTextureColorMod(font.texture, 255, 50, 50); else SDL_SetTextureColorMod(font.texture, 0, 255, 255); } 
    else { if (d.brushFlashTimer > 0) SDL_SetTextureColorMod(font.texture, 255, 255, 255); else if (statusWordAlien) SDL_SetTextureColorMod(font.texture, 100, 0, 0); else SDL_SetTextureColorMod(font.texture, 100, 100, 100); }
    font.Draw(r, txtStatus, statusX, brushY, statusWordAlien, false);

    bool capAlien = false; const char* capText = d.translator.Resolve("CAP:", capAlien);
    if (capAlien) SDL_SetTextureColorMod(font.texture, 255, 50, 50); else SDL_SetTextureColorMod(font.texture, 200, 200, 200);
    font.Draw(r, capText, 10, 10, capAlien, false);

    SDL_Rect capBar = { 40, 10, (int)d.capacitance, 6 };
    if (d.mapIntegrity > 0.99f) SDL_SetRenderDrawColor(r, C_PURIFIED.r, C_PURIFIED.g, C_PURIFIED.b, 255);
    else if (d.capacitance > 30) SDL_SetRenderDrawColor(r, C_BAR_FULL.r, C_BAR_FULL.g, C_BAR_FULL.b, 255); 
    else SDL_SetRenderDrawColor(r, C_BAR_LOW.r, C_BAR_LOW.g, C_BAR_LOW.b, 255);
    SDL_RenderFillRect(r, &capBar);

    DrawNotifications(r, d, font, screenW, screenH);
}

void DrawTutorial(SDL_Renderer* r, GameData& d, FontSystem& font, int screenW, int screenH) {
    SDL_SetRenderDrawColor(r, 0, 0, 0, 230); SDL_Rect fs = {0,0,screenW,screenH}; SDL_RenderFillRect(r, &fs);
    SDL_SetTextureColorMod(font.texture, C_WHISPER.r, C_WHISPER.g, C_WHISPER.b); font.Draw(r, "SYSTEM MANUAL", screenW/2 - 56, 40, false, false);
    SDL_SetTextureColorMod(font.texture, 200, 200, 200);
    const char** linesToDraw = (const char**)((d.tutorialPage == 0) ? sysData.tutorialPage1 : sysData.tutorialPage2);
    int y = 80;
    for(int i = 0; linesToDraw[i] != nullptr; i++) { font.Draw(r, linesToDraw[i], 40, y + (i * 20), false, false); }
    SDL_SetTextureColorMod(font.texture, 100, 100, 100); font.Draw(r, "[X] Next", screenW/2 - 32, screenH - 30, false, false);
}

void DrawCodex(SDL_Renderer* r, GameData& d, FontSystem& font, int screenW, int screenH) {
    SDL_SetRenderDrawColor(r, 0, 0, 0, 240); SDL_Rect fs = {0,0,screenW,screenH}; SDL_RenderFillRect(r, &fs);
    SDL_SetTextureColorMod(font.texture, C_WHISPER.r, C_WHISPER.g, C_WHISPER.b); 
    font.Draw(r, "- DICTIONARY DATABASE -", screenW/2 - 80, 20, false, false);
    int startY = 50; int col1X = 40; int col2X = screenW/2 + 20; int columnWidth = 120; 
    for(int i=1; i<K_COUNT; i++) {
        int row = (i-1) % 11; int col = (i-1) / 11; int x = (col == 0) ? col1X : col2X; int y = startY + (row * 16);
        bool unlocked = d.translator.unlocked[i];
        const char* alien = "???"; const char* english = "---";
        for(int j=0; dictionary[j].english != nullptr; j++) { if (dictionary[j].key == i) { alien = dictionary[j].reixann; english = dictionary[j].english; break; } }
        if (unlocked) { SDL_SetTextureColorMod(font.texture, 200, 200, 200); font.Draw(r, alien, x, y, true, false); font.Draw(r, english, x + columnWidth, y, false, false); } 
        else { SDL_SetTextureColorMod(font.texture, 255, 50, 50); font.Draw(r, alien, x, y, true, true); SDL_SetTextureColorMod(font.texture, 100, 100, 100); font.Draw(r, "---", x + columnWidth, y, false, false); }
    }
    SDL_SetTextureColorMod(font.texture, 100, 100, 100); font.Draw(r, "[TRIANGLE] Close", screenW/2 - 50, screenH - 25, false, false);
}

void BakeStaticMap(SDL_Renderer* r, GameData& d, FontSystem& font) {
    if (!font.surface) return;
    for(int y=0; y<2; y++) for(int x=0; x<2; x++) if (d.mapChunks[y][x]) { SDL_DestroyTexture(d.mapChunks[y][x]); d.mapChunks[y][x] = NULL; }
    int chunkSizeTiles = 64; int chunkSizePx = chunkSizeTiles * TILE_SIZE;
    #if SDL_BYTEORDER == SDL_BIG_ENDIAN
        Uint32 rmask = 0xff000000; Uint32 gmask = 0x00ff0000; Uint32 bmask = 0x0000ff00; Uint32 amask = 0x000000ff;
    #else
        Uint32 rmask = 0x000000ff; Uint32 gmask = 0x0000ff00; Uint32 bmask = 0x00ff0000; Uint32 amask = 0xff000000;
    #endif
    SDL_Rect srcRect = { 3 * font.charWidth, 2 * font.charHeight, font.charWidth, font.charHeight };
    SDL_Rect dstRect = { 0, 0, TILE_SIZE, TILE_SIZE };
    for(int cy=0; cy<2; cy++) {
        for(int cx=0; cx<2; cx++) {
            if (cx * chunkSizeTiles < d.levelW && cy * chunkSizeTiles < d.levelH) {
                SDL_Surface* mapSurf = SDL_CreateRGBSurface(0, chunkSizePx, chunkSizePx, 32, rmask, gmask, bmask, amask);
                int startTx = cx * chunkSizeTiles; int startTy = cy * chunkSizeTiles;
                int endTx = startTx + chunkSizeTiles; if (endTx > d.levelW) endTx = d.levelW;
                int endTy = startTy + chunkSizeTiles; if (endTy > d.levelH) endTy = d.levelH;
                bool hasContent = false;
                for(int y=startTy; y<endTy; y++) {
                    for(int x=startTx; x<endTx; x++) {
                        if (d.map[y][x].type == 1) {
                            dstRect.x = (x - startTx) * TILE_SIZE; dstRect.y = (y - startTy) * TILE_SIZE;
                            SDL_BlitSurface(font.surface, &srcRect, mapSurf, &dstRect); hasContent = true;
                        }
                    }
                }
                if (hasContent) { d.mapChunks[cy][cx] = SDL_CreateTextureFromSurface(r, mapSurf); SDL_SetTextureBlendMode(d.mapChunks[cy][cx], SDL_BLENDMODE_BLEND); SDL_SetTextureColorMod(d.mapChunks[cy][cx], 80, 80, 100); }
                SDL_FreeSurface(mapSurf);
            }
        }
    }
}