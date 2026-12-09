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
    snprintf(msg, sizeof(msg), "Data dimuat dari %s", getDataFilePath());
    setPesanStatus(&uiCtx, msg, 0, 5);

    int programAktif = 1;
    int simulasiMenit = 0;

    while (programAktif) {
        sinkronisasiWaktuRealtime(daftarPC, MAX_PC);

        if (simulasiMenit > 0) {
            updateSiklusWaktu(daftarPC, MAX_PC, simulasiMenit);
            simulasiMenit = 0;
        }

        renderDashboardRealtime(&uiCtx, "", "");
        int menu = bacaInputAngka(0, 7);

        switch (menu) {
            case 1: {
                printf(" Nomor PC yang akan diisi (1-%02d): ", MAX_PC);
                int no = bacaInputAngka(1, MAX_PC);
                int idx = no - 1;
                if (daftarPC[idx].status != KOSONG) {
                    snprintf(msg, sizeof(msg), "PC%02d sedang terisi oleh %s!", no, daftarPC[idx].namaPenyewa);
                    setPesanStatus(&uiCtx, msg, 1, 4);
                } else {
                    char nama[50];
                    printf(" Nama Penyewa: ");
                    scanf(" %49[^\n]", nama);
                    while (getchar() != '\n');

                    printf(" Durasi Paket (1-24 jam): ");
                    int jam = bacaInputAngka(1, 24);
                    if (checkInPC(daftarPC, no, nama, jam)) {
                        snprintf(msg, sizeof(msg), "PC%02d berhasil Check-in (%s, %d jam | Rp %d).",
                                 no, nama, jam, jam * TARIF_PER_JAM);
                        setPesanStatus(&uiCtx, msg, 0, 4);
                    } else {
                        setPesanStatus(&uiCtx, "Gagal melakukan Check-in PC.", 1, 4);
                    }
                }
                bersihkanLayarPenuh();
                break;
            }

            case 2: {
                printf(" Nomor PC yang akan diselesaikan (1-%02d): ", MAX_PC);
                int no = bacaInputAngka(1, MAX_PC);
                int idx = no - 1;
                if (daftarPC[idx].status == KOSONG) {
                    snprintf(msg, sizeof(msg), "PC%02d memang sudah kosong!", no);
                    setPesanStatus(&uiCtx, msg, 1, 4);
                } else {
                    char namaLama[50];
                    strncpy(namaLama, daftarPC[idx].namaPenyewa, sizeof(namaLama) - 1);
                    namaLama[sizeof(namaLama) - 1] = '\0';
                    int totalTagihan = daftarPC[idx].totalBiaya;

                    if (checkOutPC(daftarPC, no)) {
                        snprintf(msg, sizeof(msg), "PC%02d (%s) berhasil Check-out. Total tagihan: Rp %d.",
                                 no, namaLama, totalTagihan);
                        setPesanStatus(&uiCtx, msg, 0, 5);
                    } else {
                        setPesanStatus(&uiCtx, "Gagal melakukan Check-out PC.", 1, 4);
                    }
                }
                bersihkanLayarPenuh();
                break;
            }

            case 3: {
                printf(" Nomor PC yang ingin ditambah waktu (1-%d): ", MAX_PC);
                int no = bacaInputAngka(1, MAX_PC);
                int idx = no - 1;
                if (daftarPC[idx].status == KOSONG) {
                    snprintf(msg, sizeof(msg), "PC%02d kosong, tidak bisa tambah waktu!", no);
                    setPesanStatus(&uiCtx, msg, 1, 4);
                } else {
                    printf(" Tambahan Waktu (1-24 jam): ");
                    int jam = bacaInputAngka(1, 24);
                    if (tambahWaktuPC(daftarPC, no, jam)) {
                        snprintf(msg, sizeof(msg), "PC%02d berhasil ditambah +%d jam (+Rp %d).",
                                 no, jam, jam * TARIF_PER_JAM);
                        setPesanStatus(&uiCtx, msg, 0, 4);
                    } else {
                        setPesanStatus(&uiCtx, "Gagal menambah waktu PC.", 1, 4);
                    }
                }
                bersihkanLayarPenuh();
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
                printf(" Cari Berdasarkan: [1] Nomor PC [2] Nama Penyewa\n");
                int metode = bacaInputAngka(1, 2);
                if (metode == 1) {
                    printf(" Masukkan Nomor PC (1-%d): ", MAX_PC);
                    int target = bacaInputAngka(1, MAX_PC);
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
                    printf(" Masukkan Nama Penyewa: ");
                    scanf(" %49[^\n]", keyword);
                    while (getchar() != '\n');
                    uiCtx.jumlahHasilCari = linearSearchByPenyewa(daftarPC, MAX_PC, keyword, uiCtx.hasilCari);
                }
                uiCtx.activeView = VIEW_HASIL_CARI;
                if (uiCtx.jumlahHasilCari > 0) {
                    snprintf(msg, sizeof(msg), "Ditemukan %d unit PC.", uiCtx.jumlahHasilCari);
                    setPesanStatus(&uiCtx, msg, 0, 4);
                } else {
                    setPesanStatus(&uiCtx, "Data PC atau penyewa yang dicari tidak ditemukan.", 1, 4);
                }
                bersihkanLayarPenuh();
                break;
            }

            case 7:
                simulasiMenit = 10;
                setPesanStatus(&uiCtx, "Simulasi waktu +10 menit diterapkan.", 0, 4);
                break;

            case 0:
                programAktif = 0;
                break;
        }
    }

    sinkronisasiWaktuRealtime(daftarPC, MAX_PC);
    simpanDataKeFile(daftarPC, MAX_PC);

    printf("\n Program selesai. Data tersimpan ke %s. Terima kasih!\n", getDataFilePath());
    return 0;
}
