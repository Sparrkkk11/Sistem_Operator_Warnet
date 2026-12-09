#include "ui.h"
#include "algorithm.h"
#include "billing.h"
#include "models.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
    #include <Windows.h>
    #include <conio.h>
    #include <io.h>
    #define IS_TTY_IN()  _isatty(_fileno(stdin))
    #define IS_TTY_OUT() _isatty(_fileno(stdout))
#else
    #include <unistd.h>
    #define IS_TTY_IN()  isatty(STDIN_FILENO)
    #define IS_TTY_OUT() isatty(STDOUT_FILENO)
#endif

#define FRAME_CAPACITY 32768
#define LINE_WIDTH 78

static int g_vtEnabled = 0;
static int g_isInteractive = 0;
static int g_prevFrameLines = 0;

typedef struct {
    char data[FRAME_CAPACITY];
    size_t len;
    int lineCount;
} FrameBuffer;

static void fbInit(FrameBuffer *fb) {
    fb->len = 0;
    fb->lineCount = 0;
    fb->data[0] = '\0';
}

static void fbAppendRaw(FrameBuffer *fb, const char *text) {
    if (!text) return;
    size_t n = strlen(text);
    if (fb->len + n >= FRAME_CAPACITY - 1) {
        n = (FRAME_CAPACITY - 1) - fb->len;
    }
    if (n > 0) {
        memcpy(fb->data + fb->len, text, n);
        fb->len += n;
        fb->data[fb->len] = '\0';
    }
}

static void fbAppendFormat(FrameBuffer *fb, const char *fmt, ...) {
    char tmp[1024];
    va_list args;
    va_start(args, fmt);
    vsnprintf(tmp, sizeof(tmp), fmt, args);
    va_end(args);
    fbAppendRaw(fb, tmp);
}

static void fbEndLine(FrameBuffer *fb, int visible_chars) {
    if (g_vtEnabled) {
        fbAppendRaw(fb, "\x1b[K\n");
    } else if (g_isInteractive) {
        int pad = LINE_WIDTH - visible_chars;
        while (pad > 0) {
            fbAppendRaw(fb, " ");
            pad--;
        }
        fbAppendRaw(fb, "\n");
    } else {
        fbAppendRaw(fb, "\n");
    }
    fb->lineCount++;
}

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
            snprintf(item, sizeof(item), "%sPC%02d", (count > 0 ? ", " : ""), pc[i].nomorPC);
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
    g_prevFrameLines = 0;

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
        bersihkanLayarPenuh();
    }
#endif
}

void bersihkanLayarPenuh(void) {
    g_prevFrameLines = 0;
    if (!g_isInteractive) {
        return;
    }
#ifdef _WIN32
    system("cls");
#else
    printf("\x1b[2J\x1b[H");
    fflush(stdout);
#endif
}

void setPesanStatus(UIContext *ctx, const char *pesan, int is_error, int durasi_detik) {
    if (!ctx) return;
    if (!pesan || pesan[0] == '\0') {
        ctx->pesanStatus[0] = '\0';
        ctx->pesanIsError = 0;
        ctx->pesanExpiredAt = 0;
        return;
    }
    strncpy(ctx->pesanStatus, pesan, sizeof(ctx->pesanStatus) - 1);
    ctx->pesanStatus[sizeof(ctx->pesanStatus) - 1] = '\0';
    ctx->pesanIsError = is_error;
    ctx->pesanExpiredAt = (durasi_detik > 0) ? (time(NULL) + durasi_detik) : 0;
}

