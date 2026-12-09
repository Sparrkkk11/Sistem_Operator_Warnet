#ifndef UI_H
#define UI_H

#include "models.h"

void initUI(void);

void renderPanelStatik(SesiPC pc[], int jumlah, int terisi, int hampir_habis, int waktu_habis, int pendapatan);
void renderViewportDinamis(SesiPC pc[], int jumlah, ViewMode mode, int hasil_cari[], int jumlah_hasil);
void renderPanelBawah();
int bacaInputAngka(int min, int max);

#endif