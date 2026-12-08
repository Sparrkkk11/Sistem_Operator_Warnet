#ifndef UI_H
#define UI_H

#include "models.h"

void renderPanelStatik(int terisi, int kosong, int hampir_habis, int pendapatan);
void renderViewportDinamis(SesiPC pc[], int jumlah, ViewMode mode, int indeks_cari);
void renderPanelBawah();
int bacaInputAngka(int min, int max);

#endif