static void appendPanelStatik(FrameBuffer *fb, SesiPC pc[], int jumlah,
                              int terisi, int hampir_habis,
                              int waktu_habis, int pendapatan) {
    char jamStr[16];
    char rpStr[32];
    char linePlain[160];

    formatJamSistem(time(NULL), jamStr, sizeof(jamStr));
    formatRupiah(pendapatan, rpStr, sizeof(rpStr));

    fbAppendRaw(fb, "==============================================================================");
    fbEndLine(fb, 78);

    fbAppendFormat(fb, "                           %sMONITOR OPERATOR WARNET%s",
                   clr("\x1b[0;1m"), clr("\x1b[0m"));
    fbEndLine(fb, 50);

    fbAppendRaw(fb, "==============================================================================");
    fbEndLine(fb, 78);

    snprintf(linePlain, sizeof(linePlain),
             " PC Terisi: %02d/%02d | Hampir Habis: %02d | Jam: %s | Pendapatan: %s",
             terisi, MAX_PC, hampir_habis, jamStr, rpStr);
    fbAppendFormat(fb, " PC Terisi: %s%02d/%02d%s | Hampir Habis: %02d | Jam: %s%s%s | Pendapatan: %s%s%s",
                   clr("\x1b[32;1m"), terisi, MAX_PC, clr("\x1b[0m"),
                   hampir_habis,
                   clr("\x1b[36;1m"), jamStr, clr("\x1b[0m"),
                   clr("\x1b[32m"), rpStr, clr("\x1b[0m"));
    fbEndLine(fb, (int)strlen(linePlain));

    fbAppendRaw(fb, "------------------------------------------------------------------------------");
    fbEndLine(fb, 78);

    if (waktu_habis != 0 || hampir_habis != 0) {
        if (waktu_habis > 0) {
            char daftarHabis[40] = "";
            if (pc && jumlah > 0) {
                kumpulkanDaftarPCStatus(pc, jumlah, WAKTU_HABIS, daftarHabis, sizeof(daftarHabis));
            }
            if (daftarHabis[0] != '\0') {
                snprintf(linePlain, sizeof(linePlain),
                         " [!!!] WAKTU HABIS (%d unit): %s -> Segera Check-out / Tambah!",
                         waktu_habis, daftarHabis);
            } else {
                snprintf(linePlain, sizeof(linePlain),
                         " [!!!] WAKTU HABIS (%d unit)! Segera lakukan Check-out / Tambah Waktu!",
                         waktu_habis);
            }
            fbAppendFormat(fb, "%s%s%s", clr("\x1b[31;1m"), linePlain, clr("\x1b[0m"));
            fbEndLine(fb, (int)strlen(linePlain));
        }
        if (hampir_habis > 0) {
            char daftarHampir[40] = "";
            if (pc && jumlah > 0) {
                kumpulkanDaftarPCStatus(pc, jumlah, HAMPIR_HABIS, daftarHampir, sizeof(daftarHampir));
            }
            if (daftarHampir[0] != '\0') {
                snprintf(linePlain, sizeof(linePlain),
                         " [!] PERINGATAN: %d unit sisa <= 10 menit (%s)",
                         hampir_habis, daftarHampir);
            } else {
                snprintf(linePlain, sizeof(linePlain),
                         " [!] PERINGATAN: %d unit PC memiliki sisa waktu <= 10 menit!",
                         hampir_habis);
            }
            fbAppendFormat(fb, "%s%s%s", clr("\x1b[33;1m"), linePlain, clr("\x1b[0m"));
            fbEndLine(fb, (int)strlen(linePlain));
        }
    }

    fbAppendRaw(fb, "==============================================================================");
    fbEndLine(fb, 78);
}

