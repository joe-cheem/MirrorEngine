import os
import shutil

def setup_hearth():
    # Define the new structure
    dirs = ['src', 'include', 'docs', 'assets']
    
    # Create directories
    for d in dirs:
        if not os.path.exists(d):
            os.makedirs(d)
            print(f"Created hearth: {d}/")

    # Map file extensions to destinations
    moves = {
        '.h': 'include',
        '.cpp': 'src',
        '.hpp': 'include',
        # We leave assets in root for now to not break the Makefile packing logic yet
    }

    # Files to explicitly ignore (don't move the script itself or the makefile)
    ignore = ['hearth_setup.py', 'Makefile', 'dump_code.py']

    # Iterate and move
    for filename in os.listdir('.'):
        if filename in ignore or os.path.isdir(filename):
            continue
            
        _, ext = os.path.splitext(filename)
        
        if ext in moves:
            src_path = filename
            dst_path = os.path.join(moves[ext], filename)
            
            # Check if already exists to prevent overwrite
            if not os.path.exists(dst_path):
                shutil.move(src_path, dst_path)
                print(f"  Moved {filename} -> {moves[ext]}/")
            else:
                print(f"  Skipped {filename} (already in destination)")

    print("\n[Hearth Established]")
    print("Code is now in 'src/' and 'include/'.")
    print("Please update your Makefile next.")

if __name__ == "__main__":
    setup_hearth()