#ifndef BILLING_H
#define BILLING_H

#include "models.h"

const char *getDataFilePath(void);
int simpanDataKeFile(SesiPC pc[], int jumlah);
int muatDataDariFile(SesiPC pc[], int jumlah);

void initDataPC(SesiPC pc[], int jumlah);
int checkInPC(SesiPC pc[], int no_pc, char nama[], int paket_jam);
int checkOutPC(SesiPC pc[], int no_pc);
int tambahWaktuPC(SesiPC pc[], int no_pc, int tambahan_jam);
int sinkronisasiWaktuRealtime(SesiPC pc[], int jumlah);
void updateSiklusWaktu(SesiPC pc[], int jumlah, int tambah_menit);
void hitungStatistik(SesiPC pc[], int jumlah, int *terisi, int *kosong, int *hampir_habis, int *pendapatan);
int hitungWaktuHabis(SesiPC pc[], int jumlah);

#endif