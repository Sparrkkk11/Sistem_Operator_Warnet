#include "billing.h"
#include "models.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static int pendapatanSelesai = 0;
static char g_dataFilePath[64] = "";

static int fileAda(const char *path) {
    FILE *fp = fopen(path, "r");
    if (fp) {
        fclose(fp);
        return 1;
    }
    return 0;
}

const char *getDataFilePath(void) {
    if (g_dataFilePath[0] != '\0') {
        return g_dataFilePath;
    }

    if (fileAda("data/data.txt")) {
        strcpy(g_dataFilePath, "data/data.txt");
    } else if (fileAda("../data/data.txt")) {
        strcpy(g_dataFilePath, "../data/data.txt");
    } else if ("main.c") {
        strcpy(g_dataFilePath, "../data/data.txt");
    } else {
        strcpy(g_dataFilePath, "data/data.txt");
    }

    return g_dataFilePath;
}

static void bersihkanKarakterDelimiter(char *teks) {
    for (size_t i = 0; teks[i] != '\0'; i++) {
        if (teks[i] == '|' || teks[i] == '\n' || teks[i] == '\r') {
            teks[i] = ' ';
        }
    }
}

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

int simpanDataKeFile(SesiPC pc[], int jumlah) {
    const char *path = getDataFilePath();
    FILE *fp = fopen(path, "w");
    if (!fp) {
        return 0;
    }

    fprintf(fp, "# DATA SISTEM OPERATOR WARNET\n");
    fprintf(fp, "# Format header: PENDAPATAN_SELESAI|<nilai>\n");
    fprintf(fp, "# Format PC    : PC|<nomorPC>|<namaPenyewa>|<durasiTotal>|<durasiTerpakai>|<sisaDetik>|<totalBiaya>|<status>|<waktuMulai>|<waktuSelesai>\n");
    fprintf(fp, "# Catatan      : Jika waktuMulai=0 dan waktuSelesai=0 pada PC aktif, waktu akan di-anchor otomatis ke jam sistem saat dimuat.\n");
    fprintf(fp, "PENDAPATAN_SELESAI|%d\n", pendapatanSelesai);

    for (int i = 0; i < jumlah; i++) {
        const char *nama = (pc[i].namaPenyewa [0] != '\0') ? pc[i].namaPenyewa : "-";
        fprintf(fp, "PC|%d|%s|%d|%d|%d|%d|%d|%lld|%lld\n", 
            pc[i].nomorPC,
            nama,
            pc[i].durasiTotal,
            pc[i].durasiTerpakai,
            pc[i].sisaDetik,
            pc[i].totalBiaya,
            (int)pc[i].status,
            (long long)pc[i].waktuMulai,
            (long long)pc[i].waktuSelesai
        );
    }

    fclose(fp);
    return 1;
}

