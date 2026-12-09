#include "billing.h"
#include "models.h"
#include <string.h>
#include <time.h>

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

static void resetSlotKosong(SesiPC pc[], int jumlah) {
    for (int i = 0; i < jumlah; i++) {
        pc[i].nomorPC = i + 1;
        strcpy(pc[i].namaPenyewa, "-");
        pc[i].durasiTotal = 0;
        pc[i].durasiTerpakai = 0;
        pc[i].sisaWaktu = 0;
        pc[i].sisaDetik = 0;
        pc[i].totalBiaya = 0;
        pc[i].status = KOSONG;
        pc[i].waktuMulai = 0;
        pc[i].waktuSelesai = 0;
    }
}

static void setDataAwalAktif(SesiPC *slot, const char *nama, int durasi_menit, int terpakai_menit, time_t sekarang) {
    strncpy(slot->namaPenyewa, nama, sizeof(slot->namaPenyewa) - 1);
    slot->namaPenyewa[sizeof(slot->namaPenyewa) - 1] = '\0';

    slot->durasiTotal = durasi_menit;
    slot->totalBiaya = (durasi_menit / 60) * TARIF_PER_JAM;
    slot->waktuMulai = sekarang - (time_t)terpakai_menit * 60;
    slot->waktuSelesai = slot->waktuMulai + (time_t)durasi_menit * 60;
    slot->status = AKTIF;
}

static int sinkronisasiWaktuInternal(SesiPC pc[], int jumlah) {
    time_t sekarang = time(NULL);
    int adaPerubahanStatus = 0;

    for (int i = 0; i < jumlah; i++) {
        if (pc[i].status == KOSONG) {
            continue;
        }

        StatusPC status_lama = pc[i].status;
        int total_detik = pc[i].durasiTotal * 60;
        double selisih = difftime(pc[i].waktuSelesai, sekarang);

        if (selisih <= 0.0) {
            pc[i].sisaDetik = 0;
            pc[i].sisaWaktu = 0;
            pc[i].durasiTerpakai = pc[i].durasiTotal;
            pc[i].status = WAKTU_HABIS;
        } else {
            int sisa_detik = (int)selisih;
            if (sisa_detik > total_detik) {
                sisa_detik = total_detik;
            }
            pc[i].sisaDetik = sisa_detik;
            pc[i].sisaWaktu = (sisa_detik + 59) / 60;
            pc[i].durasiTerpakai = (total_detik - sisa_detik) / 60;

            if (sisa_detik <= BATAS_HAMPIR_HABIS_DETIK) {
                pc[i].status = HAMPIR_HABIS;
            } else {
                pc[i].status = AKTIF;
            }
        }

        if (pc[i].status != status_lama) {
            adaPerubahanStatus = 1;
        }
    }

    return adaPerubahanStatus;
}

void initDataPC(SesiPC pc[], int jumlah){
    pendapatanSelesai = 0;
    time_t sekarang = time(NULL);
    resetSlotKosong(pc, jumlah);
    
    if (jumlah > 0) setDataAwalAktif(&pc[0], "Andi", 60, 20, sekarang);
    if (jumlah > 2) setDataAwalAktif(&pc[2], "Budi", 120, 90, sekarang);
    if (jumlah > 4) setDataAwalAktif(&pc[4], "Citra", 180, 80, sekarang);
    if (jumlah > 7) setDataAwalAktif(&pc[7], "Dimas", 60, 55, sekarang);
    if (jumlah > 11) setDataAwalAktif(&pc[11], "Eka", 240, 100, sekarang);

    sinkronisasiWaktuInternal(pc, jumlah);
}

int checkInPC(SesiPC pc[], int no_pc, char nama[], int paket_jam){
    int idx = cariIndeksPC(pc, MAX_PC, no_pc);
    if (idx < 0 || paket_jam <= 0 || pc[idx].status != KOSONG) {
        return 0;
    }

    time_t sekarang = time(NULL);
    strncpy(pc[idx].namaPenyewa, nama, sizeof(pc[idx].namaPenyewa) - 1);
    pc[idx].namaPenyewa[sizeof(pc[idx].namaPenyewa) - 1] = '\0';

    pc[idx].durasiTotal = (paket_jam * 60);
    pc[idx].durasiTerpakai = 0;
    pc[idx].sisaWaktu = pc[idx].durasiTotal;
    pc[idx].sisaDetik = pc[idx].durasiTotal * 60;
    pc[idx].totalBiaya = (pc[idx].durasiTotal / 60) * TARIF_PER_JAM;
    pc[idx].waktuMulai = sekarang;
    pc[idx].waktuSelesai = sekarang + (time_t)pc[idx].durasiTotal * 60;
    pc[idx].status = (pc[idx].sisaDetik <= BATAS_HAMPIR_HABIS_DETIK) ? HAMPIR_HABIS : AKTIF;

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
    pc[idx].sisaDetik = 0;
    pc[idx].totalBiaya = 0;
    pc[idx].waktuMulai = 0;
    pc[idx].waktuSelesai = 0;
    pc[idx].status = KOSONG;

    return 1;
}

int tambahWaktuPC(SesiPC pc[], int no_pc, int tambahan_jam){
    int idx = cariIndeksPC(pc, MAX_PC, no_pc);
    if (idx < 0 || tambahan_jam <= 0 || pc[idx].status == KOSONG) {
        return 0;
    }

    time_t sekarang = time(NULL);
    int tambahan_menit = tambahan_jam * 60;
    time_t tambahan_detik = (time_t)tambahan_menit * 60;

    pc[idx].durasiTotal += tambahan_menit;
    pc[idx].totalBiaya += tambahan_jam * TARIF_PER_JAM;
    
    if (pc[idx].waktuSelesai <= sekarang) {
        pc[idx].waktuSelesai = sekarang + tambahan_detik;
        pc[idx].waktuMulai = pc[idx].waktuSelesai - (time_t)pc[idx].durasiTotal * 60;
    } else {
        pc[idx].waktuSelesai += tambahan_detik;
    }

    sinkronisasiWaktuInternal(pc, MAX_PC);
    return 1;
}

int sinkronisasiWaktuRealtime(SesiPC pc[], int jumlah) {
    return sinkronisasiWaktuInternal(pc, jumlah);
}

void updateSiklusWaktu(SesiPC pc[], int jumlah, int tambah_menit){
    if (tambah_menit <= 0) {
        return;
    }

    time_t geser_detik = (time_t)tambah_menit * 60;
    for (int i = 0; i < jumlah; i++) {
        if (pc[i].status == AKTIF || pc[i].status == HAMPIR_HABIS) {
            pc[i].waktuMulai -= geser_detik;
            pc[i].waktuSelesai -= geser_detik;
        }
    }

    sinkronisasiWaktuInternal(pc, jumlah);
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