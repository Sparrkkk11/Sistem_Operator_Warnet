#ifndef MODELS_H
#define MODELS_H

#include <time.h>
#define MAX_PC 20
#define TARIF_PER_JAM 5000
#define BATAS_HAMPIR_HABIS_DETIK 600

typedef enum {
    KOSONG = 0,
    AKTIF = 1,
    HAMPIR_HABIS = 2,
    WAKTU_HABIS = 3
} StatusPC;

typedef enum {
    VIEW_PC_TERISI = 0,
    VIEW_HASIL_CARI = 1,
    VIEW_SEMUA_PC = 2
} ViewMode;

typedef struct {
    int nomorPC;
    char namaPenyewa[50];
    int durasiTotal; //dalam menit
    int durasiTerpakai;
    int sisaWaktu;
    int sisaDetik;
    int totalBiaya;
    StatusPC status;
    time_t waktuMulai;
    time_t waktuSelesai;
} SesiPC;

#endif