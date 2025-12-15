#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

echo "Building Claude sandbox images..."
echo ""

echo "==> Building base image..."
docker build -t claude-sandbox-base:latest -f Dockerfile.base .

echo ""
echo "==> Building TypeScript image..."
docker build -t claude-sandbox-typescript:latest -f Dockerfile.typescript .

echo ""
echo "==> Building Python image..."
docker build -t claude-sandbox-python:latest -f Dockerfile.python .

echo ""
echo "==> Building C++ image..."
docker build -t claude-sandbox-cpp:latest -f Dockerfile.cpp .

echo ""
echo "All images built successfully!"
echo ""
echo "Available images:"
docker images | grep claude-sandbox
