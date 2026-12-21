/*
 * This file is part of the Snippets project.
 * Copyright 2026 Edward V. Emelianov <edward.emelianoff@gmail.com>.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <usefull_macros.h>

static sl_tty_t *dev = NULL;

typedef struct{
    char *device;
    char *format;
    int speed;
    double timeout;
    int help;
} parameters;

static parameters G = {
    .device = "/dev/ttyUSB0",
    .format = "8N1",
    .speed = 115200,
    .timeout = 0.1,
};

static sl_option_t cmdlnopts[] = {
    {"help",    NO_ARGS,    NULL,   'h',    arg_int,    APTR(&G.help),      "show this help"},
    {"device",  NEED_ARG,   NULL,   'd',    arg_string, APTR(&G.device),    "serial device name (default: /dev/ttyUSB0)"},
    {"speed",   NEED_ARG,   NULL,   's',    arg_int,    APTR(&G.speed),     "baudrate (default: 115200)"},
    {"format",  NEED_ARG,   NULL,   'f',    arg_string, APTR(&G.format),    "frame format like 8N1, 7E2, 8O1 (default: 8N1)"},
    {"timeout", NEED_ARG,   NULL,   't',    arg_double, APTR(&G.timeout),   "read timeout in seconds (default: 0.1s)"},
    end_option
};

void signals(int sig){
    if(sig){
        signal(sig, SIG_IGN);
        DBG("Get signal %d, quit.\n", sig);
    }
    sl_tty_close(&dev);
    exit(sig);
}

int main(int argc, char **argv){
    sl_init();
    sl_parseargs(&argc, &argv, cmdlnopts);
    if(G.help) sl_showhelp(-1, cmdlnopts);

    dev = sl_tty_new(G.device, G.speed, 4096);
    if(!dev) ERRX("Can't create tty structure for %s", G.device);

    if(!sl_tty_setformat(dev, G.format)){
        sl_tty_close(&dev);
        ERRX("Invalid frame format '%s' (expected e.g. 8N1, 7E2)", G.format);
    }

    dev = sl_tty_open(dev, 1);
    if(!dev) ERRX("Can't open %s at %d baud (%s)", G.device, G.speed, G.format);

    if(sl_tty_tmout(dev, G.timeout * 1e6) < 0){
        WARNX("Failed to set read timeout %d", G.timeout);
    }

    signal(SIGTERM, signals);
    signal(SIGINT, signals);
    signal(SIGQUIT, signals);
    signal(SIGTSTP, SIG_IGN);
    signal(SIGHUP, signals);

    green("Listening %s (%d baud, %s, timeout %.1fs). Press Ctrl+C to quit.\n",
          G.device, G.speed, G.format, G.timeout);

    while(1){
        ssize_t r = sl_tty_read(dev);
        if(r < 0){
            WARNX("Device %s disconnected or read error", G.device);
            break;
        }
        if(r > 0){
            printf("Got %zd bytes: %s", r, dev->buf);
            if(dev->buf[r - 1] != '\n') printf("\n");
            fflush(stdout);
        }
    }

    signals(0);
    return 0;
}
