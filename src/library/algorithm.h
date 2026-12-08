#ifndef ALGORITHM_H
#define ALGORITHM_H

#include "models.h"

void sortBySisaWaktu(SesiPC temp[], int jumlah_aktif);
void sortByNomorPC(SesiPC pc[], int jumlah);
int binarySearchByNomorPC(SesiPC pc[], int jumlah, int target_no);
int linearSearchByPenyewa(SesiPC pc[], int jumlah, char keyword[], int hasil[]);

#endif