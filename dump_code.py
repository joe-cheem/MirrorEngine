import os

# Configuration
SOURCE_EXTENSIONS = ('.h', '.cpp', '.hpp', '.c', '.txt', '.md', '.cmake', '.sh', '.py', '.bat')
IGNORE_DIRS = {'build', '.git', 'CMakeFiles', '__pycache__', '.vscode', 'obj', 'save', '.venv', '.vs'}
OUTPUT_FILE = "MirrorEngine_Source_Dump.txt"

def print_tree(startpath, file_out):
    """Recursively prints the file structure with sizes."""
    file_out.write("--- DIRECTORY STRUCTURE ---\n")
    
    for root, dirs, files in os.walk(startpath):
        # Filter ignored directories
        dirs[:] = [d for d in dirs if d not in IGNORE_DIRS]
        
        level = root.replace(startpath, '').count(os.sep)
        indent = ' ' * 4 * (level)
        file_out.write('{}{}/\n'.format(indent, os.path.basename(root)))
        
        subindent = ' ' * 4 * (level + 1)
        for f in files:
            fp = os.path.join(root, f)
            size_str = "0 B"
            try:
                size = os.path.getsize(fp)
                if size < 1024:
                    size_str = f"{size} B"
                else:
                    size_str = f"{size/1024:.1f} KB"
            except:
                pass
            
            file_out.write('{}{}  [{}]\n'.format(subindent, f, size_str))
    
    file_out.write("\n" + "="*40 + "\n\n")

def dump_files(startpath):
    with open(OUTPUT_FILE, 'w', encoding='utf-8') as outfile:
        # 1. Print Structure First
        print_tree(startpath, outfile)
        
        # 2. Dump Content
        outfile.write("--- START OF FILE DUMP ---\n\n")
        
        for root, dirs, files in os.walk(startpath):
            dirs[:] = [d for d in dirs if d not in IGNORE_DIRS]
            
            for file in files:
                # Include Source files AND the Makefile specifically
                if file.endswith(SOURCE_EXTENSIONS) or file == 'Makefile':
                    
                    # Skip the dump file itself
                    if file == OUTPUT_FILE:
                        continue

                    file_path = os.path.join(root, file)
                    rel_path = os.path.relpath(file_path, startpath)
                    
                    outfile.write(f"\n\n#FILE: {rel_path}\n\n")
                    
                    try:
                        with open(file_path, 'r', encoding='utf-8', errors='ignore') as infile:
                            outfile.write(infile.read())
                    except Exception as e:
                        outfile.write(f"Error reading file: {e}")

if __name__ == "__main__":
    current_dir = os.getcwd()
    print(f"Dumping source code from {current_dir} to {OUTPUT_FILE}...")
    dump_files(current_dir)
    print("Done.")