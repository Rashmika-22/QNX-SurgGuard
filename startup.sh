#!/bin/sh

echo "[surg_guard] Starting QNX-SurgGuard System Pipeline..."

# 1. Launch Safety Supervisor in the background
echo "[surg_guard] Launching safety_supervisor..."
./build/x86_64-debug/safety_supervisor &
SUPERVISOR_PID=$!

# Give the supervisor a moment to create and register the name channel
sleep 1

# 2. Launch Actuator Simulator
echo "[surg_guard] Launching arm_sim..."
./build/x86_64-debug/arm_sim &
SIM_PID=$!

# 3. Launch AI Advisor
echo "[surg_guard] Launching ai_advisor..."
./build/x86_64-debug/ai_advisor &
ADVISOR_PID=$!

echo "[surg_guard] All processes running. Press Ctrl+C to terminate system."

# Trap Ctrl+C to gracefully kill all child processes
trap "kill $SUPERVISOR_PID $SIM_PID $ADVISOR_PID; exit 0" INT TERM

# Wait indefinitely
wait