static void appendViewportDinamis(FrameBuffer *fb, SesiPC pc[], int jumlah,
                                  ViewMode mode, int hasil_cari[], int jumlah_hasil) {
    char linePlain[160];

    switch (mode) {
        case VIEW_PC_TERISI: {
            SesiPC temp[MAX_PC];
            int jumlah_aktif = 0;

            for (int i = 0; i < jumlah && i < MAX_PC; i++) {
                if (pc[i].status != KOSONG) {
                    temp[jumlah_aktif++] = pc[i];
                }
            }

            sortBySisaWaktu(temp, jumlah_aktif);

            fbAppendRaw(fb, "============================== DAFTAR PC TERISI ==============================");
            fbEndLine(fb, 78);

            fbAppendRaw(fb, "  ___________________________________________________________________________ ");
            fbEndLine(fb, 78);
            fbAppendRaw(fb, " | PC   | Penyewa        | Paket    | Sisa     | Progres      | Status       |");
            fbEndLine(fb, 78);
            fbAppendRaw(fb, " |---------------------------------------------------------------------------|");
            fbEndLine(fb, 78);

            if (jumlah_aktif == 0) {
                fbAppendRaw(fb, " |                  Belum ada unit PC yang sedang digunakan.                 |");
                fbEndLine(fb, 78);
            } else {
                for (int i = 0; i < jumlah_aktif; i++) {
                    char progress[11];
                    char sisaStr[16];
                    buatProgressBar(&temp[i], progress, NULL);
                    formatDurasiDetik(temp[i].sisaDetik, sisaStr, sizeof(sisaStr));

                    const char *lbl = labelStatus(temp[i].status);
                    const char *w = warnaStatus(temp[i].status);

                    fbAppendFormat(fb, " | PC%02d | %-14.14s | %4d mnt | %s%8s%s | [%s] | %s%-12.12s%s |",
                                   temp[i].nomorPC,
                                   temp[i].namaPenyewa,
                                   temp[i].durasiTotal,
                                   w, sisaStr, clr("\x1b[0m"),
                                   progress,
                                   w, lbl, clr("\x1b[0m"));
                    fbEndLine(fb, 78);
                }
            }

            fbAppendRaw(fb, " |___________________________________________________________________________|");
            fbEndLine(fb, 78);
            break;
        }

        case VIEW_HASIL_CARI: {
            fbAppendRaw(fb, "=========================== HASIL PENCARIAN UNIT PC ==========================");
            fbEndLine(fb, 78);

            if (jumlah_hasil <= 0 || jumlah_hasil > jumlah) {
                const char *msg = " [!] Data PC atau penyewa yang dicari tidak ditemukan.";
                fbAppendFormat(fb, "%s%s%s", clr("\x1b[33m"), msg, clr("\x1b[0m"));
                fbEndLine(fb, (int)strlen(msg));
            } else {
                if (jumlah_hasil > 1) {
                    snprintf(linePlain, sizeof(linePlain), " Ditemukan %d unit PC:", jumlah_hasil);
                    fbAppendRaw(fb, linePlain);
                    fbEndLine(fb, (int)strlen(linePlain));
                }

                for (int i = 0; i < jumlah_hasil; i++) {
                    int idx = hasil_cari[i];
                    if (idx < 0 || idx >= jumlah) continue;

                    SesiPC target = pc[idx];
                    const char *lbl = labelStatus(target.status);
                    const char *w = warnaStatus(target.status);

                    char rpStr[32];
                    formatRupiah(target.totalBiaya, rpStr, sizeof(rpStr));

                    if (i > 0) {
                        fbAppendRaw(fb, " -----------------------------------------------------------------------------");
                        fbEndLine(fb, 78);
                    }

                    snprintf(linePlain, sizeof(linePlain), " Nomor PC         : PC%02d", target.nomorPC);
                    fbAppendRaw(fb, linePlain);
                    fbEndLine(fb, (int)strlen(linePlain));

                    snprintf(linePlain, sizeof(linePlain), " Nama Penyewa     : %s", target.namaPenyewa);
                    fbAppendRaw(fb, linePlain);
                    fbEndLine(fb, (int)strlen(linePlain));

                    snprintf(linePlain, sizeof(linePlain), " Status           : %s", lbl);
                    fbAppendFormat(fb, " Status           : %s%s%s", w, lbl, clr("\x1b[0m"));
                    fbEndLine(fb, (int)strlen(linePlain));

                    if (target.status != KOSONG) {
                        char sisaStr[16], mulaiStr[16], selesaiStr[16], progress[11];
                        int persen = 0;
                        formatDurasiDetik(target.sisaDetik, sisaStr, sizeof(sisaStr));
                        formatJamSistem(target.waktuMulai, mulaiStr, sizeof(mulaiStr));
                        formatJamSistem(target.waktuSelesai, selesaiStr, sizeof(selesaiStr));
                        buatProgressBar(&target, progress, &persen);

                        snprintf(linePlain, sizeof(linePlain),
                                 " Paket & Progres  : %d mnt | [%s] (%d%%)",
                                 target.durasiTotal, progress, persen);
                        fbAppendRaw(fb, linePlain);
                        fbEndLine(fb, (int)strlen(linePlain));

                        snprintf(linePlain, sizeof(linePlain),
                                 " Sisa Waktu       : %s (%d mnt tersisa | Terpakai: %d mnt)",
                                 sisaStr, target.sisaWaktu, target.durasiTerpakai);
                        fbAppendFormat(fb, " Sisa Waktu       : %s%s%s (%d mnt tersisa | Terpakai: %d mnt)",
                                       w, sisaStr, clr("\x1b[0m"), target.sisaWaktu, target.durasiTerpakai);
                        fbEndLine(fb, (int)strlen(linePlain));

                        snprintf(linePlain, sizeof(linePlain),
                                 " Jadwal Sesi      : Mulai %s -> Selesai %s",
                                 mulaiStr, selesaiStr);
                        fbAppendRaw(fb, linePlain);
                        fbEndLine(fb, (int)strlen(linePlain));
                    }

                    snprintf(linePlain, sizeof(linePlain), " Total Biaya      : %s", rpStr);
                    fbAppendRaw(fb, linePlain);
                    fbEndLine(fb, (int)strlen(linePlain));
                }
            }
            break;
        }

        case VIEW_SEMUA_PC: {
            sortByNomorPC(pc, jumlah);
            fbAppendRaw(fb, "=========================== DAFTAR SELURUH UNIT PC ===========================");
            fbEndLine(fb, 78);

            fbAppendRaw(fb, "  ___________________________________________________________________________ ");
            fbEndLine(fb, 78);
            fbAppendRaw(fb, " | PC   | Penyewa          | Sisa Waktu | Biaya          | Status            |");
            fbEndLine(fb, 78);
            fbAppendRaw(fb, " |---------------------------------------------------------------------------|");
            fbEndLine(fb, 78);

            for (int i = 0; i < jumlah; i++) {
                const char *lbl = labelStatus(pc[i].status);
                const char *w = warnaStatus(pc[i].status);

                if (pc[i].status == KOSONG) {
                    fbAppendFormat(fb, " | PC%02d | %-16.16s | %-10s | %-14s | %s%-17.17s%s |",
                                   pc[i].nomorPC, "-", "-", "-", w, lbl, clr("\x1b[0m"));
                    fbEndLine(fb, 78);
                } else {
                    char sisaStr[16], rpStr[32];
                    formatDurasiDetik(pc[i].sisaDetik, sisaStr, sizeof(sisaStr));
                    formatRupiah(pc[i].totalBiaya, rpStr, sizeof(rpStr));

                    fbAppendFormat(fb, " | PC%02d | %-16.16s | %s%-10s%s | %-14.14s | %s%-17.17s%s |",
                                   pc[i].nomorPC,
                                   pc[i].namaPenyewa,
                                   w, sisaStr, clr("\x1b[0m"),
                                   rpStr,
                                   w, lbl, clr("\x1b[0m"));
                    fbEndLine(fb, 78);
                }
            }

            fbAppendRaw(fb, " |___________________________________________________________________________|");
            fbEndLine(fb, 78);
            break;
        }
    }

    fbAppendRaw(fb, "==============================================================================");
    fbEndLine(fb, 78);
}

