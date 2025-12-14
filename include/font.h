#ifndef FONT_H
#define FONT_H
#include <SDL2/SDL.h>

struct FontSystem {
    SDL_Texture* texture;
    SDL_Surface* surface; 
    int charWidth;
    int charHeight;

    bool Load(SDL_Renderer* renderer);
    // Scale param removed, shake param added
    void Draw(SDL_Renderer* renderer, const char* text, int x, int y, bool isAlien = false, bool shake = false);
    void Cleanup();
};
#endif