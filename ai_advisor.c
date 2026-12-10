#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/dispatch.h>
#include "surg_protocol.h"

int main(void) {
    int coid = name_open(SURG_CHANNEL_NAME, 0);
    if (coid == -1) {
        perror("name_open failed (is safety_supervisor running?)");
        return EXIT_FAILURE;
    }
    printf("[ai_advisor] build: new-v2\n");

    uint64_t seq = 1;
    for (;;) {
        ai_cmd_msg_t cmd;
        guard_reply_t reply;

        memset(&cmd, 0, sizeof(cmd));
        cmd.type = MSG_AI_CMD;
        cmd.seq_id = seq;
        cmd.target_z = 12.0;
        cmd.max_force_n = 3.2;

        if (seq % 5 == 0) {
            // Unsafe AI command driving toward boundary / vessel violation at (50, 50)
            cmd.target_x = 50.0;
            cmd.target_y = 50.0;
        } else {
            // Safe trajectory
            cmd.target_x = 30.0 + (double)(seq % 8);
            cmd.target_y = 35.0;
        }

        if (MsgSend(coid, &cmd, sizeof(cmd), &reply, sizeof(reply)) == -1) {
            perror("MsgSend failed");
            break;
        }

        printf("[ai_advisor] seq=%llu state=%s pos=(%.2f, %.2f) latency=%lu ns\n",
               (unsigned long long)seq,
               (reply.state == STATE_CLAMPED_BOUNDARY) ? "CLAMPED" : "SAFE",
               reply.clamped_x,
               reply.clamped_y,
               reply.loop_latency_ns);

        seq++;
        usleep(250000); // 250 ms delay
    }

    name_close(coid);
    return EXIT_SUCCESS;
}
