#!/bin/bash

# Grape Build Script
echo "Building Grape Windows EXE Sandbox..."

# Build C backend
echo "Building C backend..."
cd backend
make clean
make

if [ $? -ne 0 ]; then
    echo "Backend build failed!"
    exit 1
fi

echo "Backend build successful!"

# Build bridge library
echo "Building bridge library..."
cd ../shared/api
gcc -c grape_bridge.c -I../../backend/include -o grape_bridge.o
ar rcs libgrape_bridge.a grape_bridge.o ../../backend/obj/*.o

if [ $? -ne 0 ]; then
    echo "Bridge library build failed!"
    exit 1
fi

echo "Bridge library build successful!"

# Copy library to frontend
cp libgrape_bridge.a ../../frontend/

echo "Build complete! Open frontend/Grape.xcodeproj in Xcode to build iOS app."