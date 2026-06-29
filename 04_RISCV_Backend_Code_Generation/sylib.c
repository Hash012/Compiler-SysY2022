#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static long long sysy_total_us = 0;
static struct timespec sysy_start_ts = {0, 0};

int getint(void) {
    int value = 0;
    if (scanf("%d", &value) != 1) {
        return 0;
    }
    return value;
}

int getch(void) {
    return getchar();
}

int getarray(int a[]) {
    int n = getint();
    for (int i = 0; i < n; ++i) {
        a[i] = getint();
    }
    return n;
}

float getfloat(void) {
    float value = 0.0f;
    if (scanf("%f", &value) != 1) {
        return 0.0f;
    }
    return value;
}

int getfarray(float a[]) {
    int n = getint();
    for (int i = 0; i < n; ++i) {
        a[i] = getfloat();
    }
    return n;
}

void putint(int x) {
    printf("%d", x);
}

void putch(int x) {
    putchar(x);
}

void putarray(int n, int a[]) {
    printf("%d:", n);
    for (int i = 0; i < n; ++i) {
        printf(" %d", a[i]);
    }
    putchar('\n');
}

void putfloat(float x) {
    printf("%a", (double)x);
}

void putfarray(int n, float a[]) {
    printf("%d:", n);
    for (int i = 0; i < n; ++i) {
        printf(" %a", (double)a[i]);
    }
    putchar('\n');
}

void _sysy_starttime(int lineno) {
    (void)lineno;
    clock_gettime(CLOCK_MONOTONIC, &sysy_start_ts);
}

void _sysy_stoptime(int lineno) {
    struct timespec end_ts;
    long long elapsed_us;

    (void)lineno;
    clock_gettime(CLOCK_MONOTONIC, &end_ts);
    elapsed_us = (end_ts.tv_sec - sysy_start_ts.tv_sec) * 1000000LL
            + (end_ts.tv_nsec - sysy_start_ts.tv_nsec) / 1000LL;
    sysy_total_us += elapsed_us;
    fprintf(stderr, "Timer: %lld us\n", sysy_total_us);
}
