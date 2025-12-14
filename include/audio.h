#ifndef AUDIO_H
#define AUDIO_H
#include <SDL2/SDL.h>

const int TABLE_SIZE = 512;
const int BUFFER_SIZE = 4096; 

struct AudioEngine {
    SDL_AudioDeviceID deviceId;
    
    float sinTable[TABLE_SIZE];
    float triTable[TABLE_SIZE];
    float noiseTable[TABLE_SIZE];
    
    float phaseEngine;
    float phaseLFO;
    float phasePing;
    float phaseListen;
    
    float moveTimer;
    float selectTimer;
    float pingTimer;
    
    float targetFreq;
    float currentFreq;
    float noiseLevel;
    float listenProgress;

    // ADDED: Stores the random note frequency
    float pingFreq; 
    
    Sint16 scratchBuffer[BUFFER_SIZE];

    AudioEngine();
    void Init();
    void UpdateAudio();
    void UpdateState(float speed, float anxiety, float progress, 
                     bool triggerMove, bool triggerSelect, bool triggerPing);
    void Cleanup();
};
#endif