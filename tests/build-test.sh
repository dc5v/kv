#!/bin/bash

if [ -z "$1" ]; then
  echo "USAGE: $0 <source_file>"
  exit 1
fi

SRC=$1
EXE="${SRC%.*}"

if [ ! -f "$SRC" ]; then
  echo "[ERROR] NOT FOUND: '$SRC'"
  exit 1
fi

REAL_SRC=$(realpath "$SRC" 2>/dev/null)
CURRENT_DIR=$(realpath "." 2>/dev/null)

if [[ "$REAL_SRC" != "$CURRENT_DIR"/* ]]; then
  echo "[ERROR] OUT OF DIR"
  exit 1
fi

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
  echo "[ERROR] nlohmann/json.hpp not found"
  exit 1
fi


echo "[BUILD] $SRC"
g++ -std=c++17 $JSON_INCLUDE -o $EXE ./$SRC -lyaml-cpp $JSON_INCLUDE

if [ ! $? -eq 0 ]; then
  echo "[BUILD] FAILED"
  exit 1
else
  echo "[BUILD] SUCCESS"
  ./$EXE
fi