/* ########################################################################

   PICSimLab - Programmable IC Simulator Laboratory

   ########################################################################

   Copyright (c) : 2010-2026  Luis Claudio Gambôa Lopes <lcgamboa@yahoo.com>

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

// serial stuff
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#ifdef _WIN_
#include <conio.h>
#include <time.h>
#include <windows.h>
#else
#include <glob.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <termios.h>
#endif

#include "serial_port.h"

static char serial_error_msg[256] = "";

#ifndef _WIN_
static struct termios serial_old_tio;
static int serial_old_tio_valid = 0;
static serialfd_t serial_old_tio_fd = INVALID_SERIAL;
#endif

const char* serial_port_error(void) {
    return serial_error_msg;
}

static void serial_clear_error(void) {
    serial_error_msg[0] = 0;
}

// uart support ============================================================

int serial_port_open(serialfd_t* serialfd, const char* SERIALDEVICE) {
    if ((SERIALDEVICE == NULL) || (SERIALDEVICE[0] == 0)) {
        snprintf(serial_error_msg, sizeof(serial_error_msg), "Serial device not specified");
        return 0;
    }

#ifdef _WIN_
    char wserial[100];
    snprintf(wserial, 99, "\\\\.\\%s", SERIALDEVICE);
    *serialfd = CreateFile(wserial, GENERIC_READ | GENERIC_WRITE,
                           0,     // exclusive access
                           NULL,  // no security
                           OPEN_EXISTING,
                           0,      // no overlapped I/O
                           NULL);  // null template
    if (*serialfd == INVALID_SERIAL) {
        DWORD err = GetLastError();
        printf("PICSimLab: Error on Port Open %s: 0x%lX !\n", wserial, (unsigned long)err);
        snprintf(serial_error_msg, sizeof(serial_error_msg), "Error 0x%lX", (unsigned long)err);
        return 0;
    }
#else
    *serialfd = open(SERIALDEVICE, O_RDWR | O_NOCTTY | O_NONBLOCK);

    if (*serialfd == INVALID_SERIAL) {
        int err = errno;
        printf("PICSimLab: Error on Port Open %s! \n", SERIALDEVICE);
        fflush(stdout);
        perror(SERIALDEVICE);
        snprintf(serial_error_msg, sizeof(serial_error_msg), "%s", strerror(err));
        return 0;
    }

    /* Prevent another program/instance from opening the same port. */
    if (flock(*serialfd, LOCK_EX | LOCK_NB) != 0) {
        int err = errno;
        close(*serialfd);
        *serialfd = INVALID_SERIAL;
        snprintf(serial_error_msg, sizeof(serial_error_msg), "%s",
                 strerror((err == EWOULDBLOCK) ? EBUSY : err));
        return 0;
    }

    /* Set tty exclusive mode so open() from other processes fails with EBUSY. */
    if (ioctl(*serialfd, TIOCEXCL) != 0) {
        int err = errno;
        close(*serialfd);
        *serialfd = INVALID_SERIAL;
        snprintf(serial_error_msg, sizeof(serial_error_msg), "%s", strerror(err));
        return 0;
    }
    //  printf("Port Open:%s!\n",SERIALDEVICE);
#endif
    serial_clear_error();
    return 1;
}

int serial_port_close(serialfd_t* serialfd) {
    if (*serialfd != INVALID_SERIAL) {
#ifdef _WIN_
        CloseHandle(*serialfd);
#else
        if (serial_old_tio_valid && (serial_old_tio_fd == *serialfd)) {
            tcsetattr(*serialfd, TCSANOW, &serial_old_tio);
            serial_old_tio_valid = 0;
            serial_old_tio_fd = INVALID_SERIAL;
        }
        ioctl(*serialfd, TIOCNXCL);
        close(*serialfd);
#endif
        *serialfd = INVALID_SERIAL;
    }
    return 0;
}

