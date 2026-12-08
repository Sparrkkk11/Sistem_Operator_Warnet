#include "ui.h"
#include "algorithm.h"
#include "billing.h"
#include "models.h"
#include <stdio.h>
#include <stdlib.h>

void renderPanelStatik(int terisi, int kosong, int hampir_habis, int pendapatan) 
{
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif

    printf("================================================================================\n");
    printf("                            MONITOR OPERATOR WARNET                             \n");
    printf("================================================================================\n");
    printf(" PC Terisi: %02d/%02d | PC Kosong: %02d | Hampir Habis: %02d | Pendapatan: Rp %d\n",
            terisi, MAX_PC, kosong, hampir_habis, pendapatan);

    if (hampir_habis > 0) {
        printf(" [!] PERINGATAN: %d unit PC memiliki siswa waktu <= 10 menit!\n", hampir_habis);
    }

    printf("================================================================================\n");
}

void renderViewportDinamis(SesiPC *pc, int jumlah, ViewMode mode, int hasil_cari[], int jumlah_hasil)
{
    switch (mode) 
    {
        case VIEW_PC_TERISI:
        {
            SesiPC temp[MAX_PC];
            int jumlah_aktif = 0;
            
            for (int i = 0; i < MAX_PC; i++) {
                if (pc[i].status != KOSONG) {
                    temp[jumlah_aktif++] = pc[i];
                }
            }

            printf("=============================== DAFTAR PC TERISI ===============================\n\n");
            if (jumlah_aktif == 0) {
                printf("Belum ada unit PC yang sedang digunakan.");
            }

            sortBySisaWaktu(temp, jumlah_aktif);

            printf("  ____________________________________________________________________________  \n");
            printf(" | %-4s | %-15s | %-7s | %-7s | %-12s | %-14s |\n", "PC", "Penyewa", "Paket", "Sisa", "Progres", "Status");
            printf("  ----------------------------------------------------------------------------  \n");

            for (int i = 0; i < jumlah_aktif; i++) {
                int bar = (temp[i].durasiTotal > 0) ? (temp[i].durasiTerpakai * 10) / temp[i].durasiTotal : 0 ;
                char progres[11];
                for (int j = 0; j < 10; j++) {
                    progres[j] = (j < bar) ? '#' : '.';
                }
                progres[10] = '\0';

                const char *labelStatus = (temp[i].status == WAKTU_HABIS) ? "WAKTU HABIS" :
                                            (temp[i].status == HAMPIR_HABIS) ? "HAMPIR HABIS" : "AKTIF";

                printf(" | PC%02d | %-15s | %3d mnt | %3d mnt | [%s] | %-14s |\n",
                        temp[i].nomorPC, temp[i].namaPenyewa, temp[i].durasiTotal, temp[i].sisaWaktu,
                        progres, labelStatus
                );
            }
            printf(" |____________________________________________________________________________| \n\n");
            break;
        }

        case VIEW_HASIL_CARI:
        {
            printf("============================ HASIL PENCARIAN UNIT PC ===========================\n\n");
            if (jumlah_hasil <= 0 || jumlah_hasil >= jumlah) {
                printf(" [!] Data PC atau penyewa yang dicari tidak ditemukan.\n");
            } else {
                for (int i = 0; i < jumlah_hasil; i++) {
                    SesiPC target = pc[hasil_cari[i]];
    
                    const char *labelStatus = (target.status == KOSONG) ? "KOSONG" :
                                                (target.status == WAKTU_HABIS) ? "WAKTU HABIS" :
                                                (target.status == HAMPIR_HABIS) ? "HAMPIR HABIS" : "AKTIF";
                    
                    printf("Nomor PC        : PC %02d\n", target.nomorPC);
                    printf("Nama Penyewa    : %s\n", target.namaPenyewa);
                    printf("Status          : %s\n", labelStatus);
                    printf("Durasi Paket    : %d menit (Terpakai: %d mnt | Sisa: %d mnt)\n",
                            target.durasiTotal, target.durasiTerpakai, target.sisaWaktu
                    );
                    printf("Total Biaya     : Rp %d\n\n", target.totalBiaya);
                }
            }
            break;
        }

        case VIEW_SEMUA_PC:
        {
            printf("============================ DAFTAR SELURUH UNIT PC ============================\n\n");
            sortByNomorPC(pc, jumlah);
            printf("  ____________________________________________________________________________  \n");
            printf(" | %-4s | %-15s | %-12s | %-12s | %-19s | \n","PC", "Penyewa", "Sisa Waktu", "Biaya", "Status");
            printf("  ----------------------------------------------------------------------------  \n");

            for (int i = 0; i < jumlah; i++) {
                if (pc[i].status == KOSONG) {
                    printf(" | PC%02d | %-15s | %-12s | %-12s | %-19s | \n", pc[i].nomorPC, "-", "-", "-", "KOSONG");
                } else {
                    const char *labelStatus = (pc[i].status == WAKTU_HABIS) ? "WAKTU HABIS" :
                                            (pc[i].status == HAMPIR_HABIS) ? "HAMPIR HABIS" : "AKTIF";

                    printf(" | PC%02d | %-15s | %-8d mnt | Rp %-9d | %-19s | \n", 
                        pc[i].nomorPC, pc[i].namaPenyewa, pc[i].sisaWaktu, pc[i].totalBiaya, labelStatus
                    );
                }
            }
            printf(" |____________________________________________________________________________| \n\n");
            break;
        }
    }
    printf("================================================================================\n\n");
}

void renderPanelBawah(){
    printf("%*s%s\n", 33, "", "MENU OPERATOR");
    printf("    %-23s%-26s%-27s\n", "[1] Check-in PC", "[3] Tambah Waktu", "[5] Tampilkan Semua PC");
    printf("    %-23s%-26s%-27s\n", "[2] Check-out PC", "[4] Tampilkan PC Terisi", "[6] Cari Unit PC");
    printf("%*s%s\n\n", 31, "", "[0] Keluar Program");
    printf("================================================================================\n");
}

int bacaInputAngka(int min, int max){
    int nilai;
    while (1) {
        printf(" Pilih (%d-%d): ", min, max);
        if (scanf("%d", &nilai) == 1 && nilai >= min && nilai <= max) {
            while (getchar() != '\n');
            return nilai;
        }
        while (getchar() != '\n');
        printf(" [!] Input tidak valid. Masukkan angka %d sampai %d. \n", min, max);
    }
}