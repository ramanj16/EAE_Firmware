#!/bin/bash

APP=./build/release/cooling_controller

if [ ! -x "$APP" ]; then
    APP=./build/debug/cooling_controller
fi

if [ ! -x "$APP" ]; then
    APP=./cooling_controller
fi

echo "Using executable: $APP"
echo

echo "========================================================="
echo "Test 1: init_temp=35 target_temp=25 kp=20.0 ki=5 kd=0.0"
echo "========================================================="
"$APP" 26 25 20.0 5 0.0

echo
echo "========================================================="
echo "Test 2: init_temp=50 target_temp=25 kp=25.5 ki=6 kd=0.0"
echo "========================================================="
"$APP" 50 25 25.5 6 0.0

echo
echo "========================================================="
echo "Test 3: init_temp=70 target_temp=25 kp=30.0 ki=12 kd=0.0"
echo "========================================================="
"$APP" 70 25 30.0 12 0.0

echo
echo "========================================================="
echo "Test 4: init_temp=90 target_temp=25 kp=4.0 ki=1.0 kd=0.0"
echo "========================================================="
"$APP" 90 25 4.0 1.0 0.0