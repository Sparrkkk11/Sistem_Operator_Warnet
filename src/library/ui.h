#ifndef UI_H
#define UI_H

#include <time.h>
#include "models.h"

typedef struct {
    SesiPC *daftarPC;
    int jumlahPC;
    ViewMode activeView;
    int hasilCari[MAX_PC];
    int jumlahHasilCari;
    char pesanStatus[160];
    int pesanIsError;
    time_t pesanExpiredAt;
} UIContext;

void initUI(void);
void bersihkanLayarPenuh(void);
void setPesanStatus(UIContext *ctx, const char *pesan, int is_error, int durasi_detik);

void renderPanelStatik(SesiPC pc[], int jumlah, int terisi, int hampir_habis, int waktu_habis, int pendapatan);
void renderViewportDinamis(SesiPC pc[], int jumlah, ViewMode mode, int hasil_cari[], int jumlah_hasil);
void renderPanelBawah(void);

void renderDashboard(UIContext *ctx, const char *prompt, const char *input_aktif);
int bacaInputAngka(UIContext *ctx, const char *prompt, int min, int max, int izinkan_batal);
int bacaInputTeks(UIContext *ctx, const char *prompt, char *out_buf, int max_len, int izinkan_batal);

#endif
