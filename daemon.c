/*
 * daemon.c - functions for running in background like a daemon
 *
 * Copyright 2013 Edward V. Emelianoff <eddy@sao.ru>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
 * MA 02110-1301, USA.
 */

#include <stdio.h>      // printf, fopen, ...
#include <unistd.h>     // getpid
#include <signal.h>
#include <stdio.h>      // perror
#include <sys/types.h>  // opendir
#include <dirent.h>     // opendir
#include <sys/stat.h>   // stat
#include <fcntl.h>      // fcntl
#include <stdlib.h>     // exit
#include <string.h>     // memset
#include "usefull_macros.h"

/**
 * @brief sl_getPSname - read process name from /proc/PID/cmdline
 * @param pid - PID of interesting process
 * @return filename or NULL if not found
 *      don't use this function twice for different names without copying
 *      its returning by strdup, because `name` contains in static array
 */
char *sl_getPSname(pid_t pid){
    static char name[PATH_MAX];
    char path[PATH_MAX];
    FILE *file;
    snprintf(path, PATH_MAX, PROC_BASE "/%d/comm", pid);
    file = fopen(path, "r");
    if(!file) return NULL; // there's no such file
    char *ret = NULL;
    if(fgets(name, PATH_MAX, file)){
        // Remove trailing newline
        name[strcspn(name, "\n")] = '\0';
        ret = name;
    }
    fclose(file);
    return ret;
}

/**
 * @brief sl_iffound_deflt - default action when running process found
 * @param pid - another process' pid
 *      Redefine this function for user action
 */
void WEAK sl_iffound_deflt(pid_t pid){
    fprintf(stderr, _("\nFound running process (pid=%d), exit.\n"), pid);
    exit(-1);
}

/**
 * check wether there is a same running process
 * exit if there is a running process or error
 * Checking have 2 steps:
 *      1) check pidfile and its owner (if you run a copy?)
 *      2) check /proc for executables with the same name (no/wrong pidfile)
 * @param selfname - deprecated, maybe remove in next versions
 * @param pidfilename - name of pidfile or NULL if none
 */
void sl_check4running(char _U_ *selfname, char *pidfilename){
    DIR *dir;
    pid_t pid = 0, self = getpid(); // get self PID
    if(!(dir = opendir(PROC_BASE))){ // open /proc directory
        ERR("opendir(%s)", PROC_BASE);
    }
    char *name = sl_getPSname(self);
    if(!name) ERR(_("Can't read self name"));
    char *myname = strdup(name);
    if(!myname) ERR("strdup(%s)", name);

    int found = 0;
    if(pidfilename){ // pidfile exists
        struct stat s_buf;
        if(stat(pidfilename, &s_buf) == 0){
            FILE *pidfile = fopen(pidfilename, "r");
            if(pidfile){
                if(fscanf(pidfile, "%d", &pid) == 1 && pid > 0){ // read PID of (possibly) running process
                    if((name = sl_getPSname(pid)) && strncmp(name, myname, 255) == 0)
                        found = pid;
                }
                fclose(pidfile);
            }
        }
    }
    // There is no pidfile or it consists a wrong record
    if(!found){
        struct dirent *de;
        while((de = readdir(dir))){ // scan /proc
            char *endp = NULL;
            long p = strtol(de->d_name, &endp, 10);
            if(!endp || *endp || p <= 0 || p == (long)getpid()) continue;
            if((name = sl_getPSname(pid)) && strncmp(name, myname, 255) == 0){
                found = (int) p;
                break;
            }
        }
    }
    closedir(dir);
    free(myname);

    if(found){
        sl_iffound_deflt(found);
        exit(1);
    }

    if(pidfilename){
        FILE *pidfile = fopen(pidfilename, "w");
        if(!pidfile) ERR(_("Can't open PID file"));
        fprintf(pidfile, "%d\n", (int)self); // write self PID to pidfile
        if(fclose(pidfile)) WARN(_("Can't close PID file"));
    }
}

/**
 * @brief sl_daemonize - prepare for daemonize:
 * - close stdin/out/err and reopen to /dev/null
 * - croot /
 * - umask(0)
 * - ignore SIGHUP
 * @return non-zero if failed
 */
int sl_daemonize(){
    if(setsid() < 0) return -1; // become session leader
    if(chdir("/")) return -1;
    umask(0);
    close(STDIN_FILENO);
    close(STDOUT_FILENO);
    close(STDERR_FILENO);
    int ofd = open("/dev/null", O_RDWR);
    if(ofd < 0) return -1;
    if(dup2(ofd, STDIN_FILENO) < 0) return -1;
    if(dup2(ofd, STDOUT_FILENO) < 0) return -1;
    if(dup2(ofd, STDERR_FILENO) < 0) return -1;
    if(ofd > STDERR_FILENO) close(ofd);
    if(SIG_ERR == signal(SIGHUP, SIG_IGN)) return -1;
    return 0;
}

/**
 * @brief sl_daemonize_fork - daemonize with fork: never use this function in daemons running by openrc etc.
 *        Use this function only BEFORE sl_check4running() or PID file would be wrong!
 * @return -1 if failed, 0 if all OK
 */
int sl_daemonize_fork(void){
    pid_t pid = fork();
    if(pid < 0) return -1;
    if(pid > 0) _exit(0);
    return sl_daemonize();
}
