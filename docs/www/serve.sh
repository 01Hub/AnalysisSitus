#!/bin/bash
# Simple HTTP server for testing documentation
# Usage: ./serve.sh [port]

cd "$(dirname "$0")"

echo ""
echo "========================================"
echo " Starting Documentation Server"
echo "========================================"
echo ""

PORT=${1:-8000}
node serve.js $PORT
