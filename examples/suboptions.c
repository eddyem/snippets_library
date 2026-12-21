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

#include <stdio.h>
#include <string.h>
#include <usefull_macros.h>

typedef struct{
    int width;
    int height;
    int autoexp;
    double gain;
    float gamma;
    char *name;
} cam_cfg_t;

typedef struct{
    int min_val;
    int max_val;
    int isset;
} range_t;

typedef struct{
    int help;
    char *cam_str;
} parameters;

static parameters G = {0};
static range_t range = {.min_val = 0, .max_val = 100, .isset = 0};

static cam_cfg_t cam = {
    .width = 640,
    .height = 480,
    .autoexp = 0,
    .gain = 1.0,
    .gamma = 1.0f,
    .name = NULL,
};

// Suboptions table for --camera="..."
static sl_suboption_t cam_subopts[] = {
    {"width",   NEED_ARG,   arg_int,    APTR(&cam.width)},
    {"height",  NEED_ARG,   arg_int,    APTR(&cam.height)},
    {"gain",    NEED_ARG,   arg_double, APTR(&cam.gain)},
    {"gamma",   NEED_ARG,   arg_float,  APTR(&cam.gamma)},
    {"name",    NEED_ARG,   arg_string, APTR(&cam.name)},
    {"autoexp", NO_ARGS,    arg_none,   APTR(&cam.autoexp)},
    end_suboption
};

// Custom parser function for arg_function: accepts "N" or "MIN..MAX"
// Signature: int fn(const char *arg)
static int parse_range(const char *arg){
    FNAME();
    if(!arg) return FALSE;
    DBG("`parse_range` with arg='%s'", arg);
    const char *dots = strstr(arg, "..");
    if(!dots){
        long long v;
        if(!sl_str2ll(&v, arg)) return FALSE;
        range.min_val = range.max_val = (int)v;
        range.isset = 1;
        return TRUE;
    }
    char left[64];
    size_t l = (size_t)(dots - arg);
    if(l == 0 || l >= sizeof(left)) return FALSE;
    memcpy(left, arg, l);
    left[l] = '\0';
    long long vmin, vmax;
    if(!sl_str2ll(&vmin, left) || !sl_str2ll(&vmax, dots + 2)) return FALSE;
    if(vmin > vmax){
        WARNX("Range min (%lld) > max (%lld)", vmin, vmax);
        return FALSE;
    }
    range.min_val = (int)vmin;
    range.max_val = (int)vmax;
    range.isset = 1;
    return TRUE;
}

static sl_option_t cmdlnopts[] = {
    {"help",    NO_ARGS,    NULL,   'h',    arg_int,        APTR(&G.help),      "show this help"},
    {"camera",  NEED_ARG,   NULL,   'c',    arg_string,     APTR(&G.cam_str),   "camera suboptions: width,height,gain,gamma,name,autoexp"},
    {"range",   NEED_ARG,   NULL,   'r',    arg_function,   APTR(parse_range),  "range as N or MIN..MAX (custom arg_function)"},
    end_option
};

int main(int argc, char **argv){
    sl_init();
    sl_helpstring("Usage: %s [options]\n\nDemonstrates sl_get_suboption() and arg_function.\n");
    sl_parseargs(&argc, &argv, cmdlnopts);
    if(G.help) sl_showhelp(-1, cmdlnopts);

    if(G.cam_str){
        printf("Parsing camera suboptions: \"%s\"\n", G.cam_str);
        if(!sl_get_suboption(G.cam_str, cam_subopts)){
            ERRX("Failed to parse --camera suboptions");
        }
    }

    green("Resulting configuration:\n");
    printf("  Camera: name='%s', %dx%d, gain=%.2f, gamma=%.2f, autoexp=%d\n",
           cam.name ? cam.name : "(default)",
           cam.width, cam.height, cam.gain, cam.gamma, cam.autoexp);
    printf("  Range:  %d..%d (%s)\n",
           range.min_val, range.max_val,
           range.isset ? "user-defined" : "default");

    FREE(cam.name);
    FREE(G.cam_str);
    return 0;
}
