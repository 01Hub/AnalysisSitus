#!/bin/bash
# Quick rebuild script for Linux/Mac
# Usage: ./rebuild-search.sh

cd "$(dirname "$0")"

echo ""
echo "===================================="
echo " Rebuilding Search Index"
echo "===================================="
echo ""

node build-search-index.js

echo ""
echo "===================================="
echo " Done!"
echo "===================================="
echo ""
