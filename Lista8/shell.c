#include "sort.h"

void shell_sort(int* v, int n) {
    if (!v || n < 2) return;

    for (int gap = n / 2; gap > 0; gap /= 2) {
        for (int i = gap; i < n; i++) {
            int temp = v[i];
            int j = i;
            while (j - gap >= 0 && v[j - gap] > temp) {
                v[j] = v[j - gap];
                j -= gap;
            }
            v[j] = temp;
        }
    }
}
