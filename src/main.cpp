#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "input.h"
#include "font.h"
#include "audio.h"
#include "game.h"
#include "debug.h" 

volatile bool g_Running = true;

#ifdef __PSP__
#include <pspkernel.h>
#include <pspdebug.h>
#include <psppower.h> 

// CRITICAL FIX 1: Increase Stack Size (Safe Practice)
PSP_MAIN_THREAD_STACK_SIZE_KB(2048);

// CRITICAL FIX 2: Callback Handler Thread (Allows OS to cleanly communicate with our program)
int exit_callback(int arg1, int arg2, void *common) {
    g_Running = false;
    return 0;
}

int CallbackThread(SceSize args, void *argp) {
    int cbid = sceKernelCreateCallback("Exit Callback", exit_callback, NULL);
    sceKernelRegisterExitCallback(cbid);
    // CRITICAL: This thread must sleep/wait for a system event,
    // otherwise the main CPU is busy-waiting.
    sceKernelSleepThreadCB(); 
    return 0;
}

int SetupCallbacks() {
    int thid = sceKernelCreateThread("update_thread", CallbackThread, 0x11, 0xFA0, 0, 0);
    if (thid >= 0) sceKernelStartThread(thid, 0, 0);
    return thid;
}
#endif

const int PSP_W = 480;
const int PSP_H = 272;

#ifdef __PSP__
extern "C" int SDL_main(int argc, char* argv[]) {
    // CRITICAL FIX 3: Ensure callbacks are set up immediately on PSP startup
    SetupCallbacks(); 
    scePowerSetClockFrequency(333, 333, 166);
#else
int main(int argc, char* argv[]) {
#endif

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_AUDIO) < 0) {
        return -1;
    }
    
    // ... (rest of main.cpp unchanged) ...
    
    SDL_Window* window = NULL;
    SDL_Renderer* renderer = NULL;

    #ifdef __PSP__
        window = SDL_CreateWindow("The Reminder", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, PSP_W, PSP_H, SDL_WINDOW_SHOWN);
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
        if (!renderer) {
            renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
        }
    #else
        window = SDL_CreateWindow("The Reminder", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, PSP_W * 2, PSP_H * 2, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
        if (!renderer) {
            renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
        }
        if (renderer) {
            SDL_RenderSetLogicalSize(renderer, PSP_W, PSP_H);
            SDL_RenderSetIntegerScale(renderer, SDL_TRUE);
        }
    #endif
    
    if (!window || !renderer) return -1;
    
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_RenderPresent(renderer);

    FontSystem font;
    if (!font.Load(renderer)) return -1;

    AudioEngine audio;
    audio.Init(); 

    InputSystem input;
    input.Init(); 

    GameEngine* game = new GameEngine(); 
    if (!game) return -1; 
    
    game->Init(&audio); 

    Uint32 lastTick = SDL_GetTicks();
    
    while (g_Running) {
        #ifndef __PSP__
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) g_Running = false;
        }
        #endif

        Uint32 currentTick = SDL_GetTicks();
        float dt = (currentTick - lastTick) / 1000.0f;
        if (dt > 0.1f) dt = 0.1f;
        lastTick = currentTick;

        input.Update(); 
        
        if (input.Held(BTN_START) && input.Held(BTN_SELECT)) g_Running = false;

        game->Update(input, PSP_W, PSP_H, dt, renderer, font); 
        game->Draw(renderer, font, PSP_W, PSP_H);
        
        SDL_RenderPresent(renderer); 
        
        if (audio.deviceId != 0) {
            audio.UpdateAudio(); 
        }
    }

    if (audio.deviceId != 0) audio.Cleanup();
    font.Cleanup();
    game->Cleanup();
    delete game; 
    
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    
    SDL_Quit();
    
    #ifdef __PSP__
    if (g_Running == false) sceKernelExitGame(); 
    #endif
    
    return 0;
}