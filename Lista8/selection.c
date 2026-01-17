#include "sort.h"

void selection_sort(int* v, int n) {
    if (!v || n < 2) return;
    for (int i = 0; i < n - 1; i++) {
        int minj = i;
        for (int j = i + 1; j < n; j++) {
            if (v[j] < v[minj]) minj = j;
        }
        if (minj != i) {
            int t = v[i]; v[i] = v[minj]; v[minj] = t;
        }
    }
}
