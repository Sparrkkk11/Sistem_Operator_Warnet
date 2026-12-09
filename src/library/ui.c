#include "ui.h"
#include "algorithm.h"
#include "billing.h"
#include "models.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
    #include <Windows.h>
    #include <io.h>
    #define IS_TTY_IN()  _isatty(_fileno(stdin))
    #define IS_TTY_OUT() _isatty(_fileno(stdout))
#else
    #include <unistd.h>
    #define IS_TTY_IN()  isatty(STDIN_FILENO)
    #define IS_TTY_OUT() isatty(STDOUT_FILENO)
#endif

static int g_vtEnabled = 0;
static int g_isInteractive = 0;

static const char *clr(const char *ansi_code) {
    return g_vtEnabled ? ansi_code : "";
}

static void formatRupiah(int nilai, char *out, size_t out_size) {
    char raw[32];
    int negatif = (nilai < 0);
    unsigned int v = negatif ? (unsigned int)(-nilai) : (unsigned int)nilai;
    snprintf(raw, sizeof(raw), "%u", v);

    size_t len = strlen(raw);
    char formatted[48];
    size_t pos = 0;

    if (negatif) {
        formatted[pos++] = '-';
    }
    formatted[pos++] = 'R';
    formatted[pos++] = 'p';
    formatted[pos++] = ' ';

    for (size_t i = 0; i < len && pos < sizeof(formatted) - 1; i++) {
        if (i > 0 && (len - i) % 3 == 0) {
            formatted[pos++] = '.';
        }
        formatted[pos++] = raw[i];
    }
    formatted[pos] = '\0';
    snprintf(out, out_size, "%s", formatted);
}

static void formatDurasiDetik(int total_detik, char *out, size_t out_size) {
    if (total_detik < 0) total_detik = 0;
    int jam = total_detik / 3600;
    int menit = (total_detik % 3600) / 60;
    int detik = total_detik % 60;
    snprintf(out, out_size, "%02d:%02d:%02d", jam, menit, detik);
}

static void formatJamSistem(time_t ts, char *out, size_t out_size) {
    struct tm *waktuLokal = localtime(&ts);
    if (waktuLokal) {
        snprintf(out, out_size, "%02d:%02d:%02d",
                 waktuLokal->tm_hour, waktuLokal->tm_min, waktuLokal->tm_sec);
    } else {
        snprintf(out, out_size, "--:--:--");
    }
}

static void kumpulkanDaftarPCStatus(SesiPC pc[], int jumlah, StatusPC target_status, char *out, size_t out_size) {
    out[0] = '\0';
    size_t used = 0;
    int count = 0;

    for (int i = 0; i < jumlah; i++) {
        if (pc[i].status == target_status) {
            char item[22];
            snprintf(item, sizeof(item), "%sPC%02d", (count > 0 ? "," : ""), pc[i].nomorPC);
            size_t item_len = strlen(item);
            if (used + item_len + 4 >= out_size) {
                if (used + 3 < out_size) {
                    strcat(out, "...");
                }
                break;
            }
            strcat(out, item);
            used += item_len;
            count++;
        }
    }
}

static void buatProgressBar(const SesiPC *slot, char bar_out[11], int *persen_out) {
    int total_detik = slot->durasiTotal * 60;
    int terpakai_detik = total_detik - slot->sisaDetik;
    if (terpakai_detik < 0) terpakai_detik = 0;
    if (terpakai_detik > total_detik) terpakai_detik = total_detik;

    int filled = 0;
    int persen = 0;
    if (total_detik > 0) {
        filled = (terpakai_detik * 10) / total_detik;
        persen = (terpakai_detik * 100) / total_detik;
    }
    if (filled < 0) filled = 0;
    if (filled > 10) filled = 10;

    for (int j = 0; j < 10; j++) {
        bar_out[j] = (j < filled) ? '#' : '.';
    }
    bar_out[10] = '\0';
    if (persen_out) {
        *persen_out = persen;
    }
}

static const char *labelStatus(StatusPC status) {
    switch (status) {
        case KOSONG:       return "KOSONG";
        case AKTIF:        return "AKTIF";
        case HAMPIR_HABIS: return "HAMPIR HABIS";
        case WAKTU_HABIS:  return "WAKTU HABIS";
        default:           return "-";
    }
}

static const char *warnaStatus(StatusPC status) {
    switch (status) {
        case AKTIF:        return clr("\x1b[32m");
        case HAMPIR_HABIS: return clr("\x1b[33;1m");
        case WAKTU_HABIS:  return clr("\x1b[31;1m");
        case KOSONG:
        default:           return clr("\x1b[90m");
    }
}

