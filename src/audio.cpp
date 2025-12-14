#include "audio.h"
#include <cmath>
#include <cstdlib>

const float HANDPAN_SCALE[] = { 
    1174.66f, 1396.91f, 1760.00f, 2093.00f, 
    2349.32f, 2637.02f, 2793.83f, 3520.00f 
};

AudioEngine::AudioEngine() { 
    deviceId = 0; 
}

void AudioEngine::Init() {
    if (deviceId != 0) return;

    for(int i=0; i<TABLE_SIZE; i++) {
        float t = (float)i / TABLE_SIZE;
        sinTable[i] = sinf(t * 6.283185f);
        triTable[i] = 4.0f * fabs(t - 0.5f) - 1.0f;
        noiseTable[i] = ((rand() % 200) / 100.0f) - 1.0f;
    }

    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = 44100;
    want.format = AUDIO_S16;
    want.channels = 1;
    want.samples = 2048; 
    want.callback = NULL; 

    deviceId = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    
    phaseEngine = 0; phaseLFO = 0; phasePing = 0; phaseListen = 0;
    moveTimer = 0; selectTimer = 0; pingTimer = 0;
    currentFreq = 110.0f; targetFreq = 110.0f;
    noiseLevel = 0.0f; listenProgress = 0.0f;
    pingFreq = 2349.32f; 
    
    SDL_PauseAudioDevice(deviceId, 0);
}

void AudioEngine::UpdateAudio() {
    if (deviceId == 0) return;

    const Uint32 TARGET_BUFFER = 4096; 
    Uint32 queued = SDL_GetQueuedAudioSize(deviceId);
    if (queued >= TARGET_BUFFER) return;

    int samplesNeeded = (TARGET_BUFFER - queued) / sizeof(Sint16);
    if (samplesNeeded <= 0) return;
    if (samplesNeeded > BUFFER_SIZE) samplesNeeded = BUFFER_SIZE;

    for (int i = 0; i < samplesNeeded; i++) {
        float signal = 0.0f;
        float sr = 44100.0f;

        // 1. ENGINE
        currentFreq += (targetFreq - currentFreq) * 0.02f;
        phaseEngine += currentFreq / sr;
        if (phaseEngine > 1.0f) phaseEngine -= 1.0f;

        float saw = 1.0f - (2.0f * phaseEngine);
        float sub = (fmod(phaseEngine, 0.5f) < 0.25f) ? 0.5f : -0.5f;
        
        phaseLFO += 12.0f / sr;
        if (phaseLFO > 1.0f) phaseLFO -= 1.0f;
        float lfo = 0.7f + 0.3f * sinTable[(int)(phaseLFO * TABLE_SIZE) % TABLE_SIZE]; 

        float freqDelta = currentFreq - 110.0f;
        float vol = (freqDelta > 0.1f) ? (0.1f + freqDelta * 0.002f) : 0.0f; 
        signal += (saw * 0.7f + sub * 0.3f) * lfo * vol;

        // 2. LISTEN
        if (listenProgress > 0.01f) {
            float scanFreq = 440.0f + (listenProgress * 440.0f);
            phaseListen += scanFreq / sr;
            if (phaseListen > 1.0f) phaseListen -= 1.0f;
            float tri = triTable[(int)(phaseListen * TABLE_SIZE) % TABLE_SIZE];
            float flutter = 0.5f + 0.5f * sinTable[(int)(phaseLFO * 2.5f * TABLE_SIZE) % TABLE_SIZE];
            signal += tri * 0.3f * flutter;
        }

        // 3. STATIC
        if (noiseLevel > 0) {
            float n = ((rand() % 200) / 100.0f) - 1.0f; 
            signal += n * noiseLevel * 0.15f;
        }

        // 4. UI SFX
        if (moveTimer > 0) {
            float tick = ((rand() % 200) / 100.0f) - 1.0f;
            signal += tick * moveTimer * 0.4f;
            moveTimer -= 0.05f * (44100.0f / sr); 
        }
        
        // 5. SIGNALS & MENU
        if (selectTimer > 0) {
            float pitch = 800.0f + (1.0f-selectTimer)*400.0f;
            phasePing += pitch / sr;
            if (phasePing > 1.0f) phasePing -= 1.0f;
            float sine = sinTable[(int)(phasePing * TABLE_SIZE) % TABLE_SIZE];
            signal += sine * selectTimer * 0.4f;
            selectTimer -= 0.01f * (44100.0f / sr);
        }
        // 6. SPARKLES (FLOOR CLEANING)
        else if (pingTimer > 0) {
            float decayFactor = pingTimer * pingTimer; 
            float currentTone = pingFreq * (0.9f + 0.1f * decayFactor); 
            
            phasePing += currentTone / sr;
            if (phasePing > 1.0f) phasePing -= 1.0f;
            
            float sine = sinTable[(int)(phasePing * TABLE_SIZE) % TABLE_SIZE];
            float tri = triTable[(int)(phasePing * TABLE_SIZE) % TABLE_SIZE];
            
            float wave = (sine * 0.7f) + (tri * 0.3f * decayFactor);
            
            signal += wave * pingTimer * 0.15f; 
            
            pingTimer -= 0.0002f; // Faster decay for snappier feel
        }

        if (signal > 0.9f) signal = 0.9f;
        if (signal < -0.9f) signal = -0.9f;
        
        scratchBuffer[i] = (Sint16)(signal * 30000.0f);
    }
    
    SDL_QueueAudio(deviceId, scratchBuffer, samplesNeeded * sizeof(Sint16));
}

void AudioEngine::UpdateState(float speed, float anxiety, float progress, 
                 bool triggerMove, bool triggerSelect, bool triggerPing) {
    targetFreq = 110.0f + (speed * 110.0f);
    noiseLevel = anxiety;
    listenProgress = progress;
    
    if (triggerMove) moveTimer = 1.0f;
    if (triggerSelect) selectTimer = 1.0f;
    
    if (triggerPing) {
        // Force restart of ping envelope
        pingTimer = 1.0f;
        int noteIdx = rand() % 8;
        // Slight pitch variance for organic texture
        float pitchMod = 0.95f + ((rand() % 10) / 100.0f);
        pingFreq = HANDPAN_SCALE[noteIdx] * pitchMod;
    }
}

void AudioEngine::Cleanup() { if(deviceId!=0) SDL_CloseAudioDevice(deviceId); }