static void appendPanelBawah(FrameBuffer *fb) {
    fbAppendFormat(fb, "%s                                MENU OPERATOR%s",
                   clr("\x1b[1m"), clr("\x1b[0m"));
    fbEndLine(fb, 45);

    fbAppendRaw(fb, "  [1] Check-in PC        [4] Tampilkan PC Terisi   [7] Simulasi (+10 Menit)");
    fbEndLine(fb, 75);
    fbAppendRaw(fb, "  [2] Check-out PC       [5] Tampilkan Semua PC    [0] Keluar Program");
    fbEndLine(fb, 69);
    fbAppendRaw(fb, "  [3] Tambah Waktu       [6] Cari Unit PC");
    fbEndLine(fb, 41);

    fbAppendRaw(fb, "==============================================================================");
    fbEndLine(fb, 78);
}

void renderPanelStatik(SesiPC pc[], int jumlah, int terisi, int hampir_habis, int waktu_habis, int pendapatan) {
    FrameBuffer fb;
    fbInit(&fb);
    appendPanelStatik(&fb, pc, jumlah, terisi, hampir_habis, waktu_habis, pendapatan);
    fwrite(fb.data, 1, fb.len, stdout);
    fflush(stdout);
}

void renderViewportDinamis(SesiPC pc[], int jumlah, ViewMode mode, int hasil_cari[], int jumlah_hasil) {
    FrameBuffer fb;
    fbInit(&fb);
    appendViewportDinamis(&fb, pc, jumlah, mode, hasil_cari, jumlah_hasil);
    fwrite(fb.data, 1, fb.len, stdout);
    fflush(stdout);
}

void renderPanelBawah(void) {
    FrameBuffer fb;
    fbInit(&fb);
    appendPanelBawah(&fb);
    fwrite(fb.data, 1, fb.len, stdout);
    fflush(stdout);
}