void initUI(void) {
    g_isInteractive = (IS_TTY_IN() && IS_TTY_OUT()) ? 1 : 0;
    g_vtEnabled = 0;

    #ifdef _WIN32
        if (g_isInteractive) {
            HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
            if (hOut != INVALID_HANDLE_VALUE) {
                DWORD dwMode = 0;
                if (GetConsoleMode(hOut, &dwMode)) {
                    DWORD newMode = dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING;
                    if (SetConsoleMode(hOut, newMode)) {
                        g_vtEnabled = 1;
                    }
                }
            }
        }
    #endif
}

void renderPanelStatik(SesiPC pc[], int jumlah, int terisi, int hampir_habis, int waktu_habis, int pendapatan) 
{
    #ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif

    char jamStr[16];
    char rpStr[32];
    formatJamSistem(time(NULL), jamStr, sizeof(jamStr));
    formatRupiah(pendapatan, rpStr, sizeof(rpStr));

    printf("==============================================================================\n");
    printf("                           %sMONITOR OPERATOR WARNET%s\n", clr("\x1b[0;1m"), clr("\x1b[0m"));
    printf("==============================================================================\n");

    printf(" PC Terisi: %s%02d/%02d%s | Hampir Habis: %02d | Jam: %s%s%s | Pendapatan: %s%s%s\n",
           clr("\x1b[32;1m"), terisi, MAX_PC, clr("\x1b[0m"),
           hampir_habis,
           clr("\x1b[36;1m"), jamStr, clr("\x1b[0m"),
           clr("\x1b[32m"), rpStr, clr("\x1b[0m"));

    printf("------------------------------------------------------------------------------\n");

    if (waktu_habis != 0 || hampir_habis != 0) {
        if (waktu_habis > 0) {
            char daftarHabis[40] = "";
            if (pc && jumlah > 0) {
                kumpulkanDaftarPCStatus(pc, jumlah, WAKTU_HABIS, daftarHabis, sizeof(daftarHabis));
            }
            if (daftarHabis[0] != '\0') {
                printf("%s [!!!] WAKTU HABIS (%d unit): %s -> Segera Check-out / Tambah!%s\n",
                       clr("\x1b[31;1m"), waktu_habis, daftarHabis, clr("\x1b[0m"));
            } else {
                printf("%s [!!!] WAKTU HABIS (%d unit)! Segera lakukan Check-out / Tambah Waktu!%s\n",
                       clr("\x1b[31;1m"), waktu_habis, clr("\x1b[0m"));
            }
        }
        if (hampir_habis > 0) {
            char daftarHampir[40] = "";
            if (pc && jumlah > 0) {
                kumpulkanDaftarPCStatus(pc, jumlah, HAMPIR_HABIS, daftarHampir, sizeof(daftarHampir));
            }
            if (daftarHampir[0] != '\0') {
                printf("%s [!] PERINGATAN: %d unit sisa <= 10 menit (%s)%s\n",
                       clr("\x1b[33;1m"), hampir_habis, daftarHampir, clr("\x1b[0m"));
            } else {
                printf("%s [!] PERINGATAN: %d unit PC memiliki sisa waktu <= 10 menit!%s\n",
                       clr("\x1b[33;1m"), hampir_habis, clr("\x1b[0m"));
            }
        }
    }

    printf("==============================================================================\n");
}

