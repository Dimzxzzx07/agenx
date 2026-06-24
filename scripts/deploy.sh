#!/bin/bash

set -e

echo "Deploying AGENX cluster..."

if [ ! -d "build" ]; then
    ./scripts/build.sh
fi

echo "Starting master node..."
./build/agenx-cli --server --port 8080 --ui-port 3000 --enable-web &
MASTER_PID=$!

sleep 2

echo "Starting worker nodes..."
for i in 1 2 3; do
    ./build/agenx-cli node join 127.0.0.1 &
    sleep 1
done

echo "Deployment complete!"
echo "Master running on port 8080"
echo "Web UI on port 3000"
echo ""
echo "Press Ctrl+C to stop all nodes"

wait $MASTER_PID