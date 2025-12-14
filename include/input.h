#ifndef INPUT_H
#define INPUT_H

#include <SDL2/SDL.h>

enum Button {
    BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT,
    BTN_CROSS, BTN_CIRCLE, BTN_SQUARE, BTN_TRIANGLE,
    BTN_START, BTN_SELECT,
    BTN_L, BTN_R,
    BTN_COUNT
};

struct InputSystem {
    bool current[BTN_COUNT];
    bool previous[BTN_COUNT];
    float analogX, analogY;
    SDL_Joystick* joystick;

    void Init();
    void Update();
    bool Tapped(Button b);
    bool Held(Button b);
};

#endif