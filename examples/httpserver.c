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

#include <inttypes.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <usefull_macros.h>

typedef struct{
    int help;
    int verbose;
    int localonly;
    char *port;
    char *logfile;
} parameters;

static parameters G = {
    .port = "8080",
};

static sl_option_t cmdlnopts[] = {
    {"help",        NO_ARGS,    NULL,   'h',    arg_int,    APTR(&G.help),      "show this help"},
    {"verbose",     NO_ARGS,    NULL,   'v',    arg_none,   APTR(&G.verbose),   "verbose level (each -v adds 1)"},
    {"port",        NEED_ARG,   NULL,   'p',    arg_string, APTR(&G.port),      "port or host:port to listen (default: 8080)"},
    {"local",       NO_ARGS,    NULL,   'L',    arg_int,    APTR(&G.localonly), "bind only to 127.0.0.1 (the same as '-p localhost:port')"},
    {"logfile",     NEED_ARG,   NULL,   'l',    arg_string, APTR(&G.logfile),   "log file name"},
    end_option
};

// Managed parameters with modification timestamps
static sl_sock_int_t counter = {.val = 0};
static sl_sock_double_t gain = {.val = 1.0};
static sl_sock_string_t label = {.val = "default", .len = 7};

#define NCHANNELS (4)
static double channels[NCHANNELS] = {0.0, 1.5, 3.3, 5.0};
static sl_sock_keyno_t ch_keyno = SL_SOCK_KEYNO_DEFAULT;

static bool isconnected = false;

void signals(int sig){
    if(sig){
        signal(sig, SIG_IGN);
        LOGERR("Exit with status %d", sig);
    }
    isconnected = false;
}

static void fmt_ts(double ts, char *buf, size_t len){
    if(ts <= 0.0){
        snprintf(buf, len, "never");
        return;
    }
    time_t sec = (time_t)ts;
    struct tm tm_buf;
    if(localtime_r(&sec, &tm_buf)){
        strftime(buf, len, "%H:%M:%S", &tm_buf);
    }else{
        snprintf(buf, len, "%.2f", ts);
    }
}

// Return full status report (works via HTTP GET/POST and raw TCP)
static sl_sock_hresult_e status_handler(sl_sock_t *client, _U_ sl_sock_hitem_t *item, _U_ const char *val){
    char buf[1024], t_cnt[32], t_gain[32], t_lbl[32];
    fmt_ts(counter.timestamp, t_cnt, sizeof(t_cnt));
    fmt_ts(gain.timestamp, t_gain, sizeof(t_gain));
    fmt_ts(label.timestamp, t_lbl, sizeof(t_lbl));
    int n = snprintf(buf, sizeof(buf),
        "Status report:\n"
        "  counter = %" PRId64 " (updated: %s)\n"
        "  gain    = %g (updated: %s)\n"
        "  label   = \"%s\" (updated: %s)\n"
        "  ch[0..3]= [%.2f, %.2f, %.2f, %.2f]\n",
        counter.val, t_cnt,
        gain.val, t_gain,
        label.val, t_lbl,
        channels[0], channels[1], channels[2], channels[3]);
    if(n > 0) sl_sock_sendstrmessage(client, buf);
    return RESULT_SILENCE;
}

// Indexed key handler: ch=val (all), ch0=val or ch[1]=val (single)
static sl_sock_hresult_e channel_handler(sl_sock_t *client, sl_sock_hitem_t *item, const char *val){
    char buf[256];
    int idx = sl_sock_keyno_check((sl_sock_keyno_t*)item->data);
    if(idx >= NCHANNELS) return RESULT_BADKEY;
    if(val){
        double v;
        if(!sl_str2d(&v, val)) return RESULT_BADVAL;
        if(idx < 0){
            for(int i = 0; i < NCHANNELS; ++i) channels[i] = v;
        }else{
            channels[idx] = v;
        }
        return RESULT_OK;
    }
    if(idx < 0){
        snprintf(buf, sizeof(buf), "ch = [%.3f, %.3f, %.3f, %.3f]\n",
                 channels[0], channels[1], channels[2], channels[3]);
    }else{
        snprintf(buf, sizeof(buf), "ch[%d] = %.3f\n", idx, channels[idx]);
    }
    sl_sock_sendstrmessage(client, buf);
    return RESULT_SILENCE;
}

static sl_sock_hresult_e def_handler(sl_sock_t *client, const char *str){
    sl_sock_sendstrmessage(client, "Unknown request: ");
    sl_sock_sendstrmessage(client, str);
    sl_sock_sendstrmessage(client, "\nTry help or status\n");
    return RESULT_SILENCE;
}

static sl_sock_hitem_t handlers[] = {
    {sl_comment, NULL, "HTTP/TCP server parameters:", NULL},
    {channel_handler,    "ch",      "get/set channel value (ch, ch0, ch[1])", &ch_keyno},
    {sl_sock_inthandler, "counter", "get/set integer counter", &counter},
    {sl_sock_dblhandler, "gain",    "get/set double gain",     &gain},
    {sl_sock_strhandler, "label",   "get/set string label",    &label},
    {status_handler,     "status",  "show full state with timestamps", NULL},
    {NULL, NULL, NULL, NULL}
};

int main(int argc, char **argv){
    sl_init();
    sl_parseargs(&argc, &argv, cmdlnopts);
    if(G.help) sl_showhelp(-1, cmdlnopts);

    sl_loglevel_e lvl = G.verbose + LOGLEVEL_ERR;
    if(lvl >= LOGLEVEL_AMOUNT) lvl = LOGLEVEL_AMOUNT - 1;
    if(G.logfile) OPENLOG(G.logfile, lvl, 1);

    sl_socktype_e stype = G.localonly ? SOCKT_NETLOCAL : SOCKT_NET;
    sl_sock_t *srv = sl_sock_run_server(stype, G.port, -1, handlers);
    if(!srv) ERRX("Can't start HTTP server on %s", G.port);
    if(!G.localonly){
        if(srv->type == SOCKT_NETLOCAL) G.localonly = 1;
    }
    char *col = strrchr(G.port, ':');
    if(col) G.port = col + 1;

    sl_sock_defmsghandler(srv, def_handler);

    signal(SIGTERM, signals);
    signal(SIGINT, signals);
    signal(SIGQUIT, signals);
    signal(SIGTSTP, SIG_IGN);
    signal(SIGHUP, signals);

    char hostname[1024];
    hostname[1023] = '\0';
    if(G.localonly) sprintf(hostname, "http://localhost:%s", G.port);
    else{
        if(gethostname(hostname, 1023)){
            ERR("gethostname()");
        }else{
            struct hostent* h;
            h = gethostbyname(hostname);
            if(h) snprintf(hostname, 1023, "http://%s:%s", h->h_name, G.port);
            else ERR("gethostbyname()");

        }
    }

    green("HTTP/TCP server listening on %s%s\n", G.localonly ? "127.0.0.1:" : ":", G.port);
    printf("Examples:\n"
           "  curl -4 \"%s/help\"\n"
           "  curl -4 \"%s/counter=42&gain=2.75&label=test+run&ch[2]=4.2\"\n"
           "  curl -4 \"%s/status\"\n"
           "  curl -4 -X POST -d \"counter=100&ch=1.1\" \"%s/\"\n",
           hostname, hostname, hostname, hostname);

    isconnected = true;
    while(srv && srv->connected && isconnected){
        if(!srv->rthread){
            WARNX("Server thread died");
            break;
        }
        usleep(100000);
    }

    sl_sock_delete(&srv);
    return 0;
}