int serial_port_cfg(serialfd_t serialfd, float serialexbaud) {
#ifdef _WIN_
    unsigned int BAUDRATE;
#else
    speed_t BAUDRATE;
#endif
    static const int baud_values[10] = {300, 600, 1200, 2400, 4800, 9600, 19200, 38400, 57600, 115200};
#ifndef _WIN_
    static const speed_t baud_consts[10] = {B300, B600, B1200, B2400, B4800, B9600, B19200, B38400, B57600, B115200};
#else
    static const unsigned int baud_consts[10] = {300, 600, 1200, 2400, 4800, 9600, 19200, 38400, 57600, 115200};
#endif
    int idx = (int)((serialexbaud / 300.0) + 0.5);
    int sel = 9;
    int serialbaud;

    if (idx <= 1)
        sel = 0;
    else if (idx <= 3)
        sel = 1;
    else if (idx <= 6)
        sel = 2;
    else if (idx <= 12)
        sel = 3;
    else if (idx <= 24)
        sel = 4;
    else if (idx <= 48)
        sel = 5;
    else if (idx <= 96)
        sel = 6;
    else if (idx <= 160)
        sel = 7;
    else if (idx <= 320)
        sel = 8;

    serialbaud = baud_values[sel];
    BAUDRATE = baud_consts[sel];

    if (serialfd == INVALID_SERIAL) {
        snprintf(serial_error_msg, sizeof(serial_error_msg), "Serial port not open");
        return -1;
    }

#ifdef _WIN_
    DCB dcb;
    COMMTIMEOUTS CommTimeouts;

    if (!GetCommState(serialfd, &dcb)) {
        snprintf(serial_error_msg, sizeof(serial_error_msg), "GetCommState error 0x%lX",
                 (unsigned long)GetLastError());
        return -1;
    }
    dcb.BaudRate = BAUDRATE;
    dcb.ByteSize = 8;
    dcb.Parity = NOPARITY;
    dcb.StopBits = ONESTOPBIT;
    dcb.fAbortOnError = TRUE;

    // set XON/XOFF
    dcb.fOutX = FALSE;  // XON/XOFF off for transmit
    dcb.fInX = FALSE;   // XON/XOFF off for receive
    // set RTSCTS
    dcb.fOutxCtsFlow = FALSE;  // turn off CTS flow control
    // dcb.fRtsControl = RTS_CONTROL_HANDSHAKE; //
    dcb.fRtsControl = RTS_CONTROL_DISABLE;  //
    // set DSRDTR
    dcb.fOutxDsrFlow = FALSE;  // turn off DSR flow control
    // dcb.fDtrControl = DTR_CONTROL_ENABLE; //
    dcb.fDtrControl = DTR_CONTROL_DISABLE;  //
                                            // dcb.fDtrControl = DTR_CONTROL_HANDSHAKE; //

    if (!SetCommState(serialfd, &dcb)) {
        snprintf(serial_error_msg, sizeof(serial_error_msg), "SetCommState error 0x%lX",
                 (unsigned long)GetLastError());
        return -1;
    }

    if (!GetCommTimeouts(serialfd, &CommTimeouts)) {
        snprintf(serial_error_msg, sizeof(serial_error_msg), "GetCommTimeouts error 0x%lX",
                 (unsigned long)GetLastError());
        return -1;
    }

    CommTimeouts.ReadIntervalTimeout = MAXDWORD;
    CommTimeouts.ReadTotalTimeoutConstant = 0;
    CommTimeouts.ReadTotalTimeoutMultiplier = 0;
    CommTimeouts.WriteTotalTimeoutConstant = 0;
    CommTimeouts.WriteTotalTimeoutMultiplier = 0;

    if (!SetCommTimeouts(serialfd, &CommTimeouts)) {
        snprintf(serial_error_msg, sizeof(serial_error_msg), "SetCommTimeouts error 0x%lX",
                 (unsigned long)GetLastError());
        return -1;
    }

    if (!EscapeCommFunction(serialfd, SETRTS)) {
        printf("PICSimLab: Warning: unable to set RTS on serial port: 0x%lX\n",
               (unsigned long)GetLastError());
    }

#else
    struct termios newtio;
    int cmd;

    if (!serial_old_tio_valid || (serial_old_tio_fd != serialfd)) {
        if (tcgetattr(serialfd, &serial_old_tio) != 0) {
            snprintf(serial_error_msg, sizeof(serial_error_msg), "%s", strerror(errno));
            return -1;
        }
        serial_old_tio_valid = 1;
        serial_old_tio_fd = serialfd;
    }

    memset(&newtio, 0, sizeof(newtio));
    newtio.c_cflag = BAUDRATE | CS8 | CLOCAL | CREAD;
    newtio.c_iflag = IGNPAR | IGNBRK;
    newtio.c_oflag = 0;

    /* set input mode (non-canonical, no echo,...) */
    newtio.c_lflag = 0;

    newtio.c_cc[VTIME] = 0; /* inter-character timer unused */
    newtio.c_cc[VMIN] = 1;  /* blocking read until 1 char received */

    if (tcflush(serialfd, TCIFLUSH) != 0) {
        snprintf(serial_error_msg, sizeof(serial_error_msg), "%s", strerror(errno));
        return -1;
    }

    if (tcsetattr(serialfd, TCSANOW, &newtio) != 0) {
        snprintf(serial_error_msg, sizeof(serial_error_msg), "%s", strerror(errno));
        return -1;
    }

    cmd = TIOCM_RTS;
    if (ioctl(serialfd, TIOCMBIS, &cmd) != 0) {
        printf("PICSimLab: Warning: unable to set RTS on serial port: %s\n", strerror(errno));
    }
#endif

    serial_clear_error();
    return serialbaud;
}

