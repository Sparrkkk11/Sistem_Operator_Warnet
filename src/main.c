#include "library/algorithm.h"
#include "library/models.h"
#include "library/billing.h"
#include "library/ui.h"

#include <stdio.h>

int main(){
    SesiPC daftarPC[MAX_PC];
    initDataPC(daftarPC, MAX_PC);
    initUI();

    int programAktif = 1;
    ViewMode activeView = VIEW_PC_TERISI;
    int hasilCari[MAX_PC];
    int jumlahHasilCari = 0;
    int simulasiMenit = 0;

    while (programAktif) 
    {
        sinkronisasiWaktuRealtime(daftarPC, MAX_PC);

        if (simulasiMenit > 0) {
            updateSiklusWaktu(daftarPC, MAX_PC, simulasiMenit);
            simulasiMenit = 0;
        }

        int terisi, hampirHabis, pendapatan;
        hitungStatistik(daftarPC, MAX_PC, &terisi, &hampirHabis, &pendapatan);
        int waktuHabis = hitungWaktuHabis(daftarPC, MAX_PC);
        renderPanelStatik(daftarPC, MAX_PC, terisi, hampirHabis, waktuHabis, pendapatan);

        renderViewportDinamis(daftarPC, MAX_PC, activeView, hasilCari, jumlahHasilCari);

        renderPanelBawah();
        int menu = bacaInputAngka(0, 7);

        switch (menu) 
        {
            case 1: //check-in pc
            {
                printf(" Nomor PC yang akan diisi (1-%02d): ", MAX_PC);
                int no = bacaInputAngka(1, MAX_PC);
                int idx = no - 1;
                if (daftarPC[idx].status != KOSONG) {
                    printf(" [!] PC %02d sedang terisi! Tekan Enter...", no);
                    getchar();
                } else {
                    char nama[50];
                    printf(" Nama Penyewa: ");
                    scanf(" %49[^\n]", nama);
                    while (getchar() != '\n');

                    printf(" Durasi Paket (1-24 jam): ");
                    int jam = bacaInputAngka(1, 24);
                    checkInPC(daftarPC, no, nama, jam);
                }
                break;
            }

            case 2: //check-out pc
            {
                printf(" Nomor PC yang akan diselesaikan (1-%02d): ", MAX_PC);
                int no = bacaInputAngka(1, MAX_PC);
                int idx = no - 1;
                if (daftarPC[idx].status == KOSONG) {
                    printf(" [!] PC %02d memang sudah kosong! Tekan Enter...", no);
                    getchar();
                } else {
                    checkOutPC(daftarPC, no);
                }
                break;
            }

            case 3: //tambah waktu
            {
                printf(" Nomor PC yang ingin ditambah waktu (1-%d): ", MAX_PC);
                int no = bacaInputAngka(1, MAX_PC);
                int idx = no - 1;
                if (daftarPC[idx].status == KOSONG) {
                    printf(" [!] PC %02d kosong, tidak bisa tambah waktu! Tekan Enter...", no);
                    getchar();
                } else {
                    printf(" Tambahan Waktu (1-24 jam): ");
                    int jam = bacaInputAngka(1, 24);
                    tambahWaktuPC(daftarPC, no, jam);
                }
                break;
            }

            case 4: //tampilkan unit pc terisi
            activeView = VIEW_PC_TERISI;
            break;

            case 5: //tampilkan seluruh unit pc
            activeView = VIEW_SEMUA_PC;
            break;

            case 6: // cari unit pc
            {
                printf(" Cari Berdasarkan: [1] Nomor PC [2] Nama Penyewa\n");
                int metode = bacaInputAngka(1, 2);
                if (metode == 1) {
                    printf(" Masukkan Nomor PC (1-%d): ", MAX_PC);
                    int target = bacaInputAngka(1, MAX_PC);
                    sortByNomorPC(daftarPC, MAX_PC);
                    int idx = binarySearchByNomorPC(daftarPC, MAX_PC, target);
                    if (idx != -1) {
                        hasilCari[0] = idx;
                        jumlahHasilCari = 1;
                    } else {
                        jumlahHasilCari = 0;
                    }
                } else {
                    char keyword[50];
                    printf(" Masukkan Nama Penyewa: ");
                    scanf(" %49[^\n]", keyword);
                    while (getchar() != '\n');
                    jumlahHasilCari = linearSearchByPenyewa(daftarPC, MAX_PC, keyword, hasilCari);
                }
                activeView = VIEW_HASIL_CARI;
                break;
            }

            case 7:
            simulasiMenit = 10;
            break;

            case 0:
            simpanDataKeFile(daftarPC, MAX_PC);
            programAktif = 0;
            break;
        }
    }

    printf("\n Program selesai. Terima kasih!\n");
    return 0;
}