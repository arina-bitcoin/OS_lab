
#include "timer.h"

#include <time.h>

static int timer_running = 0;
static long long accumulated_ms = 0;
static struct timespec start_time;

static long long get_current_time_ms(void) {
    struct timespec current_time;

    clock_gettime(CLOCK_MONOTONIC, &current_time);

    return (long long)current_time.tv_sec * 1000LL
         + current_time.tv_nsec / 1000000LL;
}

void timer_start(void) {
    if (timer_running) {
        return;
    }

    clock_gettime(CLOCK_MONOTONIC, &start_time);
    timer_running = 1;
}

void timer_stop(void) {
    if (!timer_running) {
        return;
    }

    accumulated_ms +=
        get_current_time_ms()
        - ((long long)start_time.tv_sec * 1000LL
           + start_time.tv_nsec / 1000000LL);

    timer_running = 0;
}

long long timer_get_time(void) {
    if (timer_running) {
        return accumulated_ms
             + get_current_time_ms()
             - ((long long)start_time.tv_sec * 1000LL
                + start_time.tv_nsec / 1000000LL);
    }

    return accumulated_ms;
}
