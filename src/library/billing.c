#include "billing.h"
#include "models.h"
#include <string.h>

static int pendapatanSelesai = 0;

static int cariIndeksPC(SesiPC pc[], int jumlah, int no_pc){
    if (no_pc >= 1 && no_pc <= jumlah && pc[no_pc - 1].nomorPC == no_pc) {
        return no_pc - 1;
    }
    for (int i = 0; i < jumlah; i++) {
        if (pc[i].nomorPC == no_pc) {
            return i;
        }
    }
    return -1;
}

void initDataPC(SesiPC pc[], int jumlah){
    pendapatanSelesai = 0;

    for (int i = 0; i < jumlah; i++) {
        pc[i].nomorPC = i + 1;
        strcpy(pc[i].namaPenyewa, "-");
        pc[i].durasiTotal = 0;
        pc[i].durasiTerpakai = 0;
        pc[i].sisaWaktu = 0;
        pc[i].totalBiaya = 0;
        pc[i].status = KOSONG;
    }

    strcpy(pc[0].namaPenyewa, "Andi");
    pc[0].durasiTotal = 60;
    pc[0].durasiTerpakai = 20;
    pc[0].sisaWaktu = pc[0].durasiTotal - pc[0].durasiTerpakai;
    pc[0].totalBiaya = (pc[0].durasiTotal / 60) * TARIF_PER_JAM;
    pc[0].status = AKTIF;

    strcpy(pc[2].namaPenyewa, "Budi");
    pc[2].durasiTotal = 120;
    pc[2].durasiTerpakai = 90;
    pc[2].sisaWaktu = pc[2].durasiTotal - pc[2].durasiTerpakai;
    pc[2].totalBiaya = (pc[2].durasiTotal / 60) * TARIF_PER_JAM;
    pc[2].status = AKTIF;

    strcpy(pc[4].namaPenyewa, "Citra");
    pc[4].durasiTotal = 180;
    pc[4].durasiTerpakai = 80;
    pc[4].sisaWaktu = pc[4].durasiTotal - pc[4].durasiTerpakai;
    pc[4].totalBiaya = (pc[4].durasiTotal / 60) * TARIF_PER_JAM;
    pc[4].status = AKTIF;

    strcpy(pc[7].namaPenyewa, "Dimas");
    pc[7].durasiTotal = 60;
    pc[7].durasiTerpakai = 55;
    pc[7].sisaWaktu = pc[7].durasiTotal - pc[7].durasiTerpakai;
    pc[7].totalBiaya = (pc[7].durasiTotal / 60) * TARIF_PER_JAM;
    pc[7].status = HAMPIR_HABIS;

    strcpy(pc[11].namaPenyewa, "Eka");
    pc[11].durasiTotal = 240;
    pc[11].durasiTerpakai = 100;
    pc[11].sisaWaktu = pc[11].durasiTotal - pc[11].durasiTerpakai;
    pc[11].totalBiaya = (pc[11].durasiTotal / 60) * TARIF_PER_JAM;
    pc[11].status = AKTIF;
}

int checkInPC(SesiPC pc[], int no_pc, char nama[], int paket_jam){
    int idx = cariIndeksPC(pc, MAX_PC, no_pc);
    if (idx < 0 || paket_jam <= 0 || pc[idx].status != KOSONG) {
        return 0;
    }

    strncpy(pc[idx].namaPenyewa, nama, sizeof(pc[idx].namaPenyewa) - 1);
    pc[idx].namaPenyewa[sizeof(pc[idx].namaPenyewa) - 1] = '\0';

    pc[idx].durasiTotal = (paket_jam * 60);
    pc[idx].durasiTerpakai = 0;
    pc[idx].sisaWaktu = pc[idx].durasiTotal;
    pc[idx].totalBiaya = (pc[idx].durasiTotal / 60) * TARIF_PER_JAM;
    pc[idx].status = AKTIF;

    return 1;
}

int checkOutPC(SesiPC pc[], int no_pc){
    int idx = cariIndeksPC(pc, MAX_PC, no_pc);
    if (idx < 0 || pc[idx].status == KOSONG) {
        return 0;
    }

    pendapatanSelesai += pc[idx].totalBiaya;

    strcpy(pc[idx].namaPenyewa, "-");
    pc[idx].durasiTotal = 0;
    pc[idx].durasiTerpakai = 0;
    pc[idx].sisaWaktu = 0;
    pc[idx].totalBiaya = 0;
    pc[idx].status = KOSONG;

    return 1;
}

int tambahWaktuPC(SesiPC pc[], int no_pc, int tambahan_jam){
    int idx = cariIndeksPC(pc, MAX_PC, no_pc);
    if (idx < 0 || tambahan_jam <= 0 || pc[idx].status == KOSONG) {
        return 0;
    }

    pc[idx].durasiTotal += (tambahan_jam * 60);
    pc[idx].totalBiaya += tambahan_jam * TARIF_PER_JAM;
    pc[idx].sisaWaktu += (tambahan_jam * 60);

    return 1;
}

void updateSiklusWaktu(SesiPC pc[], int jumlah, int tambah_menit){
    for (int i = 0; i < jumlah; i++) {
        if (pc[i].status == AKTIF || pc[i].status == HAMPIR_HABIS) {
            if (pc[i].durasiTerpakai <= pc[i].durasiTotal) {
                pc[i].durasiTerpakai += tambah_menit;
                pc[i].sisaWaktu = pc[i].durasiTotal - pc[i].durasiTerpakai;
                if (pc[i].sisaWaktu == 0) {
                    pc[i].status = WAKTU_HABIS;
                } else if (pc[i].sisaWaktu <= 10) {
                    pc[i].status = HAMPIR_HABIS;
                } else {
                    pc[i].status = AKTIF;
                }
            } else {
                pc[i].durasiTerpakai = pc[i].durasiTotal;
            }
        } else {
            continue;
        }
    }
}

void hitungStatistik(SesiPC pc[], int jumlah, int *terisi, int *kosong, int *hampir_habis, int *pendapatan){
    *terisi = 0;
    *kosong = 0;
    *hampir_habis = 0;
    *pendapatan = pendapatanSelesai;

    for (int i = 0; i < jumlah; i++) {
        if (pc[i].status == KOSONG) {
            (*kosong)++;
        } else {
            (*terisi)++;
            *pendapatan += pc[i].totalBiaya;
            if (pc[i].status == HAMPIR_HABIS) {
                (*hampir_habis)++;
            }
        }
    }
}

int hitungWaktuHabis(SesiPC pc[], int jumlah) {
    int jumlah_habis = 0;
    for (int i = 0; i < jumlah; i++) {
        if (pc[i].status == WAKTU_HABIS) {
            jumlah_habis++;
        }
    }
    return jumlah_habis;
}