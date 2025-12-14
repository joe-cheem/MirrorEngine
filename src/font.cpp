#include "font.h"
#include "font_asset.h" 
#include <cstdlib>

static const unsigned char ALIEN_MAP[26] = {
    0xE0, 0xE1, 0xAA, 0xEB, 0xEF, 0x9F, 0xE2, 0xF0, 
    0xE9, 0xF4, 0xFB, 0xAC, 0xE6, 0xEE, 0xE3, 0xF2, 
    0xE8, 0xA9, 0xE4, 0xE7, 0xF3, 0xF7, 0xEA, 0x9D, 
    0x9C, 0x9B
};

bool FontSystem::Load(SDL_Renderer* renderer) {
    SDL_RWops* rw = SDL_RWFromConstMem(font_bmp, font_bmp_len);
    surface = SDL_LoadBMP_RW(rw, 1);
    if (!surface) return false;

    SDL_SetColorKey(surface, SDL_TRUE, SDL_MapRGB(surface->format, 255, 0, 255));
    
    texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND); 

    int w = surface->w;
    charWidth = w / 16;
    charHeight = charWidth; 
    return (texture != NULL);
}

void FontSystem::Draw(SDL_Renderer* renderer, const char* text, int x, int y, bool isAlien, bool shake) {
    if (!texture || !text) return;
    
    SDL_Rect srcRect = {0, 0, charWidth, charHeight};
    // Force 1.0 scale logic (8x8)
    SDL_Rect destRect = {x, y, charWidth, charHeight};
    int startX = x;
    
    for (int i = 0; text[i] != '\0'; i++) {
        unsigned char c = (unsigned char)text[i]; 
        if (c == '\n') { destRect.y += charHeight; x = startX; destRect.x = x; continue; }
        
        unsigned char renderChar = c;
        if (isAlien) {
            if (c >= 'A' && c <= 'Z') renderChar = ALIEN_MAP[c - 'A'];
        }

        srcRect.x = (renderChar % 16) * charWidth;
        srcRect.y = (renderChar / 16) * charHeight;
        
        destRect.x = x;
        
        // Shake logic is now separate from Alien logic
        if (shake) {
            destRect.x += (rand() % 3) - 1; 
            destRect.y += (rand() % 3) - 1;
        }

        SDL_RenderCopy(renderer, texture, &srcRect, &destRect);
        
        // Reset position after shake for next character calculation
        if (shake) { destRect.x = x; destRect.y = y; }
        
        x += charWidth; 
    }
}

void FontSystem::Cleanup() { 
    if (texture) SDL_DestroyTexture(texture);
    if (surface) SDL_FreeSurface(surface);
}