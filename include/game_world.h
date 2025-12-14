#ifndef GAME_WORLD_H
#define GAME_WORLD_H

#include "game_types.h"

// Helper to find a safe floor tile near (x, y)
void FindSafeSpawn(const GameData& d, float& x, float& y);

// Generates the map, items, and enemies
void GenerateLevelData(GameData& d);

// Helper to find the closest drone ID
int FindNearestDrone(const GameData& d);

#endif