int muatDataDariFile(SesiPC pc[], int jumlah) {
    pendapatanSelesai = 0;
    resetSlotKosong(pc, jumlah);

    const char *path = getDataFilePath();
    FILE *fp = fopen(path, "r");
    if (!fp) {
        return 0;
    }

    char line[256];
    int jumlah_record = 0;
    time_t sekarang = time(NULL);

    while (fgets(line, sizeof(line), fp) != NULL) {
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[len--] = '\n';
        }

        if (len == 0 || line[0] == '#') {
            continue;
        }

        int pend = 0;
        if (sscanf(line, "PENDAPATAN_SELESAI|%d", &pend)) {
            if (pend >= 0) {
                pendapatanSelesai = pend;
            }
            continue;
        }

        int no_pc = 0, durasi_total = 0, durasi_terpakai = 0, sisa_detik = 0;
        int total_biaya = 0, status_int = 0;
        long long w_mulai = 0, w_selesai = 0;
        char nama[50] = "-";

        int parsed = sscanf(line, "PC|%d|%49[^|]|%d|%d|%d|%d|%d|%lld|%lld",
                            &no_pc, nama, &durasi_total, &durasi_terpakai,
                            &sisa_detik, &total_biaya, &status_int,
                            &w_mulai, &w_selesai);

        if (parsed == 9 && no_pc >= 1 && no_pc <= jumlah) {
            int idx = cariIndeksPC(pc, MAX_PC, no_pc);
            pc[idx].nomorPC = no_pc;
            strncpy(pc[idx].namaPenyewa, nama, sizeof(pc[idx].namaPenyewa) - 1);
            pc[idx].namaPenyewa[sizeof(pc[idx].namaPenyewa) - 1] = '\0';
            pc[idx].durasiTotal = (durasi_total > 0) ? durasi_total : 0;
            pc[idx].durasiTerpakai = (durasi_terpakai > 0) ? durasi_terpakai : 0;
            pc[idx].sisaDetik = (sisa_detik > 0) ? sisa_detik : 0;
            pc[idx].sisaWaktu = (pc[idx].sisaDetik > 0) ? ((pc[idx].sisaDetik + 59) / 60) : 0;
            pc[idx].totalBiaya = (total_biaya > 0) ? total_biaya : 0;

            if (status_int < KOSONG || status_int > WAKTU_HABIS) {
                status_int = KOSONG;
            }
            pc[idx].status = (StatusPC)status_int;

            if (pc[idx].status == KOSONG) {
                strcpy(pc[idx].namaPenyewa, "-");
                pc[idx].durasiTotal = 0;
                pc[idx].durasiTerpakai = 0;
                pc[idx].sisaWaktu = 0;
                pc[idx].sisaDetik = 0;
                pc[idx].totalBiaya = 0;
                pc[idx].waktuMulai = 0;
                pc[idx].waktuSelesai = 0;
            } else if (w_selesai == 0) {
                pc[idx].waktuSelesai = sekarang + (time_t)pc[idx].sisaDetik;
                pc[idx].waktuMulai = pc[idx].waktuSelesai - (time_t)pc[idx].durasiTotal * 60;
            } else {
                pc[idx].waktuMulai = (time_t)w_mulai;
                pc[idx].waktuSelesai = (time_t)w_selesai;
            }

            jumlah_record++;
        }
    }

    fclose(fp);

    if (jumlah_record == 0) {
        return 0;
    }

    sinkronisasiWaktuInternal(pc, jumlah);
    return -1;
}

void initDataPC(SesiPC pc[], int jumlah){
    if (muatDataDariFile(pc, jumlah)) {
        return;
    }

    pendapatanSelesai = 0;
    time_t sekarang = time(NULL);
    resetSlotKosong(pc, jumlah);
    
    if (jumlah > 0) setDataAwalAktif(&pc[0], "Andi", 60, 20, sekarang);
    if (jumlah > 2) setDataAwalAktif(&pc[2], "Budi", 120, 90, sekarang);
    if (jumlah > 4) setDataAwalAktif(&pc[4], "Citra", 180, 80, sekarang);
    if (jumlah > 7) setDataAwalAktif(&pc[7], "Dimas", 60, 55, sekarang);
    if (jumlah > 11) setDataAwalAktif(&pc[11], "Eka", 240, 100, sekarang);

    sinkronisasiWaktuInternal(pc, jumlah);
    simpanDataKeFile(pc, jumlah);
}

int checkInPC(SesiPC pc[], int no_pc, char nama[], int paket_jam){
    int idx = cariIndeksPC(pc, MAX_PC, no_pc);
    if (idx < 0 || paket_jam <= 0 || pc[idx].status != KOSONG) {
        return 0;
    }

    time_t sekarang = time(NULL);
    strncpy(pc[idx].namaPenyewa, nama, sizeof(pc[idx].namaPenyewa) - 1);
    pc[idx].namaPenyewa[sizeof(pc[idx].namaPenyewa) - 1] = '\0';
    bersihkanKarakterDelimiter(pc[idx].namaPenyewa);

    pc[idx].durasiTotal = (paket_jam * 60);
    pc[idx].durasiTerpakai = 0;
    pc[idx].sisaWaktu = pc[idx].durasiTotal;
    pc[idx].sisaDetik = pc[idx].durasiTotal * 60;
    pc[idx].totalBiaya = (pc[idx].durasiTotal / 60) * TARIF_PER_JAM;
    pc[idx].waktuMulai = sekarang;
    pc[idx].waktuSelesai = sekarang + (time_t)pc[idx].durasiTotal * 60;
    pc[idx].status = (pc[idx].sisaDetik <= BATAS_HAMPIR_HABIS_DETIK) ? HAMPIR_HABIS : AKTIF;

    simpanDataKeFile(pc, MAX_PC);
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

    simpanDataKeFile(pc, MAX_PC);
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
    simpanDataKeFile(pc, MAX_PC);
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
    simpanDataKeFile(pc, MAX_PC);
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