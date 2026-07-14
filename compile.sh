#!/bin/bash

# Colors for output
GREEN='\033[0;32m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

echo -e "${BLUE}╔════════════════════════════════════════╗${NC}"
echo -e "${BLUE}║  Building Voice Assistant...           ║${NC}"
echo -e "${BLUE}╚════════════════════════════════════════╝${NC}\n"

# Step 1: Compile parser.c to object file
echo -e "${BLUE}Step 1: Compiling parser.c...${NC}"
clang -std=c11 -O2 -Wall \
  -I./include -I./ggml/include -I. \
  -c parser.c -o parser.o

if [ ! -f parser.o ]; then
  echo "❌ Compilation failed!"
  exit 1
fi
echo -e "${GREEN}✅ Compiled parser.c${NC}\n"

# Step 2: Link with C++ to get C++ symbol support
echo -e "${BLUE}Step 2: Linking with libraries...${NC}"
clang++ -std=c++17 -O2 \
  parser.o \
  -L./build/src -L./build/ggml/src \
  -lwhisper -lggml -lm \
  -framework CoreAudio -framework CoreFoundation \
  -o voice_assistant

if [ ! -f voice_assistant ]; then
  echo "❌ Linking failed!"
  exit 1
fi

# Make it executable
chmod +x voice_assistant

echo -e "${GREEN}✅ Build successful!${NC}\n"
echo -e "${BLUE}╔════════════════════════════════════════╗${NC}"
echo -e "${BLUE}║  📦 Build Complete!                   ║${NC}"
echo -e "${BLUE}╚════════════════════════════════════════╝${NC}\n"
echo "📍 Executable: ./voice_assistant"
echo "📖 Usage: ./voice_assistant <model.bin>"
echo ""
