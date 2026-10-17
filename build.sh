#!/bin/bash

set -e


echo "Compiling C Hardware Backend..."
cd core-c
cmake -B cmake-build-release -DCMAKE_BUILD_TYPE=Release
cmake --build cmake-build-release

echo "  BUILD COMPLETE. SYSTEM READY."

