#!/bin/bash
echo "================================================"
echo "  ADVANCED HOSPITAL BILLING SYSTEM AND RECORDS"
echo "  Build Script for Linux / macOS"
echo "================================================"

mkdir -p data

if command -v gcc &> /dev/null; then
    echo "[INFO] Building with GCC..."
    gcc src/server.c -o hospital_server -Wall -O2
    if [ $? -eq 0 ]; then
        echo "[OK] Build successful -> ./hospital_server"
        chmod +x hospital_server
        echo "[RUN] Start server: ./hospital_server"
        echo "[URL] Open browser: http://localhost:8080"
    else
        echo "[ERROR] Build failed."
    fi
else
    echo "[ERROR] GCC not found. Install it:"
    echo "  Ubuntu/Debian: sudo apt install gcc"
    echo "  macOS:         xcode-select --install"
fi
