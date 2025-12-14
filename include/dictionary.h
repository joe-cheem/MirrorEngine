#ifndef DICTIONARY_H
#define DICTIONARY_H
#include <cstring>

enum KnowledgeID {
    K_UNKNOWN = 0,
    
    // --- LEVEL 1 POOL (4 Words) ---
    // Priority: Immediate Mechanics & Status
    K_BRUSH, K_ENGAGED, K_RETRACTED, K_RELEASED, 
    
    // --- LEVEL 2 POOL (8 Words) ---
    // Priority: HUD Units, Modes, System
    K_KMH, K_CAP, K_VELOCITY, K_ANCHORING, 
    K_SYSTEM, K_ONLINE, K_INTEGRITY, K_STABLE,
    
    // --- LEVEL 3 POOL (9 Words) ---
    // Priority: Compass, Events, Drones
    K_SIGNAL, K_CRASH, K_PURIFIED, K_NOISE,
    K_ALERT, K_DETECTED, K_OBSERVATION, K_COMPLIANCE, K_CHECK,
    
    K_COUNT // Total 21 + 1 (unknown)
};

struct Term {
    const char* english;
    const char* reixann;
    KnowledgeID key;
};

static const Term dictionary[] = {
    // --- LEVEL 1 ---
    { "BRUSH",      "TYR'ANN", K_BRUSH },
    { "ENGAGED",    "ZAI",     K_ENGAGED },
    { "RETRACTED",  "KAAR",    K_RETRACTED },
    { "RELEASED",   "SYL'AO",  K_RELEASED },

    // --- LEVEL 2 ---
    { "KM/H",       "VER",     K_KMH },
    { "CAP:",       "H\x90:",  K_CAP },
    { "VELOCITY",   "QINA",    K_VELOCITY },
    { "ANCHORING",  "TONA",    K_ANCHORING },
    { "SYSTEM",     "REIXANN", K_SYSTEM },
    { "ONLINE",     "NOA",     K_ONLINE },
    { "INTEGRITY",  "KAX'RYN", K_INTEGRITY },
    { "STABLE",     "KAXIM",   K_STABLE },

    // --- LEVEL 3 ---
    { "SIGNAL",     "SUIN",    K_SIGNAL },
    { "CRASH:",     "ERQI:",   K_CRASH },
    { "PURIFIED",   "A'O",     K_PURIFIED },
    { "NOISE",      "VOI",     K_NOISE },
    { "ALERT:",     "ZAP:",    K_ALERT },
    { "DETECTED",   "FIN'AO",  K_DETECTED },
    { "OBSERVATION","VIS'AO",  K_OBSERVATION },
    { "COMPLIANCE", "REIX'KA", K_COMPLIANCE },
    { "CHECK",      "MNI'AO",  K_CHECK },
    
    { nullptr, nullptr, K_UNKNOWN } 
};

struct TranslationSystem {
    bool unlocked[K_COUNT];

    void Init() {
        for(int i=0; i<K_COUNT; i++) unlocked[i] = false;
    }

    void Unlock(KnowledgeID id) {
        if (id < K_COUNT) unlocked[id] = true;
    }

    int CountUnlocked() {
        int c = 0;
        // Start at 1 to skip K_UNKNOWN
        for(int i=1; i<K_COUNT; i++) {
            if(unlocked[i]) c++;
        }
        return c;
    }

    // UnlockNext now scans the ENTIRE dictionary for locked words,
    // ensuring we fill gaps from previous levels if missed.
    const char* UnlockNext(int chapter) {
        // Priority ranges based on chapter, but will fallback to others
        int ranges[3][2] = { {1,4}, {5,12}, {13,21} };
        
        // 1. Try to unlock from current chapter's pool first
        int start = ranges[chapter][0];
        int end = ranges[chapter][1];
        
        for(int i=start; i<=end && i<K_COUNT; i++) {
            if (!unlocked[i]) {
                unlocked[i] = true;
                for(int j=0; dictionary[j].english != nullptr; j++) {
                    if (dictionary[j].key == i) return dictionary[j].english;
                }
                return "DATA";
            }
        }

        // 2. If current pool is empty, find ANY locked word (catch-up mechanism)
        for(int i=1; i<K_COUNT; i++) {
            if (!unlocked[i]) {
                unlocked[i] = true;
                for(int j=0; dictionary[j].english != nullptr; j++) {
                    if (dictionary[j].key == i) return dictionary[j].english;
                }
                return "OLD_DATA";
            }
        }
        
        return nullptr; // Dictionary complete
    }

    const char* Resolve(const char* input_english, bool& outIsAlien) {
        for (int i = 0; dictionary[i].english != nullptr; i++) {
            if (strcmp(input_english, dictionary[i].english) == 0) {
                if (unlocked[dictionary[i].key]) {
                    outIsAlien = false;
                    return dictionary[i].english; 
                } else {
                    outIsAlien = true;
                    return dictionary[i].reixann;
                }
            }
        }
        outIsAlien = false;
        return input_english;
    }
};
#endif