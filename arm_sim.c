#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#include <time.h>
#include <sys/neutrino.h>
#include <sys/dispatch.h>
#include "surg_protocol.h"

int main(void) {
    int coid;
    // Use a generic command message structure or a standard byte buffer matching your protocol size
    typedef struct {
        int type;
        double data[4];
    } local_cmd_t;

    local_cmd_t cmd;
    guard_reply_t reply;

    double current_x = 30.0;
    double current_y = 35.0;
    double max_speed_per_cycle = 1.5;

    printf("[arm_sim] Connecting to safety supervisor channel '%s'...\n", SURG_CHANNEL_NAME);

    while ((coid = name_open(SURG_CHANNEL_NAME, 0)) == -1) {
        perror("[arm_sim] name_open failed, retrying in 1s...");
        sleep(1);
    }

    printf("[arm_sim] Connected successfully. Beginning actuator simulation loop.\n");

    int seq = 0;
    for (;;) {
        seq++;
        memset(&cmd, 0, sizeof(cmd));
        memset(&reply, 0, sizeof(reply));
        cmd.type = 1; // Standard command type flag

        if (MsgSend(coid, &cmd, sizeof(cmd), &reply, sizeof(reply)) == -1) {
            perror("[arm_sim] MsgSend failed");
            break;
        }

        double target_x = reply.clamped_x;
        double target_y = reply.clamped_y;

        double dx = target_x - current_x;
        double dy = target_y - current_y;
        double distance = sqrt(dx * dx + dy * dy);

        if (distance > max_speed_per_cycle) {
            current_x += (dx / distance) * max_speed_per_cycle;
            current_y += (dy / distance) * max_speed_per_cycle;
        } else {
            current_x = target_x;
            current_y = target_y;
        }

        printf("[arm_sim] seq=%d | Target: (%.2f, %.2f) | Actuator Real Pos: (%.2f, %.2f) | State: %s\n",
               seq, target_x, target_y, current_x, current_y,
               (reply.state == STATE_CLAMPED_BOUNDARY) ? "CLAMPED" : "SAFE");

        usleep(50000);
    }

    name_close(coid);
    return EXIT_SUCCESS;
}
