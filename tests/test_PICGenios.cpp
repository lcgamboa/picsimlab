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
#include <time.h>
#include <unistd.h>

#include "tests.h"

#define RB1 2

static char LCD_L1[20];
static char LCD_L2[20];

static int ReadLCD(void) {
    if (!test_send_rcmd("get board.out[48]")) {
        printf("Error send rcmd \n");
        return 0;
    }
    strncpy(LCD_L1, test_get_cmd_resp() + 23, 16);
    strncpy(LCD_L2, test_get_cmd_resp() + 64, 16);
    return 1;
}

static unsigned int ssegdisp;

static int Read7Seg(void) {
    int val[4];

    if (!test_send_rcmd("info")) {
        printf("Error send rcmd \n");
        return 0;
    }

    if (!test_send_rcmd("get board.out[56]")) {
        printf("Error send rcmd \n");
        return 0;
    }
    sscanf(test_get_cmd_resp() + 19, "%i", &val[0]);

    if (!test_send_rcmd("get board.out[64]")) {
        printf("Error send rcmd \n");
        return 0;
    }
    sscanf(test_get_cmd_resp() + 19, "%i", &val[1]);

    if (!test_send_rcmd("get board.out[72]")) {
        printf("Error send rcmd \n");
        return 0;
    }
    sscanf(test_get_cmd_resp() + 19, "%i", &val[2]);

    if (!test_send_rcmd("get board.out[80]")) {
        printf("Error send rcmd \n");
        return 0;
    }
    sscanf(test_get_cmd_resp() + 19, "%i", &val[3]);

    ssegdisp = (val[0] * 1000) + (val[1] * 100) + (val[2] * 10) + (val[3]);
    return 1;
}

static int WaitLcd(const char* l1, const char* l2, int timeout_ms) {
    long long deadline = test_time_ms() + timeout_ms;

    do {
        if (!ReadLCD())
            return 0;
        if ((!l1 || strstr(LCD_L1, l1)) && (!l2 || strstr(LCD_L2, l2)))
            return 1;
        test_sleep_ms(10);
    } while (test_time_ms() < deadline);

    return 0;
}

static int WaitLcd16(const char* l1, const char* l2, int timeout_ms) {
    long long deadline = test_time_ms() + timeout_ms;

    do {
        if (!ReadLCD())
            return 0;
        if ((!l1 || !strncmp(LCD_L1, l1, 16)) && (!l2 || !strncmp(LCD_L2, l2, 16)))
            return 1;
        test_sleep_ms(10);
    } while (test_time_ms() < deadline);

    return 0;
}

static int Wait7Seg(unsigned int value, int timeout_ms) {
    long long deadline = test_time_ms() + timeout_ms;

    do {
        if (!Read7Seg())
            return 0;
        if (ssegdisp == value)
            return 1;
        test_sleep_ms(10);
    } while (test_time_ms() < deadline);

    return 0;
}

static int WaitTemp(float* temp, int offset, int timeout_ms) {
    long long deadline = test_time_ms() + timeout_ms;

    do {
        if (!ReadLCD())
            return 0;
        if (sscanf(LCD_L2 + offset, "%f", temp) == 1)
            return 1;
        test_sleep_ms(10);
    } while (test_time_ms() < deadline);

    return 0;
}

static int WaitSerialLine(const char* needle, int timeout_ms) {
    char line[256];
    long long deadline = test_time_ms() + timeout_ms;

    while (test_time_ms() < deadline) {
        if (test_serial_recv_str(line, sizeof(line), 100)) {
            if (!needle || strstr(line, needle))
                return 1;
        }
    }

    return 0;
}

