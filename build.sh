#!/bin/bash

OUTPUT_DIR=./build
OUTPUT_NAME=kv
INSTALL_DIR=/usr/local/bin

OPT_CLEAN=false
OPT_INSTALL=false

README_CONTENT="[HELP]

$(cat README 2>/dev/null)"
README_HELP="-DREADME_HELP=R\"HELP($README_CONTENT)HELP\""

for arg in "$@"; do
  if [ "$arg" == "--clean" ]; then
    OPT_CLEAN=true
  elif [ "$arg" == "--install" ]; then
    OPT_INSTALL=true
  fi
done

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

## CLEAN
## =====
## 
if [ "$OPT_CLEAN" = true ]; then
  rm -rf $OUTPUT_DIR 2>/dev/null
else
  rm -rf $OUTPUT_DIR/$OUTPUT_NAME 2>/dev/null
fi

mkdir -p $OUTPUT_DIR 2>/dev/null
g++ -std=c++17 -O2 -Wall -Wextra "$README_HELP" src/main.cpp -o $OUTPUT_DIR/$OUTPUT_NAME -lyaml-cpp $JSON_INCLUDE

if [ ! $? -eq 0 ]; then
  echo "[BUILD] FAILED"
  exit 1
fi

echo "[BUILD] SUCCESS"

## INSTALL
## =======
##
if [ "$OPT_INSTALL" = true ]; then
  echo "[INSTALL] $INSTALL_DIR"
  sudo cp $OUTPUT_DIR/$OUTPUT_NAME $INSTALL_DIR/

  if [ ! $? -eq 0 ]; then
    echo "[INSTALL] FAILED"
    exit 1
  fi
fi

echo "[SUCCESS]"