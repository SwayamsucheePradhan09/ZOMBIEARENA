#!/bin/bash
# Stop on any error
set -e

echo "=== SFML local setup and compilation script ==="

# 1. Detect macOS architecture
ARCH=$(uname -m)
if [ "$ARCH" = "arm64" ]; then
    URL="https://www.sfml-dev.org/files/SFML-2.6.1-macOS-clang-arm64.tar.gz"
    echo "Detected Apple Silicon (ARM64) macOS. Preparing to download ARM64 SFML package..."
else
    URL="https://www.sfml-dev.org/files/SFML-2.6.1-macos-clang-64-bit.tar.gz"
    echo "Detected Intel (x86_64) macOS. Preparing to download Intel SFML package..."
fi

# 2. Download and extract SFML locally if it doesn't exist
if [ ! -d "SFML" ]; then
    if [ ! -f "sfml.tar.gz" ]; then
        echo "Downloading SFML 2.6.1 from sfml-dev.org..."
        curl -L -o sfml.tar.gz "$URL"
    fi
    echo "Extracting SFML..."
    tar -xzf sfml.tar.gz
    # Precompiled archive extracts into SFML-2.6.1-macOS-clang-arm64 or similar depending on zip
    mv SFML-2.6.1-* SFML
    rm -f sfml.tar.gz
    echo "SFML library successfully set up in ./SFML"
else
    echo "SFML folder already exists locally. Skipping download."
fi

# 3. Compile ZombieArena
echo "Compiling ZombieArena.cpp..."
clang++ -std=c++17 ZombieArena.cpp -o ZombieArena \
    -I./SFML/include \
    -L./SFML/lib \
    -lsfml-graphics -lsfml-window -lsfml-system \
    -Wl,-rpath,@loader_path/SFML/lib

echo ""
echo "=== Success! ==="
echo "You can now run your game by executing:"
echo "./ZombieArena"
