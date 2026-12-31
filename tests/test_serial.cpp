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

static int test_serial(void* arg) {
    char ret;
    printf("test serial \n");

    if (!test_load("serial/serial_uno.pzw")) {
        return 0;
    }

    if (!test_serial_vt_init(0)) {
        printf("Error init vt \n");
        test_end();
        return 0;
    }

    char buff[256];
    // clear serial console
    while (test_serial_recv_str(buff, 256, 100)) {
    };

    const int total = 94;
    const int batch = 16;
    char data[total + 1];

    for (int i = 0; i < total; i++)
        data[i] = '!' + i;
    data[total] = 0;

    // Send in batches: the virtual terminal accepts a whole string per
    // command, avoiding one rcontrol round-trip per character.
    for (int pos = 0; pos < total; pos += batch) {
        int n = total - pos;
        char chunk[batch + 1];

        if (n > batch)
            n = batch;

        memcpy(chunk, data + pos, n);
        chunk[n] = 0;

        if (!test_serial_send_buf(chunk)) {
            printf("Error on send\n");
            test_end();
            return 0;
        }

        for (int i = 0; i < n; i++) {
            if (!test_serial_recv_wait(&ret, 500)) {
                printf("Error on recv\n");
                test_end();
                return 0;
            }
            // printf ("send %c -> %c \n", data[pos+i], ret);

            if (data[pos + i] != ret) {
                printf("Error on data value \n");
                test_end();
                return 0;
            }
        }
    }

    return test_end();
}

register_test("Uno Serial", test_serial, NULL);
