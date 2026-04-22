#!/bin/bash

# Usage: ./run.sh <SEED> <TIME_LIMIT> <INPUT_FILE> <OUTPUT_FILE> [optional flags...]

CONFIG_FILE=conf/diverfps.conf

./build/bin/diverfps $(cat "$CONFIG_FILE") \
  -seed "$1" \
  -time-limit "$2" \
  -output-path "$4" \
  "${@:5}" "$3"
