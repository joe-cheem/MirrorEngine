#ifndef GAME_H
#define GAME_H

#include <SDL2/SDL.h>
#include "game_types.h"
#include "audio.h"
#include "font.h"
#include "input.h"
#include "dictionary.h"

struct GameEngine {
    GameData data;

    void Init(AudioEngine* a);
    void Cleanup();
    void ResetSystem();
    void StartGame();
    void PerformSave(SDL_Renderer* r, FontSystem& font);
    void PerformLoad(SDL_Renderer* r, FontSystem& font);
    void Draw(SDL_Renderer* r, FontSystem& font, int screenW, int screenH);
    void Update(InputSystem& input, int screenW, int screenH, float dt, SDL_Renderer* r, FontSystem& font);
};

#endif