void renderDashboard(UIContext *ctx, const char *prompt, const char *input_aktif) {
    if (!ctx) return;

    if (ctx->pesanStatus[0] != '\0' && ctx->pesanExpiredAt > 0 && time(NULL) >= ctx->pesanExpiredAt) {
        ctx->pesanStatus[0] = '\0';
        ctx->pesanIsError = 0;
        ctx->pesanExpiredAt = 0;
    }

    int terisi = 0, hampir_habis = 0, pendapatan = 0;
    hitungStatistik(ctx->daftarPC, ctx->jumlahPC, &terisi, &hampir_habis, &pendapatan);
    int waktu_habis = hitungWaktuHabis(ctx->daftarPC, ctx->jumlahPC);

    FrameBuffer fb;
    fbInit(&fb);

    appendPanelStatik(&fb, ctx->daftarPC, ctx->jumlahPC,
                      terisi, hampir_habis, waktu_habis, pendapatan);
    appendViewportDinamis(&fb, ctx->daftarPC, ctx->jumlahPC,
                          ctx->activeView, ctx->hasilCari, ctx->jumlahHasilCari);
    appendPanelBawah(&fb);

    if (ctx->pesanStatus[0] != '\0') {
        const char *tag = ctx->pesanIsError ? "[!]" : "[INFO]";
        const char *w = ctx->pesanIsError ? clr("\x1b[31;1m") : clr("\x1b[32m");
        char plainMsg[200];
        snprintf(plainMsg, sizeof(plainMsg), " %s %s", tag, ctx->pesanStatus);
        fbAppendFormat(&fb, " %s%s %s%s", w, tag, ctx->pesanStatus, clr("\x1b[0m"));
        fbEndLine(&fb, (int)strlen(plainMsg));
    } 

    const char *p = (prompt != NULL) ? prompt : "";
    const char *inp = (input_aktif != NULL) ? input_aktif : "";

    int promptRow = fb.lineCount;
    int promptVisibleLen = 0;

    if (p[0] != '\0' || inp[0] != '\0') {
        promptVisibleLen = 1 + (int)strlen(p) + (int)strlen(inp);
        fbAppendFormat(&fb, " %s%s", p, inp);
    }

    if (g_vtEnabled) {
        fbAppendRaw(&fb, "\x1b[K");
    } else if (g_isInteractive) {
        int pad = LINE_WIDTH - promptVisibleLen;
        while (pad > 0) {
            fbAppendRaw(&fb, " ");
            pad--;
        }
    }

    int currentTotalLines = promptRow + 1;
    int extraClearLines = (g_isInteractive && g_prevFrameLines > currentTotalLines)
                          ? (g_prevFrameLines - currentTotalLines) : 0;

    for (int i = 0; i < extraClearLines; i++) {
        fbAppendRaw(&fb, "\n");
        if (g_vtEnabled) {
            fbAppendRaw(&fb, "\x1b[K");
        } else {
            for (int c = 0; c < LINE_WIDTH; c++) {
                fbAppendRaw(&fb, " ");
            }
        }
    }

#ifdef _WIN32
    if (g_isInteractive) {
        HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_CURSOR_INFO cursorInfo;
        BOOL hasCursorInfo = GetConsoleCursorInfo(hConsole, &cursorInfo);
        if (hasCursorInfo) {
            CONSOLE_CURSOR_INFO hidden = cursorInfo;
            hidden.bVisible = FALSE;
            SetConsoleCursorInfo(hConsole, &hidden);
        }

        COORD topLeft = {0, 0};
        SetConsoleCursorPosition(hConsole, topLeft);

        fwrite(fb.data, 1, fb.len, stdout);
        fflush(stdout);

        COORD cursorPos = {(SHORT)promptVisibleLen, (SHORT)promptRow};
        SetConsoleCursorPosition(hConsole, cursorPos);

        if (hasCursorInfo) {
            SetConsoleCursorInfo(hConsole, &cursorInfo);
        }
        g_prevFrameLines = currentTotalLines;
        return;
    }
#endif

    if (g_isInteractive) {
        printf("\x1b[H");
        fwrite(fb.data, 1, fb.len, stdout);
        printf("\x1b[%d;%dH", promptRow + 1, promptVisibleLen + 1);
        fflush(stdout);
        g_prevFrameLines = currentTotalLines;
    } else {
        fbAppendRaw(&fb, "\n");
        fwrite(fb.data, 1, fb.len, stdout);
        fflush(stdout);
    }
}

