#!/bin/bash
set -euo pipefail
mkdir -p build/deps/include
curl -fLsS https://github.com/glfw/glfw/releases/download/3.4/glfw-3.4.bin.WIN64.zip -o build/deps/glfw.zip
echo "54efa829400f2a0537f742b2b3bdd74e437bb4f2f048e4b7d3c5557d11a611e6  build/deps/glfw.zip" | sha256sum -c -
unzip -qo build/deps/glfw.zip -d build/deps
ln -sfn /usr/include/glm build/deps/include/glm
