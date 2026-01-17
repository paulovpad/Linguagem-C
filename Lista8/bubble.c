#include "sort.h"

void bubble_sort(int* v, int n) {
    if (!v || n < 2) return;
    for (int pass = 0; pass < n - 1; pass++) {
        int swapped = 0;
        for (int i = 0; i + 1 < n - pass; i++) {
            if (v[i] > v[i + 1]) {
                int t = v[i]; v[i] = v[i + 1]; v[i + 1] = t;
                swapped = 1;
            }
        }
        if (!swapped) break; /* já está ordenado */
    }
}
