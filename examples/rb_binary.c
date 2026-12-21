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

#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <usefull_macros.h>

#define FRAME_DELIM (0x7E)
#define RB_CAPACITY (128)
#define NUM_FRAMES  (100)

static volatile int producer_done = 0;

static void print_hex(const char *prefix, const uint8_t *data, size_t len){
    printf("%s (%zu bytes):", prefix, len);
    for(size_t i = 0; i < len; ++i) printf(" %02X", data[i]);
    printf("\n");
}

// Producer thread: writes binary frames terminated with FRAME_DELIM (0x7E)
static void *producer_thread(void *arg){
    sl_ringbuffer_t *rb = (sl_ringbuffer_t*)arg;
    for(uint8_t id = 1; id <= NUM_FRAMES; ++id){
        uint8_t payload[8];
        size_t plen = (size_t)(2 + (id % 5));
        payload[0] = id;
        for(size_t i = 1; i < plen; ++i) payload[i] = (uint8_t)(id * 0x10 + i);

        // Wait until buffer has enough free space for payload + delimiter
        double t0 = sl_dtime();
        while(sl_RB_freesize(rb) < plen + 1){
            usleep(1000);
        }
        double dt = sl_dtime() - t0;
        if(dt > 1e-4) red("Producer: waited free buffer size for %.1f ms\n", dt * 1e3);

        size_t written = sl_RB_write(rb, payload, plen);
        int delim_ok = sl_RB_putbyte(rb, FRAME_DELIM);
        if(written != plen || delim_ok < 0){
            WARNX("Producer: ring buffer overflow on frame #%u", id);
        }else{
            DBG("Producer: pushed frame #%u (datalen=%zu, free=%zu)",
                id, sl_RB_datalen(rb), sl_RB_freesize(rb));
        }
        usleep(500); // simulate .5 ms inter-frame delay
    }
    producer_done = 1;
    return NULL;
}

int main(void){
    sl_init();
    sl_ringbuffer_t *rb = sl_RB_new(RB_CAPACITY);
    if(!rb) ERRX("Can't allocate ringbuffer");

    // 1. Single-thread demonstration of byte-level and block operations
    green("1. Direct byte/block operations (sl_RB_write, sl_RB_getbyte, sl_RB_read):\n");
    const uint8_t sample[] = {0xAA, 0x55, 0x01, 0x02, 0x03, 0x04};
    sl_RB_write(rb, sample, sizeof(sample));
    printf("  After write: datalen=%zu, freesize=%zu\n", sl_RB_datalen(rb), sl_RB_freesize(rb));

    uint8_t hdr[2];
    sl_RB_read(rb, hdr, sizeof(hdr));
    printf("  Read 2-byte header: %02X %02X\n", hdr[0], hdr[1]);

    uint8_t tail[16];
    size_t got = sl_RB_read(rb, tail, sizeof(tail));
    print_hex("  Remaining bytes via sl_RB_read()", tail, got);
    printf("\n");

    // 2. Multi-threaded Producer-Consumer framing with sl_RB_readto()
    green("2. Producer-Consumer binary framing with delimiter 0x%02X (sl_RB_readto):\n", FRAME_DELIM);
    pthread_t th;
    if(pthread_create(&th, NULL, producer_thread, rb) != 0) ERR("pthread_create()");

    uint8_t frame_buf[64];
    int received = 0;
    while(!producer_done || sl_RB_datalen(rb) > 0){
        if(sl_RB_hasbyte(rb, FRAME_DELIM) >= 0){
            // sl_RB_readto() reads up to and including FRAME_DELIM
            ssize_t flen = sl_RB_readto(rb, FRAME_DELIM, frame_buf, sizeof(frame_buf));
            if(flen > 0){
                ++received;
                // Strip trailing delimiter when printing payload
                size_t paylen = (frame_buf[flen - 1] == FRAME_DELIM) ? (size_t)(flen - 1) : (size_t)flen;
                char tag[32];
                snprintf(tag, sizeof(tag), "  Consumer frame #%d", received);
                print_hex(tag, frame_buf, paylen);
            }else if(flen < 0){
                WARNX("Consumer: frame buffer too small, clearing ringbuffer");
                sl_RB_clearbuf(rb);
            }
        }else{
            usleep(5000);
        }
    }

    pthread_join(th, NULL);
    printf("\nTotal frames received: %d (final datalen=%zu)\n", received, sl_RB_datalen(rb));

    sl_RB_delete(&rb);
    return 0;
}
