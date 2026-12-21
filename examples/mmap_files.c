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
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <usefull_macros.h>

int main(int argc, char **argv){
    sl_init();

    // 1. Memory-mapped file reading with sl_mmap() / sl_munmap()
    const char *target = (argc > 1) ? argv[1] : argv[0];
    green("1. Mapping file '%s' with sl_mmap():\n", target);
    sl_mmapbuf_t *mb = sl_mmap(target);
    if(!mb) ERRX("Failed to mmap '%s'", target);

    size_t newlines = 0, zeros = 0;
    const unsigned char *p = (const unsigned char*)mb->data;
    for(size_t i = 0; i < mb->len; ++i){
        if(p[i] == '\n') ++newlines;
        else if(p[i] == '\0') ++zeros;
    }
    printf("  Mapped size: %zu bytes, '\\n' count: %zu, '\\0' count: %zu\n",
           mb->len, newlines, zeros);
    printf("  First 16 bytes (hex):");
    size_t preview = (mb->len < 16) ? mb->len : 16;
    for(size_t i = 0; i < preview; ++i) printf(" %02X", p[i]);
    printf("\n\n");

    sl_munmap(&mb);

    // 2. Safe numeric string parsing (sl_str2ll, sl_str2d) and qsort comparators
    green("2. Safe string-to-number parsing and sorting (sl_cmpint, sl_cmpdouble):\n");
    const char *num_tokens[] = {"42", "-17", "0x100", "999999999999999999999", "12abc", "7"};
    int ints[6];
    size_t nints = 0;
    for(size_t i = 0; i < sizeof(num_tokens)/sizeof(num_tokens[0]); ++i){
        long long v;
        if(sl_str2ll(&v, num_tokens[i])){
            printf("  sl_str2ll(\"%s\") -> %lld\n", num_tokens[i], v);
            ints[nints++] = (int)v;
        }else{
            printf("  sl_str2ll(\"%s\") -> rejected\n", num_tokens[i]);
        }
    }
    qsort(ints, nints, sizeof(int), sl_cmpint);
    printf("  Sorted ints:");
    for(size_t i = 0; i < nints; ++i) printf(" %d", ints[i]);
    printf("\n");

    const char *dbl_tokens[] = {"3.14159", "-2.71e2", "0.005", "not_a_float", "42.0"};
    double dbls[5];
    size_t ndbls = 0;
    for(size_t i = 0; i < sizeof(dbl_tokens)/sizeof(dbl_tokens[0]); ++i){
        double d;
        if(sl_str2d(&d, dbl_tokens[i])){
            dbls[ndbls++] = d;
        }
    }
    qsort(dbls, ndbls, sizeof(double), sl_cmpdouble);
    printf("  Sorted doubles:");
    for(size_t i = 0; i < ndbls; ++i) printf(" %g", dbls[i]);
    printf("\n\n");

    // 3. Non-blocking descriptor check with sl_canread()
    const double texpr = 5.;
    green("3. Testing sl_canread(STDIN_FILENO) with timeout...\n");
    printf("  Enter text line within %g seconds (or wait for timeout): ", texpr);
    fflush(stdout);
    double t0 = sl_dtime(), tcur = t0;
    int r = -1;
    while((tcur = sl_dtime()) - t0 < texpr){
        r = sl_canread(STDIN_FILENO);
        if(r) break; // get error or data
    }
    if(r > 0){
        char line[128];
        if(fgets(line, sizeof(line), stdin)){
            printf("  Input ready! Read: %s", line);
        }
    }else if(r == 0){
        printf("\n  Timeout expired (no input).\n");
    }else{
        WARNX("sl_canread() error");
    }

    return 0;
}