void renderViewportDinamis(SesiPC *pc, int jumlah, ViewMode mode, int hasil_cari[], int jumlah_hasil)
{
    switch (mode)
    {
        case VIEW_PC_TERISI:
        {
            SesiPC temp[MAX_PC];
            int jumlah_aktif = 0;

            for (int i = 0; i < jumlah && i < MAX_PC; i++) {
                if (pc[i].status != KOSONG) {
                    temp[jumlah_aktif++] = pc[i];
                }
            }

            sortBySisaWaktu(temp, jumlah_aktif);

            printf("============================== DAFTAR PC TERISI ==============================\n");
            printf("  ___________________________________________________________________________ \n");
            printf(" | PC   | Penyewa        | Paket    | Sisa     | Progres      | Status       |\n");
            printf(" |---------------------------------------------------------------------------|\n");

            if (jumlah_aktif == 0) {
                printf(" |                  Belum ada unit PC yang sedang digunakan.                 |\n");
            } else {
                for (int i = 0; i < jumlah_aktif; i++) {
                    char progress[11];
                    char sisaStr[16];
                    buatProgressBar(&temp[i], progress, NULL);
                    formatDurasiDetik(temp[i].sisaDetik, sisaStr, sizeof(sisaStr));

                    const char *lbl = labelStatus(temp[i].status);
                    const char *w = warnaStatus(temp[i].status);

                    printf(" | PC%02d | %-14.14s | %4d mnt | %s%8s%s | [%s] | %s%-12.12s%s |\n",
                           temp[i].nomorPC,
                           temp[i].namaPenyewa,
                           temp[i].durasiTotal,
                           w, sisaStr, clr("\x1b[0m"),
                           progress,
                           w, lbl, clr("\x1b[0m"));
                }
            }

            printf(" |___________________________________________________________________________|\n");
            break;
        }

        case VIEW_HASIL_CARI:
        {
            printf("=========================== HASIL PENCARIAN UNIT PC ==========================\n");
            if (jumlah_hasil <= 0 || jumlah_hasil > jumlah) {
                printf("%s [!] Data PC atau penyewa yang dicari tidak ditemukan.%s\n",
                       clr("\x1b[33m"), clr("\x1b[0m"));
            } else {
                if (jumlah_hasil > 1) {
                    printf(" Ditemukan %d unit PC:\n", jumlah_hasil);
                }
                for (int i = 0; i < jumlah_hasil; i++) {
                    SesiPC target = pc[hasil_cari[i]];
                    const char *lbl = labelStatus(target.status);
                    const char *w = warnaStatus(target.status);

                    char rpStr[32];
                    formatRupiah(target.totalBiaya, rpStr, sizeof(rpStr));

                    if (i > 0) {
                        printf(" -----------------------------------------------------------------------------\n");
                    }
                    printf(" Nomor PC         : PC%02d\n", target.nomorPC);
                    printf(" Nama Penyewa     : %s\n", target.namaPenyewa);
                    printf(" Status           : %s%s%s\n", w, lbl, clr("\x1b[0m"));

                    if (target.status != KOSONG) {
                        char sisaStr[16], mulaiStr[16], selesaiStr[16], progress[11];
                        int persen = 0;
                        formatDurasiDetik(target.sisaDetik, sisaStr, sizeof(sisaStr));
                        formatJamSistem(target.waktuMulai, mulaiStr, sizeof(mulaiStr));
                        formatJamSistem(target.waktuSelesai, selesaiStr, sizeof(selesaiStr));
                        buatProgressBar(&target, progress, &persen);

                        printf(" Paket & Progres  : %d mnt | [%s] (%d%%)\n",
                               target.durasiTotal, progress, persen);
                        printf(" Sisa Waktu Live  : %s%s%s (%d mnt tersisa | Terpakai: %d mnt)\n",
                               w, sisaStr, clr("\x1b[0m"), target.sisaWaktu, target.durasiTerpakai);
                        printf(" Jadwal Sesi      : Mulai %s -> Selesai %s\n",
                               mulaiStr, selesaiStr);
                    }

                    printf(" Total Biaya      : %s\n", rpStr);
                }
            }
            break;
        }

        case VIEW_SEMUA_PC:
        {
            sortByNomorPC(pc, jumlah);
            printf("=========================== DAFTAR SELURUH UNIT PC ===========================\n");
            printf("  ___________________________________________________________________________ \n");
            printf(" | PC   | Penyewa          | Sisa Waktu | Biaya          | Status            |\n");
            printf(" |---------------------------------------------------------------------------|\n");

            for (int i = 0; i < jumlah; i++) {
                const char *lbl = labelStatus(pc[i].status);
                const char *w = warnaStatus(pc[i].status);

                if (pc[i].status == KOSONG) {
                    printf(" | PC%02d | %-16.16s | %-10s | %-14s | %s%-17.17s%s |\n",
                           pc[i].nomorPC, "-", "-", "-", w, lbl, clr("\x1b[0m"));
                } else {
                    char sisaStr[16], rpStr[32];
                    formatDurasiDetik(pc[i].sisaDetik, sisaStr, sizeof(sisaStr));
                    formatRupiah(pc[i].totalBiaya, rpStr, sizeof(rpStr));

                    printf(" | PC%02d | %-16.16s | %s%-10s%s | %-14.14s | %s%-17.17s%s |\n",
                           pc[i].nomorPC,
                           pc[i].namaPenyewa,
                           w, sisaStr, clr("\x1b[0m"),
                           rpStr,
                           w, lbl, clr("\x1b[0m"));
                }
            }

            printf(" |___________________________________________________________________________|\n");
            break;
        }
    }

    printf("==============================================================================\n");
}

void renderPanelBawah(){
    printf("%s                                MENU OPERATOR%s\n",
           clr("\x1b[1m"), clr("\x1b[0m"));
    printf("  [1] Check-in PC        [4] Tampilkan PC Terisi   [7] Simulasi (+10 Menit)\n");
    printf("  [2] Check-out PC       [5] Tampilkan Semua PC    [0] Keluar Program\n");
    printf("  [3] Tambah Waktu       [6] Cari Unit PC\n");
    printf("==============================================================================\n");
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