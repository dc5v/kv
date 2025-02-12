#!/bin/bash

OUTPUT_DIR=./build
OUTPUT_NAME=kv
INSTALL_DIR=/usr/local/bin

if [ ! -f "/usr/include/yaml-cpp/yaml.h" ] && [ ! -f "/usr/local/include/yaml-cpp/yaml.h" ]; then
  echo "[ERROR] yaml-cpp not found"
  exit 1
fi

JSON_INCLUDE=""
if [ -f "/usr/include/nlohmann/json.hpp" ]; then
  JSON_INCLUDE="-I/usr/include"
elif [ -f "/usr/local/include/nlohmann/json.hpp" ]; then
  JSON_INCLUDE="-I/usr/local/include"
elif [ -f "third_party/nlohmann/json.hpp" ]; then
  JSON_INCLUDE="-Ithird_party"
else
  echo "[ERROR]: nlohmann/json.hpp not found"
  exit 1
fi

echo "[BUILD]"
rmdir -rf $OUTPUT_DIR
g++ -std=c++17 -O2 -Wall -Wextra src/main.cpp -o $OUTPUT_DIR/$OUTPUT_NAME -lyaml-cpp $JSON_INCLUDE

if [ ! $? -eq 0 ]; then
  echo "[BUILD] FAILED"
  exit 1
fi

echo "[BUILD] SUCCESS"

if [ "$1" == "--install" ]; then
  echo "[INSTALL] $INSTALL_DIR"
  sudo cp $OUTPUT_DIR/$OUTPUT_NAME $INSTALL_DIR/

  if [ ! $? -eq 0 ]; then
    echo "[INSTALL] FAILED"
    exit 1
  fi
fi

echo "[SUCCESS]"