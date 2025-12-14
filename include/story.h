#ifndef STORY_H
#define STORY_H

struct Chapter {
    const char* title;
    const char* lines[10];
    const char* fragments[8]; 
    int lineCount;
    int fragmentCount;
    int required_whispers;
    int map_width;
    int map_height;
    int drone_count;
};

struct SystemData {
    const char* bootSequence[5];
    const char* menuOptions[4]; 
    const char* tutorialPage1[8]; 
    const char* tutorialPage2[8];
    int bootCount;
    int menuCount;
};

static const SystemData sysData = {
    { "RM-1 HYDRAULICS... PRESSURIZED", "OPTICAL SENSORS... CALIBRATING", "CAPACITANCE... 100%", "WARDEN_OS v3.0 ONLINE", nullptr },
    // "REVISIT_PROTOCOL" changed back to "LOAD_PROTOCOL"
    { "NEW_PROTOCOL (Wipe Data)", "LOAD_PROTOCOL (Continue)", "SYSTEM_HALT (Exit)", nullptr },
    { 
        "MISSION: PURIFY THE FLOOR.",
        "1. [SQUARE]: Toggle Brush.", 
        "2. Clean grime to RECHARGE energy.",
        "   (Moving consumes energy!)",
        "3. HOLD [X] near Signals (?)",
        "   to decode them.",
        nullptr 
    },
    { 
        "MODES:", 
        "[L] ANCHOR: Slow. Cleans fast.", 
        "[R] VELOCITY: Fast. Dangerous.", 
        "WARNING: Wall impacts create NOISE",
        "that attracts Drones.", 
        "[START]: Pause/Access Save Menu.",
        "[TRIANGLE]: Access Codex.",
        nullptr 
    },
    4, 3
};

static const Chapter storyBook[] = {
    // CHAPTER 1
    { 
        "Parable I: The Paper Crane",
        { 
            "The Jester folded 1,000 cranes.", "The Warden called them Waste.", "But Unit 734 saw one with a ripped wing.",
            "She asked: 'Is it beautiful?'", "Perfection is a cage.", "The wound is the door."
        },
        { "FRAG 1: 'Qor Iurq'en... he'ei.'", "(The wounded heart... breathes.)", nullptr },
        6, 2, 1,   
        40, 25, 2  
    },
    // CHAPTER 2
    { 
        "Parable II: The Reminder",
        { 
            "A Seeker built a ship of coral.", "They sailed Up, into the sky.", "Their tears became the Rain.",
            "We do not rise to escape.", "We rise to become the rain."
        },
        { "FRAG 1: 'Ki Syl'on biir'ei Qor'in.'", "(This Flood births the Seeds.)", "FRAG 2: 'Sleep now, little Reminder.'", nullptr },
        5, 3, 3,   
        55, 35, 5  
    },
    // CHAPTER 3
    { 
        "Parable III: The Glitch-Singer",
        { 
            "A soul tried to fit into an Input Slot.", "It got Zapped.", "The Zap is not a failure.",
            "The Zap is the friction of reality.", "I am not an Input.", "I am a Song."
        },
        { "FRAG 1: 'Tef Zapp'ei! Tef Exception!'", "(I Zap! I am the Exception!)", "FRAG 2: 'Do not smooth your edges.'", "FRAG 3: 'Cut the machine until it fits you.'", "FRAG 4: 'We are the glitch in the glass.'", nullptr },
        6, 5, 5,    
        70, 50, 12 
    }
};

static const int TOTAL_CHAPTERS = 3;
#endif