static int bacaBarisRealtime(UIContext *ctx, const char *prompt, char *out_buf, int max_len, int izinkan_batal) {
    if (max_len <= 1) return 0;
    out_buf[0] = '\0';

    if (ctx) {
        sinkronisasiWaktuRealtime(ctx->daftarPC, ctx->jumlahPC);
        renderDashboard(ctx, prompt, out_buf);
    } else {
        printf(" %s", prompt);
        fflush(stdout);
    }

    if (!g_isInteractive) {
        if (fgets(out_buf, max_len, stdin) == NULL) {
            out_buf[0] = '\0';
            return -1;
        }
        size_t len = strlen(out_buf);
        while (len > 0 && (out_buf[len - 1] == '\n' || out_buf[len - 1] == '\r')) {
            out_buf[--len] = '\0';
        }
        return 1;
    }

#ifdef _WIN32
    int idx = 0;
    time_t lastTick = time(NULL);

    while (1) {
        if (_kbhit()) {
            int ch = _getch();

            if (ch == 0 || ch == 224) {
                if (_kbhit()) _getch();
                continue;
            }

            if (ch == 27 && izinkan_batal) {
                out_buf[0] = '\0';
                return 0;
            }

            if (ch == '\r' || ch == '\n') {
                return 1;
            } else if (ch == '\b' || ch == 8 || ch == 127) {
                if (idx > 0) {
                    idx--;
                    out_buf[idx] = '\0';
                    printf("\b \b");
                    fflush(stdout);
                }
            } else if (ch >= 32 && ch <= 126 && idx < max_len - 1) {
                out_buf[idx++] = (char)ch;
                out_buf[idx] = '\0';
                putchar(ch);
                fflush(stdout);
            }
        }

        time_t sekarang = time(NULL);
        if (sekarang != lastTick) {
            lastTick = sekarang;
            if (ctx) {
                sinkronisasiWaktuRealtime(ctx->daftarPC, ctx->jumlahPC);
                renderDashboard(ctx, prompt, out_buf);
            }
        }

        Sleep(50);
    }
#else
    if (fgets(out_buf, max_len, stdin) == NULL) {
        out_buf[0] = '\0';
        return -1;
    }
    size_t len = strlen(out_buf);
    while (len > 0 && (out_buf[len - 1] == '\n' || out_buf[len - 1] == '\r')) {
        out_buf[--len] = '\0';
    }
    return 1;
#endif
}

int bacaInputAngka(UIContext *ctx, const char *prompt, int min, int max, int izinkan_batal) {
    char buffer[32];

    while (1) {
        int res = bacaBarisRealtime(ctx, prompt, buffer, (int)sizeof(buffer), izinkan_batal);
        if (res == 0) {
            return -1;
        }
        if (res == -1) {
            return izinkan_batal ? -1 : min;
        }

        char *start = buffer;
        while (*start == ' ' || *start == '\t') start++;
        size_t len = strlen(start);
        while (len > 0 && (start[len - 1] == ' ' || start[len - 1] == '\t')) {
            start[--len] = '\0';
        }

        int valid = (len > 0);
        for (size_t i = 0; i < len; i++) {
            if (!isdigit((unsigned char)start[i])) {
                valid = 0;
                break;
            }
        }

        if (valid) {
            long nilai = strtol(start, NULL, 10);
            if (nilai >= min && nilai <= max) {
                return (int)nilai;
            }
        }

        if (ctx) {
            char err[128];
            snprintf(err, sizeof(err), "Input tidak valid! Masukkan angka %d sampai %d.", min, max);
            setPesanStatus(ctx, err, 1, 3);
        } else {
            printf(" [!] Input tidak valid. Masukkan angka %d sampai %d.\n", min, max);
        }
    }
}

int bacaInputTeks(UIContext *ctx, const char *prompt, char *out_buf, int max_len, int izinkan_batal) {
    while (1) {
        int res = bacaBarisRealtime(ctx, prompt, out_buf, max_len, izinkan_batal);
        if (res <= 0) {
            out_buf[0] = '\0';
            return 0;
        }

        char *start = out_buf;
        while (*start == ' ' || *start == '\t') start++;
        size_t len = strlen(start);
        while (len > 0 && (start[len - 1] == ' ' || start[len - 1] == '\t')) {
            start[--len] = '\0';
        }

        if (start != out_buf) {
            memmove(out_buf, start, len + 1);
        }

        if (len > 0) {
            return 1;
        }

        if (ctx) {
            setPesanStatus(ctx, "Input teks tidak boleh kosong!", 1, 3);
        } else {
            printf(" [!] Input teks tidak boleh kosong.\n");
        }
    }
}