long serial_port_send_buff(serialfd_t serialfd, const unsigned char* data, unsigned int len) {
    if (serialfd == INVALID_SERIAL) {
        snprintf(serial_error_msg, sizeof(serial_error_msg), "Serial port not open");
        return -1;
    }
    if ((data == NULL) || (len == 0)) {
        return 0;
    }
#ifdef _WIN_
    unsigned long nbytes = 0;

    if (!WriteFile(serialfd, data, len, &nbytes, NULL)) {
        snprintf(serial_error_msg, sizeof(serial_error_msg), "Write error 0x%lX",
                 (unsigned long)GetLastError());
        return -1;
    }
    return (long)nbytes;
#else
    ssize_t nbytes = write(serialfd, data, len);

    if (nbytes < 0) {
        if ((errno == EAGAIN) || (errno == EWOULDBLOCK) || (errno == EINTR)) {
            return 0;
        }
        snprintf(serial_error_msg, sizeof(serial_error_msg), "%s", strerror(errno));
        return -1;
    }
    return (long)nbytes;
#endif
}

unsigned long serial_port_send(serialfd_t serialfd, unsigned char c) {
    long ret = serial_port_send_buff(serialfd, &c, 1);
    return (ret > 0) ? (unsigned long)ret : 0;
}

long serial_port_rec_buff(serialfd_t serialfd, unsigned char* data, unsigned int maxlen) {
    if (serialfd == INVALID_SERIAL) {
        snprintf(serial_error_msg, sizeof(serial_error_msg), "Serial port not open");
        return -1;
    }
    if ((data == NULL) || (maxlen == 0)) {
        return 0;
    }
#ifdef _WIN_
    unsigned long nbytes = 0;

    if (!ReadFile(serialfd, data, maxlen, &nbytes, NULL)) {
        snprintf(serial_error_msg, sizeof(serial_error_msg), "Read error 0x%lX",
                 (unsigned long)GetLastError());
        return -1;
    }
    return (long)nbytes;
#else
    ssize_t nbytes = read(serialfd, data, maxlen);

    if (nbytes > 0) {
        return (long)nbytes;
    }
    if (nbytes == 0) {
        /* O_NONBLOCK + VMIN=1: zero means EOF/hangup (no data is EAGAIN). */
        snprintf(serial_error_msg, sizeof(serial_error_msg), "Serial port closed by device");
        return -1;
    }
    if ((errno == EAGAIN) || (errno == EWOULDBLOCK) || (errno == EINTR)) {
        return 0;
    }
    snprintf(serial_error_msg, sizeof(serial_error_msg), "%s", strerror(errno));
    return -1;
#endif
}

unsigned long serial_port_rec(serialfd_t serialfd, unsigned char* c) {
    long ret = serial_port_rec_buff(serialfd, c, 1);
    return (ret > 0) ? (unsigned long)ret : 0;
}

