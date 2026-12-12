/* ########################################################################

   PICsimLab - PIC laboratory simulator

   ########################################################################

   Copyright (c) : 2020-2026  Luis Claudio Gamboa Lopes

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 2, or (at your option)
   any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program; if not, write to the Free Software
   Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

   For e-mail suggestions :  lcgamboa@yahoo.com
   ######################################################################## */

#include <stdio.h>
#include <unistd.h>

#include "tests.h"

static int wait_board_state(const char* oncmd, const char* offcmd, const char* getcmd, int min, int max, int timeout_ms,
                            int* value) {
    long long deadline = test_time_ms() + timeout_ms;

    for (;;) {
        // Button inputs can be edge triggered, so create a transition first.
        if (!test_send_rcmd_ready(offcmd) || !test_send_rcmd_ready(oncmd))
            return -1;

        long long remaining = deadline - test_time_ms();
        if (remaining <= 0)
            return 0;

        int slice = (remaining < 500) ? (int)remaining : 500;
        int ret = test_wait_output(getcmd, min, max, slice, value);
        if (ret != 0)
            return ret;

        if (test_time_ms() >= deadline)
            return 0;
    }
}

static int test_STM32_H103(void* arg) {
    int state;

    printf("test STM32_H103 \n");

    if (!test_load("STM32_H103/STM32_H103.pzw")) {
        return 0;
    }

    char buff[256];
    // clear serial console
    while (test_serial_recv_str(buff, 256, 100)) {
    };

    for (int i = 0; i < 5; i++) {
        int ret = wait_board_state("set board.in[02] 1", "set board.in[02] 0", "get board.out[03]", 50, 1000000, 5000,
                                   &state);
        if (ret <= 0) {
            printf(ret < 0 ? "Error send rcmd \n" : "Failed in Button Test \n");
            test_end();
            return 0;
        }

        ret = wait_board_state("set board.in[02] 0", "set board.in[02] 1", "get board.out[03]", -1000000, 150, 5000,
                               &state);
        if (ret <= 0) {
            printf(ret < 0 ? "Error send rcmd \n" : "Failed in Button Test \n");
            test_end();
            return 0;
        }
    }

    return test_end();
}

register_test("STM32_H103", test_STM32_H103, NULL);
