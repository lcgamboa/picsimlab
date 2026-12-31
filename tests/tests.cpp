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

#ifndef _WIN_
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/un.h>
#else
#include <winsock2.h>
#include <ws2tcpip.h>
#define SHUT_RDWR SD_BOTH
#define MSG_NOSIGNAL 0
#endif
// system headers independent
#include <errno.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "serial.h"
#include "tests.h"

// #define USE_SERIAL

static int sockfd = -1;
static char buff[8192];
static struct sockaddr_in servaddr;
static int server_reconnects = 0;

// static void setblock(int sock_descriptor);
static void setnblock(int sock_descriptor);

typedef struct {
    char name[30];
    test_run_func trun;
    void* arg;
    int result;
    double cpu_time;
    double clock_time;
} test_desc;

static test_desc tests_list[MAX_TESTS];

static int NUM_TESTS = 0;

static cserial serial;

static char pexe[256];

static int vtnumber = -1;

int main(int argc, char** argv) {
#ifdef USE_SERIAL
    if ((argc < 3) || ((argc > 4))) {
        printf("use: %s picsimlab_executable serial_port [test number]\n", argv[0]);
#else
    if ((argc < 2) || ((argc > 3))) {
        printf("use: %s picsimlab_executable [test number]\n", argv[0]);
        vtnumber = 0;
#endif
        for (int i = 0; i < NUM_TESTS; i++) {
            printf("%02i: %-25s\n", i, tests_list[i].name);
        }
        return -1;
    }

    if (!test_file_exist(argv[1])) {
        printf("Picsimlab executable \"%s\" not found! \n", argv[1]);
        return -1;
    }
    strncpy(pexe, argv[1], 255);

#ifdef USE_SERIAL
    if (!serial.Open(argv[2])) {
        printf("Serial port \"%s\" can't be open! \n", argv[2]);
        return -1;
    }
    serial.Config(9600);
#endif

    int FIRSTTEST = 0;

#ifdef USE_SERIAL
    if (argc == 4) {
        sscanf(argv[3], "%d", &FIRSTTEST);
#else
    if (argc == 3) {
        sscanf(argv[2], "%d", &FIRSTTEST);
#endif
        if ((FIRSTTEST < 0) || (FIRSTTEST >= NUM_TESTS)) {
            printf("Test number invalid [%i]! Valid tests numbers 0 to %i\n", FIRSTTEST, NUM_TESTS - 1);
            return -1;
        }
        NUM_TESTS = 1;
    }

    for (int i = FIRSTTEST; i < (FIRSTTEST + NUM_TESTS); i++) {
        clock_t cpu_start = clock();
        struct timespec clk_start;
        timespec_get(&clk_start, TIME_UTC);
        printf("======== test[%02i]: %-25s ==============\n", i, tests_list[i].name);
        tests_list[i].result = tests_list[i].trun(tests_list[i].arg);
        clock_t cpu_stop = clock();
        struct timespec clk_stop;
        timespec_get(&clk_stop, TIME_UTC);
        tests_list[i].cpu_time = (double)(cpu_stop - cpu_start) / CLOCKS_PER_SEC;
        tests_list[i].clock_time = (clk_stop.tv_sec - clk_start.tv_sec) + (clk_stop.tv_nsec - clk_start.tv_nsec) / 1e9;
        printf("Result: %s \tcpu=%6.3fs clk=%6.3fs \n",
               (tests_list[i].result ? "\033[1;32m Success\033[0m" : "\033[1;31m Fail\033[0m"), tests_list[i].cpu_time,
               tests_list[i].clock_time);
    }

    double cpu_total = 0;
    double clock_total = 0;
    printf("\n\n======== Results ==============\n");
    for (int i = FIRSTTEST; i < (FIRSTTEST + NUM_TESTS); i++) {
        printf("test[%02i]: %-25s : %s \tcpu=%6.3fs clk=%6.3fs \n", i, tests_list[i].name,
               (tests_list[i].result ? "\033[1;32m Success\033[0m" : "\033[1;31m Fail\033[0m"), tests_list[i].cpu_time,
               tests_list[i].clock_time);
        cpu_total += tests_list[i].cpu_time;
        clock_total += tests_list[i].clock_time;
    }
    printf("Total \tcpu=%6.3fs clk=%6.3fs \n", cpu_total, clock_total);

#ifdef USE_SERIAL
    serial.Close();
#endif
    return 0;
}

void test_register(const char* name, test_run_func trun, void* arg) {
    strncpy(tests_list[NUM_TESTS].name, name, 25);
    tests_list[NUM_TESTS].trun = trun;
    tests_list[NUM_TESTS].arg = arg;
    tests_list[NUM_TESTS].result = 0;

    NUM_TESTS++;
}

static int socket_last_error(void) {
#ifdef _WIN_
    return WSAGetLastError();
#else
    return errno;
#endif
}

static void socket_set_last_error(int err) {
#ifdef _WIN_
    WSASetLastError(err);
#else
    errno = err;
#endif
}

static int connect_in_progress(int err) {
#ifdef _WIN_
    return (err == WSAEWOULDBLOCK || err == WSAEINPROGRESS || err == WSAEALREADY);
#else
    return (err == EINPROGRESS || err == EALREADY || err == EINTR);
#endif
}

static int connect_interrupted(int err) {
#ifdef _WIN_
    return (err == WSAEINTR);
#else
    return (err == EINTR);
#endif
}

static int connect_refused(int err) {
#ifdef _WIN_
    return (err == WSAECONNREFUSED);
#else
    return (err == ECONNREFUSED);
#endif
}

static int connect_timeout_error(void) {
#ifdef _WIN_
    return WSAETIMEDOUT;
#else
    return ETIMEDOUT;
#endif
}

static long long current_time_ms(void) {
#ifdef _WIN_
    return (long long)GetTickCount64();
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000 + (long long)ts.tv_nsec / 1000000;
#endif
}

static void sleep_ms(int ms) {
#ifdef _WIN_
    Sleep(ms);
#else
    usleep(ms * 1000);
#endif
}

long long test_time_ms(void) {
    return current_time_ms();
}

void test_sleep_ms(int ms) {
    sleep_ms(ms);
}

static int socket_would_block(int err) {
#ifdef _WIN_
    return (err == WSAEWOULDBLOCK);
#else
    return (err == EAGAIN || err == EWOULDBLOCK || err == EINTR);
#endif
}

static int connection_lost(int err) {
#ifdef _WIN_
    return (err == WSAECONNRESET || err == WSAECONNABORTED || err == WSAENOTCONN || err == WSAESHUTDOWN);
#else
    return (err == ECONNRESET || err == ECONNABORTED || err == ENOTCONN || err == EPIPE);
#endif
}

static int set_nonblocking(int fd, int nonblock) {
#ifdef _WIN_
    u_long mode = nonblock ? 1 : 0;
    return ioctlsocket(fd, FIONBIO, &mode);
#else
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0)
        return -1;
    if (nonblock)
        flags |= O_NONBLOCK;
    else
        flags &= ~O_NONBLOCK;
    return fcntl(fd, F_SETFL, flags);
#endif
}

int connect_with_timeout(const struct sockaddr* addr, socklen_t addrlen, int timeout_ms) {
    long long deadline = current_time_ms() + timeout_ms;

    for (;;) {
        // A socket can't be reused after a failed connect (Linux returns
        // ECONNABORTED), so create a fresh one for every attempt.
        int fd = socket(addr->sa_family, SOCK_STREAM, 0);
        if (fd < 0)
            return -1;

        if (set_nonblocking(fd, 1) != 0) {
            close(fd);
            return -1;
        }

        int err;

        if (connect(fd, addr, addrlen) == 0) {
            set_nonblocking(fd, 0);
            return fd;
        }

        err = socket_last_error();

        if (connect_in_progress(err)) {
            fd_set wfds, efds;
            FD_ZERO(&wfds);
            FD_ZERO(&efds);
            FD_SET(fd, &wfds);
            FD_SET(fd, &efds);  // Important on Windows to detect connect failure

            long long remaining = deadline - current_time_ms();
            if (remaining <= 0) {
                socket_set_last_error(connect_timeout_error());
                close(fd);
                return -1;
            }

            struct timeval tv;
            tv.tv_sec = remaining / 1000;
            tv.tv_usec = (remaining % 1000) * 1000;

            int res = select((int)fd + 1, NULL, &wfds, &efds, &tv);
            if (res == 0) {
                socket_set_last_error(connect_timeout_error());
                close(fd);
                return -1;
            }
            if (res < 0) {
                err = socket_last_error();
                close(fd);
                if (connect_interrupted(err))
                    continue;
                return -1;
            }

            int so_error = 0;
            socklen_t len = sizeof(so_error);
            if (getsockopt(fd, SOL_SOCKET, SO_ERROR, (char*)&so_error, &len) < 0) {
                close(fd);
                return -1;
            }

            if (so_error == 0) {
                set_nonblocking(fd, 0);
                return fd;
            }

            err = so_error;
        }

        socket_set_last_error(err);
        close(fd);

        if (!connect_refused(err))
            return -1;

        // The server isn't listening yet (picsimlab is still starting),
        // so retry until the timeout expires.
        long long remaining = deadline - current_time_ms();
        if (remaining <= 0) {
            socket_set_last_error(connect_timeout_error());
            return -1;
        }
        sleep_ms((remaining < 50) ? (int)remaining : 50);
    }
}

static int connect_server(void) {
    if (sockfd >= 0) {
        close(sockfd);
        sockfd = -1;
    }

    sockfd = connect_with_timeout((struct sockaddr*)&servaddr, sizeof(servaddr), 5000);
    if (sockfd < 0)
        return 0;

    // Consume the welcome banner so command replies start cleanly.
    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(sockfd, &rfds);
    struct timeval tv;
    tv.tv_sec = 1;
    tv.tv_usec = 0;
    if (select((int)sockfd + 1, &rfds, NULL, NULL, &tv) > 0)
        recv(sockfd, buff, sizeof(buff), 0);

    setnblock(sockfd);
    return 1;
}

static int wait_server_ready(void) {
    // PICSimLab opens the remote control port before it finishes loading the
    // workspace. If a restart happens, the connection is closed and a new
    // server is started; reconnect in that case.
    long long deadline = current_time_ms() + 300;
    while (current_time_ms() < deadline) {
        if (sockfd < 0)
            return connect_server();

        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(sockfd, &rfds);
        struct timeval tv;
        tv.tv_sec = 0;
        tv.tv_usec = 10000;

        int res = select((int)sockfd + 1, &rfds, NULL, NULL, &tv);
        if (res < 0) {
            if (socket_would_block(socket_last_error()))
                continue;
            return 0;
        }
        if (res == 0)
            continue;

        char c;
        int n = recv(sockfd, &c, 1, MSG_PEEK);
        if (n == 0)
            return connect_server();
        if (n < 0) {
            if (socket_would_block(socket_last_error()))
                continue;
            return connect_server();
        }

        // Discard pending data (normally the connection banner).
        recv(sockfd, buff, sizeof(buff), 0);
    }
    return 1;
}

// Build a signature with only the static parts of the "info" output (board,
// processor, clock, spare-parts setting and spare part names). Dynamic values
// such as pin/LCD states are ignored.
static void info_signature(const char* info, char* sig, int sigsize) {
    int used = 0;
    const char* p = info;

    sig[0] = 0;

    while (*p && (used < (sigsize - 1))) {
        const char* end = strchr(p, '\n');
        int len = end ? (int)(end - p) : (int)strlen(p);
        int keep = 0;

        if (!strncmp(p, "Board:", 6) || !strncmp(p, "Processor:", 10) || !strncmp(p, "Frequency:", 10) ||
            !strncmp(p, "Use Spare:", 10))
            keep = 1;
        else if ((len > 7) && (p[0] == ' ') && (p[1] == ' ') && !strncmp(p + 2, "part[", 5) && (memchr(p, ':', len)))
            keep = 1;

        if (keep) {
            if ((used + len + 2) >= sigsize)
                len = sigsize - used - 2;
            memcpy(sig + used, p, len);
            used += len;
            sig[used++] = '\n';
            sig[used] = 0;
        }

        if (!end)
            break;
        p = end + 1;
    }
}

static int wait_setup_ready(void) {
    static char prev[4096];
    char sig[4096];
    long long stable_since = 0;
    long long deadline = current_time_ms() + 15000;

    prev[0] = 0;

    for (;;) {
        if (!test_send_rcmd("info"))
            return 0;

        info_signature(test_get_cmd_resp(), sig, sizeof(sig));

        long long now = current_time_ms();
        if ((prev[0] == 0) || strcmp(prev, sig)) {
            strncpy(prev, sig, sizeof(prev) - 1);
            prev[sizeof(prev) - 1] = 0;
            stable_since = now;
        } else if ((now - stable_since) >= 150) {
            return 1;
        }

        if (now >= deadline)
            return 0;

        sleep_ms(20);
    }
}

static unsigned short get_remotec_port(void) {
    // PICSimLab stores the remote control base port in its user config.
    const unsigned short default_port = 5000;
    const char* home = getenv("HOME");
#ifdef _WIN_
    if (!home)
        home = getenv("USERPROFILE");
#endif
    if (!home)
        return default_port;

    char fname[512];
    snprintf(fname, sizeof(fname), "%s/.picsimlab/picsimlab.ini", home);

    FILE* file = fopen(fname, "r");
    if (!file)
        return default_port;

    unsigned short port = default_port;
    char line[512];
    while (fgets(line, sizeof(line), file)) {
        char* key = strstr(line, "picsimlab_remotecp");
        if (!key)
            continue;

        char* value = strchr(key, '=');
        if (!value)
            break;

        value++;
        while (*value && (*value < '0' || *value > '9'))
            value++;

        int v = atoi(value);
        if ((v > 0) && (v <= 65535))
            port = (unsigned short)v;
        break;
    }
    fclose(file);

    return port;
}

int test_load(const char* fname) {
    char cmd[512];

    if (!test_file_exist(fname)) {
        printf("File not found %s\n", fname);
        return 0;
    }

    if (strstr(pexe, ".exe")) {
        sprintf(cmd, "wine %s %s &", pexe, fname);
        system(cmd);
        // sleep(10);  // wait
    } else {
        sprintf(cmd, "%s %s &", pexe, fname);
        system(cmd);
        // sleep(1);  // wait
    }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = inet_addr("127.0.0.1");
    servaddr.sin_port = htons(get_remotec_port());

    // The board is already reset during PICSimLab startup, so no extra reset
    // is needed here. If the server restarts while loading the workspace,
    // wait for the new instance and reconnect.
    if (!connect_server() || !wait_server_ready() || !wait_setup_ready()) {
#ifdef _WIN_
        printf("connect error number: %i \n", WSAGetLastError());
#else
        printf("connect error : %s \n", strerror(errno));
#endif
        exit(1);
    }

    vtnumber = -1;

    return 1;
}

int test_end() {
    test_send_rcmd("exit");
    close(sockfd);
    // sleep(2);
    return 1;
}

// serial support

#define VTBSIZE 400

static int vtcount = 0;
static char vtbuffer[VTBSIZE];

int test_serial_vt_init(int partnum) {
    char cmd[256];
    vtnumber = partnum;

    if (vtnumber >= 0) {
        sprintf(cmd, "set part[%02i].in[00] 129", vtnumber);
        return test_send_rcmd_ready(cmd);
    }
    return 1;
}

int test_serial_vt_end(void) {
    if (vtnumber >= 0) {
        char cmd[256];
        sprintf(cmd, "set part[%02i].in[00] 128", vtnumber);
        return test_send_rcmd(cmd);
    }
    return 1;
}

int test_serial_send(const char data) {
    if (vtnumber >= 0) {
        char buff[256];

        sprintf(buff, "set part[%02i].in[01] %c", vtnumber, data);

        return test_send_rcmd(buff);
    } else {
        return serial.Send(data);
    }
}

int test_serial_send_buf(const char* data) {
    if (vtnumber >= 0) {
        char buff[512];

        snprintf(buff, sizeof(buff), "set part[%02i].in[01] %s", vtnumber, data);

        return test_send_rcmd(buff);
    } else {
        for (const char* p = data; *p; p++) {
            if (!serial.Send(*p))
                return 0;
        }
        return 1;
    }
}

int test_serial_recv(char* data) {
    if (vtnumber >= 0) {
        if (!vtcount) {
            char buff[256];

            sprintf(buff, "get part[%02i].out[05]", vtnumber);
            if (!test_send_rcmd(buff)) {
                return 0;
            }

            char* resp = test_get_cmd_resp();
            int lenght = 0;
            int len = strlen(resp);

            // Only parse a valid VT reply; a short/ERROR reply used to make
            // this copy overflow vtbuffer.
            if ((strncmp(resp, "part[", 5) == 0) && (len > 32) && (sscanf(resp + 27, "%i", &lenght) == 1) &&
                (lenght > 0) && (lenght < VTBSIZE) && ((32 + lenght) <= len)) {
                strncpy(vtbuffer, resp + 32, lenght);
                vtcount = lenght;
                vtbuffer[vtcount] = 0;
            }
        }

        if (vtcount) {
            *data = vtbuffer[0];
            for (int i = 0; i < vtcount; i++) {
                vtbuffer[i] = vtbuffer[i + 1];
            }
            vtcount--;
            return 1;
        }

        return 0;
    } else {
        return serial.Receive((unsigned char*)data);
    }
}

int test_serial_recv_wait(char* data, const int timeout) {
    int ret = 0;
    int t = 0;
    do {
        ret = test_serial_recv(data);
        if (vtnumber >= 0) {
            t += 10;
            usleep(1000);
        } else {
            usleep(1000);
            t++;
        }
    } while ((!ret) && (t < timeout));

    return ret;
}

int test_serial_recv_str(char* data, const int size, const int timeout) {
    int i = 0;

    int ret = 0;

    while ((ret = test_serial_recv_wait(&data[i], timeout))) {
        if (data[i] == '\n') {
            data[i] = 0;
            break;
        }

        i++;
        if (i >= size) {
            data[size - 1] = 0;
            break;
        }
    }

    return ret;
}

// rcontrol

int test_send_rcmd(const char* message) {
    long long deadline = current_time_ms() + 5000;

    for (;;) {
        if (sockfd < 0) {
            if ((server_reconnects >= 10) || (current_time_ms() >= deadline))
                return 0;
            server_reconnects++;
            if (!connect_server())
                return 0;
        }

        int n = snprintf(buff, sizeof(buff), "%s\r\n", message);
        if ((n <= 0) || (n >= (int)sizeof(buff)))
            return 0;

        if (send(sockfd, buff, n, MSG_NOSIGNAL) != n) {
            int err = socket_last_error();
            if (connection_lost(err)) {
                close(sockfd);
                sockfd = -1;
                if (current_time_ms() >= deadline)
                    return 0;
                sleep_ms(1);
                continue;
            }
            printf("send error : %s \n", strerror(errno));
            close(sockfd);
            exit(-1);
        }

        int bp = 0;
        buff[0] = 0;
        int lost = 0;

        do {
            int space = (int)sizeof(buff) - bp - 1;
            int chunk = (space < 100) ? space : 100;

            if (chunk <= 0) {
                printf("response too long for '%s' \n", message);
                return 0;
            }

            if ((n = recv(sockfd, buff + bp, chunk, 0)) > 0) {
                bp += n;
                buff[bp] = 0;
                // printf ("%c", buff[bp-1]);
            } else if (n == 0) {
                lost = 1;
                break;
            } else {
                int err = socket_last_error();
                if (connection_lost(err)) {
                    lost = 1;
                    break;
                }
                if (!socket_would_block(err)) {
                    printf("send error : %s \n", strerror(errno));
                    close(sockfd);
                    exit(-1);
                }
                // Avoid a busy loop while waiting for the response.
                sleep_ms(1);
            }

        }

        while (((bp < 5) || (strcmp(&buff[bp - 5], "Ok\r\n>"))) &&
               ((bp < 8) || strcmp(&buff[bp - 8], "ERROR\r\n>")) && (current_time_ms() < deadline));

        if (!lost && (((bp >= 5) && !strcmp(&buff[bp - 5], "Ok\r\n>")) ||
                      ((bp >= 8) && !strcmp(&buff[bp - 8], "ERROR\r\n>")))) {
            server_reconnects = 0;
            return bp;
        }

        if (current_time_ms() >= deadline) {
            printf("timeout waiting response for '%s' \n", message);
            return 0;
        }

        // The server restarted while the command was in flight: reconnect and
        // send it again.
        close(sockfd);
        sockfd = -1;
        sleep_ms(1);
    }
}

char* test_get_cmd_resp(void) {
    return buff;
}

int test_wait_output(const char* cmd, int min, int max, int timeout_ms, int* value) {
    long long deadline = test_time_ms() + timeout_ms;

    for (;;) {
        if (!test_send_rcmd(cmd))
            return -1;

        int v = 0;
        char* value_str = strrchr(test_get_cmd_resp(), '=');
        if (value_str)
            sscanf(value_str + 1, "%i", &v);
        if (value)
            *value = v;

        if ((v >= min) && (v <= max))
            return 1;

        if (test_time_ms() >= deadline)
            return 0;

        test_sleep_ms(5);
    }
}

int test_send_rcmd_ready(const char* message, int timeout_ms) {
    long long deadline = test_time_ms() + timeout_ms;

    for (;;) {
        int n = test_send_rcmd(message);
        if (!n)
            return 0;

        char* resp = test_get_cmd_resp();
        int len = strlen(resp);
        if ((len >= 5) && !strcmp(resp + len - 5, "Ok\r\n>"))
            return n;

        if (test_time_ms() >= deadline)
            return 0;

        test_sleep_ms(10);
    }
}

#ifdef _WIN32
WORD wVersionRequested = 2;
WSADATA wsaData;

__attribute__((constructor)) static void initialize_socket(void) {
    WSAStartup(wVersionRequested, &wsaData);
    if (wsaData.wVersion != wVersionRequested) {
        fprintf(stderr, "\n Wrong version\n");
        return;
    }
}

__attribute__((destructor)) static void finalize_socket(void) {
    WSACleanup();
}
#endif

void setnblock(int sock_descriptor) {
#ifndef _WIN_
    int flags;
    // Set socket to non-blocking

    if ((flags = fcntl(sock_descriptor, F_GETFL, 0)) < 0) {
        // Handle error
        // printf("Error fcntl nblock !!!!!!!\n");
    }

    if (fcntl(sock_descriptor, F_SETFL, flags | O_NONBLOCK) < 0) {
        // Handle error
        // printf("Error fcntl nblock !!!!!!!\n");
    }
#else

    unsigned long iMode = 1;
    ioctlsocket(sock_descriptor, FIONBIO, &iMode);
#endif
}

/*
void
setblock(int sock_descriptor)
{
#ifndef _WIN_
int flags;
// Set socket to blocking

if ((flags = fcntl (sock_descriptor, F_GETFL, 0)) < 0)
{
// Handle error
//printf("Error fcntl block !!!!!!!\n");
}


if (fcntl (sock_descriptor, F_SETFL, flags & (~O_NONBLOCK)) < 0)
{
// Handle error
//printf("Error fcntl block !!!!!!!\n");
}
#else
unsigned long iMode = 0;
ioctlsocket (sock_descriptor, FIONBIO, &iMode);
#endif
}
 */

int test_file_exist(const char* fname) {
    struct stat sb;

    sb.st_mode = 0;

    stat(fname, &sb);

    return S_ISREG(sb.st_mode);
}

int testPressButton(const int key, const int down, const int tout) {
    char cmd[256];
    sprintf(cmd, "set board.in[%02i] %i", key, down);
    if (!test_send_rcmd(cmd)) {
        printf("Error send rcmd \n");
        return 0;
    }
    usleep(tout * 1000);
    sprintf(cmd, "set board.in[%02i] %i", key, !down);
    if (!test_send_rcmd(cmd)) {
        printf("Error send rcmd \n");
        return 0;
    }
    usleep(tout * 1000);
    return 1;
}
