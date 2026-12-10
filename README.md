# QNX-SurgGuard: Safety-Critical Multi-Process Robotic Architecture

## Overview
QNX-SurgGuard is a high-integrity, multi-process robotic surgery safety framework built on **QNX SDP 8.0 (`x86_64`)**. It implements a strict **defense-in-depth** architecture, decoupling unprivileged autonomous AI path planning from a hard-real-time safety supervisor and physical actuator simulation.

## System Architecture
- **`safety_supervisor.c`**: Hard-real-time gatekeeper enforcing geometric no-fly zones (`vessel_x = 50.0, vessel_y = 50.0, safe_radius = 10.0`), force limits (`5.0 N`), and floating-point validity (`isfinite()`) with deterministic sub-microsecond loop latency (~1.6 – 4.6 µs).
- **`ai_advisor.c`**: Simulates autonomous surgical trajectory generation over QNX synchronous message passing (`MsgSend`), including periodic boundary-violation test injections.
- **`arm_sim.c`**: Handles kinematic actuator interpolation and smooth physical position convergence toward validated target coordinates.
- **`surg_protocol.h`**: Standardized IPC protocol definitions, message types (`MSG_AI_CMD`, `MSG_ARM_STATE`), and reply structures (`guard_reply_t`).

## Build & Execution

### 1. Build the Project
Compile all binaries cleanly via QNX Momentics IDE or `qcc`:
```sh
make clean && make all