unsigned long serial_port_rec_tout(serialfd_t serialfd, unsigned char* c) {
    unsigned int tout = 0;

    if (serialfd != INVALID_SERIAL) {
#ifdef _WIN_
        unsigned long nbytes;
        do {
            Sleep(1);
            ReadFile(serialfd, c, 1, &nbytes, NULL);
#else
        long nbytes;
        do {
            usleep(1000);
            nbytes = read(serialfd, c, 1);
            if (nbytes < 0)
                nbytes = 0;
#endif
            tout++;
        } while ((nbytes == 0) && (tout < 1000));
        return nbytes;
    } else
        return 0;
}

unsigned long serial_port_recbuff(serialfd_t serialfd, unsigned char* c) {
    return serial_port_rec(serialfd, c);
}

int serial_port_get_dsr(serialfd_t serialfd) {
    if (serialfd != INVALID_SERIAL) {
#ifdef _WIN_
        long unsigned int state;
        GetCommModemStatus(serialfd, &state);
        return (state & MS_DSR_ON);
#else
        int state;
        ioctl(serialfd, TIOCMGET, &state);
        return (state & TIOCM_DSR);
#endif
    }
    return 0;
}

char* serial_port_list(void) {
    char* resp = NULL;
#ifdef _WIN_
    unsigned int i = 0;
    int length;
    HKEY key;
    char *value, *data;
    DWORD max_value_len, max_data_size;
    DWORD value_len, data_size;
    DWORD type;
    int ret = 1;

    if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, "HARDWARE\\DEVICEMAP\\SERIALCOMM", 0, KEY_QUERY_VALUE, &key) !=
        ERROR_SUCCESS) {
        printf(" %i RegOpenKeyEx() failed\n", ret);
        return resp;
    }
    if (RegQueryInfoKey(key, NULL, NULL, NULL, NULL, NULL, NULL, NULL, &max_value_len, &max_data_size, NULL, NULL) !=
        ERROR_SUCCESS) {
        printf("%i RegQueryInfoKey() failed\n", ret);
        RegCloseKey(key);
        return resp;
    }
    if (!(value = (char*)malloc((max_value_len + 1)))) {
        printf(" %i Registry value malloc failed\n", ret);
        RegCloseKey(key);
        return resp;
    }
    if (!(data = (char*)malloc((max_data_size + 1)))) {
        printf("%i Registry data malloc failed\n", ret);
        free(value);
        RegCloseKey(key);
        return resp;
    }

    i = 0;
    length = 0;
    while (value_len = max_value_len + 1, data_size = max_data_size,
           RegEnumValue(key, i, value, &value_len, NULL, &type, (LPBYTE)data, &data_size) == ERROR_SUCCESS) {
        if (type == REG_SZ) {
            length += data_size;
        }
        i++;
    }

    if (length > 0) {
        resp = (char*)malloc(length + 1);
        if (!resp) {
            printf("Resp malloc failed\n");
            free(value);
            free(data);
            RegCloseKey(key);
            return resp;
        }

        resp[0] = 0;
        i = 0;

        while (value_len = max_value_len + 1, data_size = max_data_size,
               RegEnumValue(key, i, value, &value_len, NULL, &type, (LPBYTE)data, &data_size) == ERROR_SUCCESS) {
            if (type == REG_SZ) {
                strcat(resp, data);
                strcat(resp, ",");
            }
            i++;
        }
    }

    free(data);
    free(value);
    RegCloseKey(key);

#else
#if defined(__APPLE__)
    static const char* patterns[] = {"/dev/cu.*", "/dev/tty.usbserial*", "/dev/tty.usbmodem*"};
#else
    static const char* patterns[] = {"/dev/ttyS*",       "/dev/ttyUSB*", "/dev/ttyACM*",
                                     "/dev/ttyAMA*",     "/dev/rfcomm*", "/dev/tnt*",
                                     "/dev/serial/by-id/*"};
#endif
    std::string list;

    for (size_t p = 0; p < (sizeof(patterns) / sizeof(patterns[0])); p++) {
        glob_t globbuf;
        int ret = glob(patterns[p], 0, NULL, &globbuf);
        if (ret == 0) {
            for (size_t i = 0; i < globbuf.gl_pathc; i++) {
                list += globbuf.gl_pathv[i];
                list += ',';
            }
            globfree(&globbuf);
        } else if (ret != GLOB_NOMATCH) {
            printf("glob error %i\n", ret);
        }
    }

    if (!list.empty()) {
        resp = (char*)malloc(list.size() + 1);
        if (resp) {
            memcpy(resp, list.c_str(), list.size() + 1);
        } else {
            printf("Resp malloc failed\n");
        }
    }

#endif

    return resp;
}
