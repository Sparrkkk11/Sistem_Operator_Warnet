#include "algorithm.h"
#include "models.h"
#include <ctype.h>
#include <string.h>

static int caseInsensitive(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return 0;
        }
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

void sortBySisaWaktu(SesiPC temp[], int jumlah_aktif){
    for (int i = 0; i < jumlah_aktif - 1; i++) {
        int min_idx = i;
        for (int j = i + 1; j < jumlah_aktif; j++) {
            if (temp[j].sisaWaktu < temp[min_idx].sisaWaktu) {
                min_idx = j;
            }
        }
        SesiPC tmp = temp[min_idx];
        temp[min_idx] = temp[i];
        temp[i] = tmp;
    }
}

void sortByNomorPC(SesiPC pc[], int jumlah){
    for (int i = 0; i < jumlah - 1; i++) {
        int min_idx = i;
        for (int j = + 1; j < jumlah; j++) {
            if (pc[j].nomorPC < pc[min_idx].nomorPC) {
                min_idx = j;
            }
        }
        SesiPC tmp = pc[min_idx];
        pc[min_idx] = pc[i];
        pc[i] = tmp;
    }
}

int binarySearchByNomorPC(SesiPC pc[], int jumlah, int target_no){
    int low = 0;
    int high = jumlah - 1;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        if (pc[mid].nomorPC == target_no)
            return mid;
        if (pc[mid].nomorPC < target_no)
            low = mid + 1;
        else
            high = mid - 1;
    }
    return -1;
}

int linearSearchByPenyewa(SesiPC pc[], int jumlah, char keyword[]){
    for (int i = 0; i < jumlah; i++) {
        if (pc[i].status != KOSONG && caseInsensitive(pc[i].namaPenyewa, keyword)) {
            return i;
        }
    }
    return -1;
}