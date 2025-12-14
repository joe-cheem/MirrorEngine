#include "input.h"
#include <cmath>
#include <cstdlib> // for abs, exit

void InputSystem::Init() {
    SDL_InitSubSystem(SDL_INIT_JOYSTICK);
    joystick = (SDL_NumJoysticks() > 0) ? SDL_JoystickOpen(0) : NULL;
    for(int i=0; i<BTN_COUNT; i++) { current[i] = false; previous[i] = false; }
    analogX = 0; analogY = 0;
}

void InputSystem::Update() {
    for(int i=0; i<BTN_COUNT; i++) previous[i] = current[i];
    for(int i=0; i<BTN_COUNT; i++) current[i] = false;
    analogX = 0; analogY = 0;

    SDL_Event event;
    while (SDL_PollEvent(&event)) { if (event.type == SDL_QUIT) exit(0); }

    // --- KEYBOARD INPUT (PC TESTING) ---
    const Uint8* keys = SDL_GetKeyboardState(NULL);
    
    if (keys[SDL_SCANCODE_UP]) { current[BTN_UP] = true; analogY = -1.0f; }
    if (keys[SDL_SCANCODE_DOWN]) { current[BTN_DOWN] = true; analogY = 1.0f; }
    if (keys[SDL_SCANCODE_LEFT]) { current[BTN_LEFT] = true; analogX = -1.0f; }
    if (keys[SDL_SCANCODE_RIGHT]) { current[BTN_RIGHT] = true; analogX = 1.0f; }
    
    if (keys[SDL_SCANCODE_Z] || keys[SDL_SCANCODE_SPACE]) current[BTN_CROSS] = true; 
    if (keys[SDL_SCANCODE_X]) current[BTN_CIRCLE] = true; 
    
    if (keys[SDL_SCANCODE_A]) current[BTN_SQUARE] = true; 
    if (keys[SDL_SCANCODE_S]) current[BTN_TRIANGLE] = true;
    
    if (keys[SDL_SCANCODE_RETURN] || keys[SDL_SCANCODE_ESCAPE]) current[BTN_START] = true;
    if (keys[SDL_SCANCODE_BACKSPACE]) current[BTN_SELECT] = true;
    
    if (keys[SDL_SCANCODE_LCTRL]) current[BTN_L] = true; 
    if (keys[SDL_SCANCODE_LSHIFT]) current[BTN_R] = true; 

    // --- PSP JOYSTICK MAP ---
    if (joystick) {
        SDL_JoystickUpdate();
        if (SDL_JoystickGetButton(joystick, 2)) current[BTN_CROSS] = true;
        if (SDL_JoystickGetButton(joystick, 1)) current[BTN_CIRCLE] = true;
        if (SDL_JoystickGetButton(joystick, 3)) current[BTN_SQUARE] = true;
        if (SDL_JoystickGetButton(joystick, 0)) current[BTN_TRIANGLE] = true;
        if (SDL_JoystickGetButton(joystick, 11)) current[BTN_START] = true;
        if (SDL_JoystickGetButton(joystick, 10)) current[BTN_SELECT] = true;
        if (SDL_JoystickGetButton(joystick, 4)) current[BTN_L] = true;
        if (SDL_JoystickGetButton(joystick, 5)) current[BTN_R] = true;
        
        if (SDL_JoystickGetButton(joystick, 8)) { current[BTN_UP] = true; analogY = -1.0f; }
        if (SDL_JoystickGetButton(joystick, 6)) { current[BTN_DOWN] = true; analogY = 1.0f; }
        if (SDL_JoystickGetButton(joystick, 7)) { current[BTN_LEFT] = true; analogX = -1.0f; }
        if (SDL_JoystickGetButton(joystick, 9)) { current[BTN_RIGHT] = true; analogX = 1.0f; }

        if (analogX == 0 && analogY == 0) {
            int rawX = SDL_JoystickGetAxis(joystick, 0);
            int rawY = SDL_JoystickGetAxis(joystick, 1);
            if (abs(rawX) < 8000) rawX = 0;
            if (abs(rawY) < 8000) rawY = 0;
            if (rawX != 0 || rawY != 0) {
                analogX = rawX / 32767.0f;
                analogY = rawY / 32767.0f;
            }
        }
    }
}

bool InputSystem::Tapped(Button b) { return (current[b] && !previous[b]); }
bool InputSystem::Held(Button b) { return current[b]; }