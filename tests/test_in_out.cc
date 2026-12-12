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
#include <string.h>
#include <unistd.h>

#include "tests.h"

static int wait_firmware_loop(int vterm, int timeout_ms) {
    char line[256];
    long long deadline = test_time_ms() + timeout_ms;

    if (!test_serial_vt_init(vterm))
        return 0;

    while (test_time_ms() < deadline) {
        if (test_serial_recv_str(line, sizeof(line), 100)) {
            if (strstr(line, "AD=") || strstr(line, "BT="))
                return 1;
        }
    }
    return 0;
}

static int wait_state_retry(const char* setcmd, const char* resetcmd, const char* getcmd, int min, int max,
                            int timeout_ms, int* value) {
    long long deadline = test_time_ms() + timeout_ms;

    for (;;) {
        // Create an edge when requested (button ISRs only react to changes),
        // then apply the requested state.
        if (resetcmd && !test_send_rcmd_ready(resetcmd))
            return -1;

        if (!test_send_rcmd_ready(setcmd))
            return -1;

        long long remaining = deadline - test_time_ms();
        if (remaining <= 0)
            return 0;

        // Re-apply the stimulus periodically: the board may still be
        // finishing its initialization and clear a state set earlier.
        int slice = (remaining < 500) ? (int)remaining : 500;
        int ret = test_wait_output(getcmd, min, max, slice, value);
        if (ret != 0)
            return ret;

        if (test_time_ms() >= deadline)
            return 0;
    }
}

static int in_out_test(const char* tname, const char* fname, const int timeout_ms = 10000) {
    int pwm;
    int state;
    int ret;

    printf("test %s\n", tname);

    if (!test_load(fname)) {
        return 0;
    }

    // Wait until the firmware enters its main loop (it prints the AD/BT line
    // over the virtual terminal). This replaces fixed boot delays.
    if (!wait_firmware_loop(3, timeout_ms)) {
        printf("Failed to start firmware \n");
        test_end();
        return 0;
    }

    const int phase_timeout = 5000;

    for (int i = 0; i < 3; i++) {
        ret = wait_state_retry("set part[02].in[00] 1", "set part[02].in[00] 0", "get part[01].out[03]", 50, 1000000,
                               phase_timeout, &state);
        if (ret <= 0) {
            printf(ret < 0 ? "Error send rcmd \n" : "Failed in Button Test \n");
            test_end();
            return 0;
        }

        ret = wait_state_retry("set part[02].in[00] 0", "set part[02].in[00] 1", "get part[01].out[03]", -1000000, 150,
                               phase_timeout, &state);
        if (ret <= 0) {
            printf(ret < 0 ? "Error send rcmd \n" : "Failed in Button Test \n");
            test_end();
            return 0;
        }
    }

    for (int i = 0; i < 3; i++) {
        ret = wait_state_retry("set part[00].in[00] 0", NULL, "get part[01].out[01]", -1000000, 5, phase_timeout, &pwm);
        if (ret <= 0) {
            if (ret < 0)
                printf("Error send rcmd \n");
            else
                printf("Failed in PWM Test Set 0 Get %i\n", pwm);
            test_end();
            return 0;
        }

        ret = wait_state_retry("set part[00].in[00] 100", NULL, "get part[01].out[01]", 95, 105, phase_timeout, &pwm);
        if (ret <= 0) {
            if (ret < 0)
                printf("Error send rcmd \n");
            else
                printf("Failed in PWM Test Set 100 Get %i\n", pwm);
            test_end();
            return 0;
        }

        ret = wait_state_retry("set part[00].in[00] 200", NULL, "get part[01].out[01]", 195, 1000000, phase_timeout,
                               &pwm);
        if (ret <= 0) {
            if (ret < 0)
                printf("Error send rcmd \n");
            else
                printf("Failed in PWM Test Set 200 Get %i\n", pwm);
            test_end();
            return 0;
        }
    }

    return test_end();
}

static int test_IN_OUT_ESP32(void* arg) {
    return in_out_test("ADC, PWM, digital IO ESP32", "in_out/in_out_esp32.pzw", 12000);
}
register_test("IN/OUT ESP32", test_IN_OUT_ESP32, NULL);

static int test_IN_OUT_ESP32C3(void* arg) {
    return in_out_test("ADC, PWM, digital IO ESP32C3", "in_out/in_out_esp32c3.pzw", 20000);
}
register_test("IN/OUT ESP32C3", test_IN_OUT_ESP32C3, NULL);

static int test_IN_OUT_AVR(void* arg) {
    return in_out_test("ADC, PWM, digital IO AVR", "in_out/in_out_uno.pzw", 10000);
}
register_test("IN/OUT AVR", test_IN_OUT_AVR, NULL);

static int test_IN_OUT_STM32(void* arg) {
    return in_out_test("ADC, PWM, digital IO STM32", "in_out/in_out_stm32.pzw", 15000);
}
register_test("IN/OUT STM32", test_IN_OUT_STM32, NULL);

static int test_IN_OUT_PIC18F(void* arg) {
    return in_out_test("ADC, PWM, digital IO PIC18F", "in_out/in_out_pic18.pzw", 12000);
}
register_test("IN/OUT PIC18F", test_IN_OUT_PIC18F, NULL);

static int test_IN_OUT_PIC18FGP(void* arg) {
    return in_out_test("ADC, PWM, digital IO PIC18FGP", "in_out/in_out_pic18gp.pzw", 12000);
}
register_test("IN/OUT PIC18F GP", test_IN_OUT_PIC18FGP, NULL);
