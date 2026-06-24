#!/bin/bash

set -e

echo "Running AGENX tests..."

cd build
ctest --output-on-failure
cd ..

echo "Running integration tests..."
./build/agenx-cli node status
./build/agenx-cli job list
./build/agenx-cli top

echo "All tests passed!"