static int test_picgenios(void* arg) {
    char cmd[256];
    char data, datar;

    printf("test PICGenios \n");

    if (!test_load("PICGenios/PICGenios.pzw")) {
        return 0;
    }

    // This firmware needs a fresh reset to start from its test menu.
    if (!test_send_rcmd("reset") || !WaitLcd("Turn off only", NULL, 5000)) {
        printf("Failed to start firmware\n");
        test_end();
        return 0;
    }

    char buff[256];

    if (!testPressButton(RB1)) {
        test_end();
        return 0;
    }
    // LCD test
    if (!WaitLcd16("   Test LCD L1  ", "   Test LCD L2  ", 3000)) {
        printf("Failed in LCD test\n");
        test_end();
        return 0;
    }

    if (!testPressButton(RB1)) {
        test_end();
        return 0;
    }
    // 7 segments
    if (!Wait7Seg(2222, 3000)) {
        printf("Failed in 7 segments test 1\n");
        test_end();
        return 0;
    }

    if (!testPressButton(RB1)) {
        test_end();
        return 0;
    }

    if (!Wait7Seg(8888, 3000)) {
        printf("Failed in 7 segments test 2\n");
        test_end();
        return 0;
    }

    if (!testPressButton(RB1)) {
        test_end();
        return 0;
    }

    // Test serial
    if (!WaitLcd("Test Serial", NULL, 3000)) {
        printf("Failed in serial test\n");
        test_end();
        return 0;
    }

    if (!test_serial_vt_init(0)) {
        printf("Error init vt \n");
        test_end();
        return 0;
    }
    // clear serial console
    while (test_serial_recv_str(buff, 256, 100)) {
    };

    if (!testPressButton(RB1)) {
        test_end();
        return 0;
    }

    if (!WaitSerialLine("Type!", 100)) {
        printf("Error on recv\n");
        test_end();
        return 0;
    }

    // Drain any remaining prompt bytes before the echo test.
    while (test_serial_recv_str(buff, 256, 100)) {
    }

    data = 'a';
    for (int i = 0; i < 16; i++) {
        test_serial_send(data);
        test_serial_recv_wait(&datar, 1000);

        if (data != datar) {
            printf("Failed Serial Test %c != %c\n", data, datar);
            test_end();
            return 0;
        }

        data++;
    }

    if (!test_serial_vt_end()) {
        printf("Error end vt \n");
        test_end();
        return 0;
    }

    // Test ADC 1
    for (int i = 0; i < 250; i += 50) {
        sprintf(cmd, "set board.in[21] %i", i);
        if (!test_send_rcmd(cmd)) {
            printf("Error send rcmd \n");
            test_end();
            return 0;
        }
        sprintf(cmd, "      %03.1fV      ", (50 * i / 200) / 10.0);
        if (!WaitLcd16(NULL, cmd, 5000)) {
            printf("Failed in ADC 1 test [%s] != [%s]\n", LCD_L2, cmd);
            test_end();
            return 0;
        }
    }

    if (!testPressButton(RB1)) {
        test_end();
        return 0;
    }

    // Test ADC2
    if (!WaitLcd("Test ADC (P2)", NULL, 3000)) {
        printf("Failed in ADC 2 test\n");
        test_end();
        return 0;
    }

    for (int i = 0; i < 250; i += 50) {
        sprintf(cmd, "set board.in[20] %i", i);
        if (!test_send_rcmd(cmd)) {
            printf("Error send rcmd \n");
            test_end();
            return 0;
        }
        sprintf(cmd, "      %03.1fV      ", (50 * i / 200) / 10.0);
        if (!WaitLcd16(NULL, cmd, 5000)) {
            printf("Failed in ADC 2 test [%s] != [%s]\n", LCD_L2, cmd);
            test_end();
            return 0;
        }
    }

    if (!testPressButton(RB1)) {
        test_end();
        return 0;
    }

    // Test TEMP
    float temp0, temph, tempc;

    if (!WaitLcd("Test TEMPERATURE", NULL, 3000) || !WaitTemp(&temp0, 5, 3000)) {
        printf("Failed in temperature test\n");
        test_end();
        return 0;
    }

    if (!testPressButton(RB1)) {
        test_end();
        return 0;
    }

    // Test heater
    if (!WaitLcd("Test Heater", NULL, 3000)) {
        printf("Failed in temperature test\n");
        test_end();
        return 0;
    }

    long long deadline = test_time_ms() + 10000;
    do {
        if (!WaitTemp(&temph, 5, 1000)) {
            printf("Failed in temperature test\n");
            test_end();
            return 0;
        }
        if (temph > temp0)
            break;
    } while (test_time_ms() < deadline);

    if (!testPressButton(RB1)) {
        test_end();
        return 0;
    }

    // Test Cooler
    if (!WaitLcd("Test Cooler", NULL, 3000)) {
        printf("Failed in temperature test\n");
        test_end();
        return 0;
    }

    deadline = test_time_ms() + 10000;
    do {
        if (!WaitTemp(&tempc, 2, 1000)) {
            printf("Failed in temperature test\n");
            test_end();
            return 0;
        }
        if (tempc < temph)
            break;
    } while (test_time_ms() < deadline);

    if ((temph <= temp0) || (tempc >= temph)) {
        printf("Failed in temperature test. t0=%4.1f  th=%4.1f, tc=%4.1f\n", temp0, temph, tempc);
        test_end();
        return 0;
    }

    if (!testPressButton(RB1)) {
        test_end();
        return 0;
    }

    // Test RTC
    struct tm dtime;
    time_t systime;

    if (!WaitLcd("RTC:", NULL, 5000)) {
        printf("Failed in RTC test\n");
        test_end();
        return 0;
    }

    int day = -1, month = -1, year = -1;
    deadline = test_time_ms() + 5000;
    do {
        if (!ReadLCD()) {
            test_end();
            return 0;
        }
        systime = time(NULL);
#ifdef _WIN_
        localtime_s(&dtime, &systime);
#else
        localtime_r(&systime, &dtime);
#endif
        if (sscanf(LCD_L1 + 5, "%d/%d/%d", &day, &month, &year) == 3) {
            if ((dtime.tm_mday == day) && ((dtime.tm_mon + 1) == month) && ((dtime.tm_year % 100) == year))
                break;
        }
        test_sleep_ms(20);
    } while (test_time_ms() < deadline);

    if ((dtime.tm_mday != day) || ((dtime.tm_mon + 1) != month) || ((dtime.tm_year % 100) != year)) {
        printf("Failed in %s [%02i/%02i/%02i != %02i/%02i/%02i] \n", LCD_L1, day, month, year, dtime.tm_mday,
               dtime.tm_mon + 1, dtime.tm_year);
        test_end();
        return 0;
    }

    if (!testPressButton(RB1, 0, 500)) {
        test_end();
        return 0;
    }

    // Test Keyboard
    if (!WaitLcd("Test Keyboard", NULL, 3000)) {
        printf("Failed in keyboard test\n");
        test_end();
        return 0;
    }

    for (int i = 0; i < 12; i++) {
        test_sleep_ms(100);

        if (!testPressButton(i + 8, 1, 100)) {
            test_end();
            return 0;
        }
    }

    if (!WaitLcd16(NULL, " 123456789:0<   ", 5000)) {
        printf("Failed in keyboard test [%s]\n", LCD_L2);
        test_end();
        return 0;
    }

    if (!testPressButton(RB1)) {
        test_end();
        return 0;
    }

    // Test EEPROM INT
    if (!WaitLcd("Test EEPROM INT", NULL, 3000)) {
        printf("Failed in EEPROM INT test\n");
        test_end();
        return 0;
    }

    if (!testPressButton(RB1)) {
        test_end();
        return 0;
    }

    if (!WaitLcd16(NULL, "       OK       ", 5000)) {
        printf("Failed in EEPROM INT test [%s]\n", LCD_L2);
        test_end();
        return 0;
    }

    if (!testPressButton(RB1)) {
        test_end();
        return 0;
    }

    // Test EEPROM EXT
    if (!WaitLcd("Test EEPROM EXT", NULL, 3000)) {
        printf("Failed in EEPROM EXT test\n");
        test_end();
        return 0;
    }

    if (!testPressButton(RB1)) {
        test_end();
        return 0;
    }

    if (!WaitLcd16(NULL, "       OK       ", 5000)) {
        printf("Failed in EEPROM EXT test [%s]\n", LCD_L2);
        test_end();
        return 0;
    }

    if (!testPressButton(RB1)) {
        test_end();
        return 0;
    }

    return test_end();
}

register_test("PICGenios", test_picgenios, NULL);
