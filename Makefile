TARGET = TheReminder

# Define directories
SRCDIR = src
INCDIR = include
OBJDIR = obj

# Compiler flags
CFLAGS = -O2 -G0 -Wall -D__PSP__ -I$(INCDIR)
CXXFLAGS = $(CFLAGS) -fno-exceptions -fno-rtti
ASFLAGS = $(CFLAGS)

# Libraries
LIBS = -lSDL2main -lSDL2 -lGL -lGLU -lglut -lz -lpspvram -lpspvfpu -lpsphprm -lpspsdk -lpspctrl -lpspumd -lpsprtc -lpsppower -lpspgu -lpspaudiolib -lpspaudio -lstdc++ -lm -lpsputility -lpspdebug -lpspdisplay -lpspge -lpspctrl -lpspnet -lpspnet_apctl

# PSP SDK setup
PSP_SDK = $(shell psp-config --pspsdk-path)
INCDIRS += -I$(PSP_SDK)/include -I$(PSP_SDK)/sdk/include

# Automatically find all .cpp files in src/
CPP_SRCS = $(wildcard $(SRCDIR)/*.cpp)
# Generate object filenames in obj/ folder
OBJS = $(patsubst $(SRCDIR)/%.cpp, $(OBJDIR)/%.o, $(CPP_SRCS))

# Main build target
all: $(TARGET).elf

# --- NEW RULE: BAKE ICON BEFORE COMPILING ---
# This forces the icon header to be generated before save.cpp is compiled
$(OBJDIR)/save.o: include/icon_asset.h

include/icon_asset.h: ICON0.PNG
	python3 bake_icon.py

# Compile C++ source files
$(OBJDIR)/%.o: $(SRCDIR)/%.cpp | $(OBJDIR)
	psp-g++ $(CXXFLAGS) $(INCDIRS) -D_PSP_FW_VERSION=600 -c -o $@ $<

# Create obj directory if it doesn't exist
$(OBJDIR):
	mkdir -p $(OBJDIR)

# Link everything together
$(TARGET).elf: $(OBJS)
	psp-gcc $(CFLAGS) $(INCDIRS) -D_PSP_FW_VERSION=600 -L. -L$(PSP_SDK)/lib -L$(PSP_SDK)/sdk/lib -Wl,-zmax-page-size=128 $^ $(LIBS) -o $@
	psp-fixup-imports $@
	mksfoex -d MEMSIZE=1 'The Reminder' PARAM.SFO
	psp-strip $@ -o $(TARGET)_strip.elf
	pack-pbp EBOOT.PBP PARAM.SFO ICON0.PNG NULL NULL PIC1.PNG SND0.AT3 $(TARGET)_strip.elf NULL

clean:
	rm -rf $(OBJDIR) $(TARGET).elf $(TARGET)_strip.elf EBOOT.PBP PARAM.SFO include/icon_asset.h