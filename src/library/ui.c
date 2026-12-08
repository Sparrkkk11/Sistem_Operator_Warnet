#include "ui.h"
#include "algorithm.h"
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
        printf("[!] PERINGATAN: %d unit PC memiliki siswa waktu <= 10 menit!\n", hampir_habis);
    }

    printf("================================================================================\n");
}

int main(){
    renderPanelStatik(6, 14, 2, 20000);
}