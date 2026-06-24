#!/bin/bash

set -e

echo "Building AGENX..."

mkdir -p build
cd build
cmake ..
make -j$(nproc)
cd ..

echo "Building Node.js dashboard..."
cd nodejs
npm install
cd ..

echo "Setting up Python API..."
cd python
pip install -r requirements.txt
cd ..

echo "Build complete!"
echo ""
echo "Run the following to start:"
echo "  ./build/agenx-cli --server --port 8080 --enable-web"
echo "  ./build/agenx-cli node status"
echo "  cd nodejs && npm start"
echo "  cd python && python api/app.py"