#include "library/algorithm.h"
#include "library/models.h"
#include "library/billing.h"
#include "library/ui.h"

#include <stdio.h>
#include <string.h>

int main(void) {
    SesiPC daftarPC[MAX_PC];
    initDataPC(daftarPC, MAX_PC);
    initUI();

    UIContext uiCtx;
    uiCtx.daftarPC = daftarPC;
    uiCtx.jumlahPC = MAX_PC;
    uiCtx.activeView = VIEW_PC_TERISI;
    uiCtx.jumlahHasilCari = 0;
    uiCtx.pesanStatus[0] = '\0';
    uiCtx.pesanIsError = 0;
    uiCtx.pesanExpiredAt = 0;

    char msg[160];
    snprintf(msg, sizeof(msg), "Data dimuat dari %s | Jam, timer & peringatan berjalan realtime.", getDataFilePath());
    setPesanStatus(&uiCtx, msg, 0, 5);

    int programAktif = 1;

    while (programAktif) {
        sinkronisasiWaktuRealtime(daftarPC, MAX_PC);

        int menu = bacaInputAngka(&uiCtx, "Pilih Menu (0-7): ", 0, 7, 0);

        switch (menu) {
            case 1: {
                int no = bacaInputAngka(&uiCtx, "Check-in | Nomor PC (1-20, ESC batal): ", 1, MAX_PC, 1);
                if (no == -1) {
                    setPesanStatus(&uiCtx, "Check-in dibatalkan.", 0, 3);
                    break;
                }

                sinkronisasiWaktuRealtime(daftarPC, MAX_PC);
                if (daftarPC[no - 1].status != KOSONG) {
                    snprintf(msg, sizeof(msg), "PC%02d sedang terisi oleh %s! Pilih nomor PC lain.",
                             no, daftarPC[no - 1].namaPenyewa);
                    setPesanStatus(&uiCtx, msg, 1, 4);
                    break;
                }

                char nama[50];
                if (!bacaInputTeks(&uiCtx, "Check-in | Nama Penyewa (ESC batal): ", nama, (int)sizeof(nama), 1)) {
                    setPesanStatus(&uiCtx, "Check-in dibatalkan.", 0, 3);
                    break;
                }

                int jam = bacaInputAngka(&uiCtx, "Check-in | Durasi Paket (1-24 jam, ESC batal): ", 1, 24, 1);
                if (jam == -1) {
                    setPesanStatus(&uiCtx, "Check-in dibatalkan.", 0, 3);
                    break;
                }

                if (checkInPC(daftarPC, no, nama, jam)) {
                    snprintf(msg, sizeof(msg), "PC%02d berhasil Check-in (%s, %d jam | Rp %d).",
                             no, nama, jam, jam * TARIF_PER_JAM);
                    setPesanStatus(&uiCtx, msg, 0, 4);
                } else {
                    setPesanStatus(&uiCtx, "Gagal melakukan Check-in PC.", 1, 4);
                }
                break;
            }

            case 2: {
                int no = bacaInputAngka(&uiCtx, "Check-out | Nomor PC (1-20, ESC batal): ", 1, MAX_PC, 1);
                if (no == -1) {
                    setPesanStatus(&uiCtx, "Check-out dibatalkan.", 0, 3);
                    break;
                }

                sinkronisasiWaktuRealtime(daftarPC, MAX_PC);
                if (daftarPC[no - 1].status == KOSONG) {
                    snprintf(msg, sizeof(msg), "PC%02d memang sudah kosong!", no);
                    setPesanStatus(&uiCtx, msg, 1, 4);
                    break;
                }

                char namaLama[50];
                strncpy(namaLama, daftarPC[no - 1].namaPenyewa, sizeof(namaLama) - 1);
                namaLama[sizeof(namaLama) - 1] = '\0';

                if (checkOutPC(daftarPC, no)) {
                    int totalTagihan = daftarPC[no - 1].totalBiaya;
                    snprintf(msg, sizeof(msg), "PC%02d (%s) berhasil Check-out. Total tagihan: Rp %d.",
                             no, namaLama, totalTagihan);
                    setPesanStatus(&uiCtx, msg, 0, 5);
                } else {
                    setPesanStatus(&uiCtx, "Gagal melakukan Check-out PC.", 1, 4);
                }
                break;
            }

            case 3: {
                int no = bacaInputAngka(&uiCtx, "Tambah Waktu | Nomor PC (1-20, ESC batal): ", 1, MAX_PC, 1);
                if (no == -1) {
                    setPesanStatus(&uiCtx, "Tambah waktu dibatalkan.", 0, 3);
                    break;
                }

                sinkronisasiWaktuRealtime(daftarPC, MAX_PC);
                if (daftarPC[no - 1].status == KOSONG) {
                    snprintf(msg, sizeof(msg), "PC%02d kosong, tidak bisa tambah waktu!", no);
                    setPesanStatus(&uiCtx, msg, 1, 4);
                    break;
                }

                int jam = bacaInputAngka(&uiCtx, "Tambah Waktu | Tambahan (1-24 jam, ESC batal): ", 1, 24, 1);
                if (jam == -1) {
                    setPesanStatus(&uiCtx, "Tambah waktu dibatalkan.", 0, 3);
                    break;
                }

                if (tambahWaktuPC(daftarPC, no, jam)) {
                    snprintf(msg, sizeof(msg), "PC%02d berhasil ditambah +%d jam (+Rp %d).",
                             no, jam, jam * TARIF_PER_JAM);
                    setPesanStatus(&uiCtx, msg, 0, 4);
                } else {
                    setPesanStatus(&uiCtx, "Gagal menambah waktu PC.", 1, 4);
                }
                break;
            }

            case 4:
                if (uiCtx.activeView != VIEW_PC_TERISI) {
                    bersihkanLayarPenuh();
                }
                uiCtx.activeView = VIEW_PC_TERISI;
                setPesanStatus(&uiCtx, "Mode tampilan: Daftar PC Terisi (urut sisa waktu tercepat).", 0, 3);
                break;

            case 5:
                if (uiCtx.activeView != VIEW_SEMUA_PC) {
                    bersihkanLayarPenuh();
                }
                uiCtx.activeView = VIEW_SEMUA_PC;
                setPesanStatus(&uiCtx, "Mode tampilan: Daftar Seluruh Unit PC (PC01 - PC20).", 0, 3);
                break;

            case 6: {
                int metode = bacaInputAngka(&uiCtx,
                    "Cari PC | [1] Nomor PC  [2] Nama Penyewa (ESC batal): ", 1, 2, 1);
                if (metode == -1) {
                    setPesanStatus(&uiCtx, "Pencarian dibatalkan.", 0, 3);
                    break;
                }

                if (metode == 1) {
                    int target = bacaInputAngka(&uiCtx,
                        "Cari PC | Masukkan Nomor PC (1-20, ESC batal): ", 1, MAX_PC, 1);
                    if (target == -1) {
                        setPesanStatus(&uiCtx, "Pencarian dibatalkan.", 0, 3);
                        break;
                    }
                    sortByNomorPC(daftarPC, MAX_PC);
                    int idx = binarySearchByNomorPC(daftarPC, MAX_PC, target);
                    if (idx != -1) {
                        uiCtx.hasilCari[0] = idx;
                        uiCtx.jumlahHasilCari = 1;
                    } else {
                        uiCtx.jumlahHasilCari = 0;
                    }
                } else {
                    char keyword[50];
                    if (!bacaInputTeks(&uiCtx,
                        "Cari PC | Masukkan Nama Penyewa (ESC batal): ", keyword, (int)sizeof(keyword), 1)) {
                        setPesanStatus(&uiCtx, "Pencarian dibatalkan.", 0, 3);
                        break;
                    }
                    uiCtx.jumlahHasilCari = linearSearchByPenyewa(daftarPC, MAX_PC, keyword, uiCtx.hasilCari);
                }

                if (uiCtx.activeView != VIEW_HASIL_CARI) {
                    bersihkanLayarPenuh();
                }
                uiCtx.activeView = VIEW_HASIL_CARI;

                if (uiCtx.jumlahHasilCari == 1) {
                    snprintf(msg, sizeof(msg), "Ditemukan: PC%02d (tampilan hasil tetap update realtime).",
                             daftarPC[uiCtx.hasilCari[0]].nomorPC);
                    setPesanStatus(&uiCtx, msg, 0, 4);
                } else if (uiCtx.jumlahHasilCari > 1) {
                    snprintf(msg, sizeof(msg), "Ditemukan %d unit PC (tampilan hasil tetap update realtime).",
                             uiCtx.jumlahHasilCari);
                    setPesanStatus(&uiCtx, msg, 0, 4);
                } else {
                    setPesanStatus(&uiCtx, "Data PC atau penyewa yang dicari tidak ditemukan.", 1, 4);
                }
                break;
            }

            case 7:
                updateSiklusWaktu(daftarPC, MAX_PC, 10);
                setPesanStatus(&uiCtx, "Simulasi waktu +10 menit diterapkan! Status & peringatan diperbarui.", 0, 4);
                break;

            case 0:
                programAktif = 0;
                break;
        }
    }

    sinkronisasiWaktuRealtime(daftarPC, MAX_PC);
    simpanDataKeFile(daftarPC, MAX_PC);

    printf("\n\n Data tersimpan ke %s. Program selesai, terima kasih!\n", getDataFilePath());
    return 0;
}
