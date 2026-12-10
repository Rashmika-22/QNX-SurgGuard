#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <errno.h>
#include <sched.h>
#include <inttypes.h>
#include <sys/neutrino.h>
#include <sys/dispatch.h>
#include "surg_protocol.h"

static long diff_ns(const struct timespec *start, const struct timespec *end) {
    return (end->tv_sec - start->tv_sec) * 1000000000L +
           (end->tv_nsec - start->tv_nsec);
}

uint64_t total_latency_ns = 0;
uint64_t min_latency_ns = UINT64_MAX;
uint64_t max_latency_ns = 0;
uint64_t message_count = 0;

int main(void) {
    name_attach_t *attach;
    int rcvid;
    guard_reply_t reply;
    uint64_t clamped_total = 0;

    double vessel_x = 50.0, vessel_y = 50.0, safe_radius = 10.0;
    double max_force_limit = 5.0;

    union {
        msg_type_t type;
        ai_cmd_msg_t ai_cmd;
        arm_state_msg_t arm_state;
        struct _pulse pulse;
    } msg;

    attach = name_attach(NULL, SURG_CHANNEL_NAME, 0);
    if (attach == NULL) {
        perror("name_attach failed");
        return EXIT_FAILURE;
    }

    printf("[safety_supervisor] Listening on channel '%s'...\n", SURG_CHANNEL_NAME);

    for (;;) {
        rcvid = MsgReceive(attach->chid, &msg, sizeof(msg), NULL);
        if (rcvid == -1) {
            if (errno == EINTR) continue;
            break;
        }
        if (rcvid == 0) continue; // Skip pulses

        struct timespec t0, t1;
        clock_gettime(CLOCK_MONOTONIC, &t0);

        memset(&reply, 0, sizeof(reply));
        reply.state = STATE_SAFE;

        if (msg.type == MSG_AI_CMD) {
            // 1. FAIL-SAFE VALIDATION: Reject non-finite values or out-of-range forces
            if (!isfinite(msg.ai_cmd.target_x) || !isfinite(msg.ai_cmd.target_y) ||
                msg.ai_cmd.max_force_n < 0.0 || msg.ai_cmd.max_force_n > 100.0) {

                reply.state = STATE_CLAMPED_BOUNDARY;
                reply.clamped_x = vessel_x;
                reply.clamped_y = vessel_y;
                reply.clamped_z = 0.0;
                reply.clamped_force_n = 0.0;

                fprintf(stderr, "[SAFETY FAULT] Rejected invalid command from AI! seq=%" PRIu64 "\n",
                        (uint64_t)msg.ai_cmd.seq_id);
            } else {
                // 2. NORMAL PROCESSING
                double dx = msg.ai_cmd.target_x - vessel_x;
                double dy = msg.ai_cmd.target_y - vessel_y;
                double dist = sqrt(dx * dx + dy * dy);

                reply.clamped_x = msg.ai_cmd.target_x;
                reply.clamped_y = msg.ai_cmd.target_y;
                reply.clamped_z = msg.ai_cmd.target_z;
                reply.clamped_force_n = msg.ai_cmd.max_force_n;

                // Enforce No-Fly Zone boundary
                if (dist < safe_radius) {
                    double ux, uy;
                    if (dist > 1e-6) {
                        ux = dx / dist;
                        uy = dy / dist;
                    } else {
                        ux = -1.0;
                        uy = 0.0;
                    }
                    reply.clamped_x = vessel_x + ux * safe_radius;
                    reply.clamped_y = vessel_y + uy * safe_radius;
                    reply.state = STATE_CLAMPED_BOUNDARY;
                    clamped_total++;
                }

                // Enforce Max Force Limit
                if (reply.clamped_force_n > max_force_limit) {
                    reply.clamped_force_n = max_force_limit;
                    reply.state = STATE_CLAMPED_BOUNDARY;
                }
            }
        }

        clock_gettime(CLOCK_MONOTONIC, &t1);
        reply.loop_latency_ns = diff_ns(&t0, &t1);

        message_count++;
        total_latency_ns += reply.loop_latency_ns;
        if (reply.loop_latency_ns < min_latency_ns) min_latency_ns = reply.loop_latency_ns;
        if (reply.loop_latency_ns > max_latency_ns) max_latency_ns = reply.loop_latency_ns;

        // Print periodic stats every 1000 messages
        if (message_count % 1000 == 0) {
            uint64_t avg_latency_ns = total_latency_ns / message_count;
            fprintf(stdout, "[STATS] Msgs: %llu | Min: %llu ns | Avg: %llu ns | Max: %llu ns\n",
                    (unsigned long long)message_count,
                    (unsigned long long)min_latency_ns,
                    (unsigned long long)avg_latency_ns,
                    (unsigned long long)max_latency_ns);
        }

        reply.clamped_count = clamped_total;

        MsgReply(rcvid, EOK, &reply, sizeof(reply));

        if (reply.state == STATE_CLAMPED_BOUNDARY && msg.type == MSG_AI_CMD) {
            printf("[CLAMPED] seq=%" PRIu64 " -> (%.2f, %.2f) latency=%ld ns\n",
                   (uint64_t)msg.ai_cmd.seq_id, reply.clamped_x, reply.clamped_y, reply.loop_latency_ns);
        }
    }

    name_detach(attach, 0);
    return EXIT_SUCCESS;
}
