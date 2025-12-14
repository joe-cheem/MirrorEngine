from PIL import Image
import sys

def convert(filename):
    try:
        img = Image.open(filename).convert("RGBA")
    except Exception as e:
        print(f"Error opening image: {e}")
        return

    width, height = img.size
    if width != 16 or height != 16:
        print(f"Error: Image must be 16x16. Current size: {width}x{height}")
        return

    pixels = list(img.getdata())
    
    with open("player_asset.h", "w") as f:
        f.write("#ifndef PLAYER_ASSET_H\n#define PLAYER_ASSET_H\n\n")
        f.write("// 16x16 RGBA Data\n")
        f.write("static const unsigned char player_sprite[16 * 16 * 4] = {\n")
        
        for i, p in enumerate(pixels):
            r, g, b, a = p
            # SDL uses R, G, B, A order
            f.write(f"    {r}, {g}, {b}, {a},")
            if (i + 1) % 4 == 0:
                f.write("\n")
                
        f.write("};\n\n#endif\n")
    
    print("Success! Created player_asset.h")

if __name__ == "__main__":
    convert("player.png")