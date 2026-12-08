#ifndef UI_H
#define UI_H

#include "models.h"

void renderPanelStatik(int terisi, int kosong, int hampir_habis, int pendapatan);
void renderViewportDinamis(SesiPC pc[], int jumlah, ViewMode mode, int hasil_cari[], int jumlah_hasil);
void renderPanelBawah();
int bacaInputAngka(int min, int max);

#endif