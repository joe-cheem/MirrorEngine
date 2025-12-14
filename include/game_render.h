#ifndef GAME_RENDER_H
#define GAME_RENDER_H

#include <SDL2/SDL.h>
#include "game_types.h"
#include "font.h"

// Visual Constants
extern const int ENTITY_VISUAL_PX;
extern const int ENTITY_HALF_PX;

// Initializes the render system assets
void InitRenderSystem();

// Draws a 16x16 sprite rotated around its center
void DrawRotatedSprite(SDL_Renderer* r, int centerX, int centerY, float angle);

// Draws the tilemap, walls, items, and entities
void DrawWorld(SDL_Renderer* r, GameData& d, FontSystem& font, int screenW, int screenH);

// Draws the HUD (Speed, Battery, Messages)
void DrawUI(SDL_Renderer* r, GameData& d, FontSystem& font, int screenW, int screenH);

// Draws the Tutorial Overlay
void DrawTutorial(SDL_Renderer* r, GameData& d, FontSystem& font, int screenW, int screenH);

// Draws the Codex Menu Overlay
void DrawCodex(SDL_Renderer* r, GameData& d, FontSystem& font, int screenW, int screenH); // <-- ADD THIS

// Bakes the static walls into a single texture for performance
void BakeStaticMap(SDL_Renderer* r, GameData& d, FontSystem& font);

#endif