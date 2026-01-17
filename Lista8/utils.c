#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

void fill_random(int* v, int n, int max) {
    if (!v || n <= 0 || max <= 0) return;
    unsigned int seed = (unsigned int)time(NULL);
    srand(seed);
    for (int i = 0; i < n; i++) v[i] = rand() % max;
}

void print_array(int* v, int n) {
    if (!v || n <= 0) { printf("[]\n"); return; }
    printf("[");
    for (int i = 0; i < n; i++) {
        printf("%d", v[i]);
        if (i + 1 < n) printf(", ");
    }
    printf("]\n");
}

int is_sorted(int* v, int n) {
    if (!v || n <= 1) return 1;
    for (int i = 1; i < n; i++) if (v[i-1] > v[i]) return 0;
    return 1;
}
