#include "billing.h"
#include "models.h"
#include <string.h>

void initDataPC(SesiPC pc[], int jumlah){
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
    int idx = no_pc - 1;
    strcpy(pc[idx].namaPenyewa, nama);
    pc[idx].durasiTotal = (paket_jam * 60);
    pc[idx].durasiTerpakai = 0;
    pc[idx].totalBiaya = (pc[idx].durasiTotal / 60) * TARIF_PER_JAM;
    return pc[idx].status = AKTIF;
}

int checkOutPC(SesiPC pc[], int no_pc){
    int idx = no_pc - 1;
    strcpy(pc[idx].namaPenyewa, "-");
    pc[idx].durasiTotal = 0;
    pc[idx].durasiTerpakai = 0;
    return pc[idx].status = KOSONG;
}

int tambahWaktuPC(SesiPC pc[], int no_pc, int tambahan_jam){
    int idx = no_pc - 1;
    return pc[idx].durasiTotal += (tambahan_jam * 60);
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
    *pendapatan = 0;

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