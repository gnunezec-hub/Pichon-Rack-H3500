#!/bin/bash
set -e
cd "$(dirname "$0")"
cmake -B build -S . -DCMAKE_OSX_ARCHITECTURES=x86_64 -DCMAKE_OSX_DEPLOYMENT_TARGET=10.15 -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 2
echo
echo "VST3 generado en:"
echo "$(pwd)/build/PichonH3500_artefacts/Release/VST3/Pichon Rack H3500.vst3"
