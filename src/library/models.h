#ifndef MODELS_H
#define MODELS_H

#define MAX_PC 20
#define TARIF_PER_JAM 5000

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
    int totalBiaya;
    StatusPC status;
} SesiPC;

#endif