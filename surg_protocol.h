#ifndef SURG_PROTOCOL_H
#define SURG_PROTOCOL_H

#include <stdint.h>
#include <stdbool.h>

#define SURG_CHANNEL_NAME "qnx_surg_guard_ch"

typedef enum {
    MSG_AI_CMD = 1,
    MSG_ARM_STATE = 2
} msg_type_t;

typedef enum {
    STATE_SAFE = 0,
    STATE_CLAMPED_BOUNDARY = 1,
    STATE_FAULT_RECOVERY = 2
} safety_state_t;

typedef struct {
    msg_type_t type;
    double target_x;
    double target_y;
    double target_z;
    double max_force_n;
    uint64_t seq_id;
} ai_cmd_msg_t;

typedef struct {
    msg_type_t type;
    double cur_x;
    double cur_y;
    double cur_z;
    double vessel_x;
    double vessel_y;
    double safe_radius_mm;
    double measured_force_n;
} arm_state_msg_t;

typedef struct {
    safety_state_t state;
    double clamped_x;
    double clamped_y;
    double clamped_z;
    double clamped_force_n;
    long loop_latency_ns;
    uint64_t clamped_count;
} guard_reply_t;

#endif
