#include "billing.h"
#include <string.h>

void initDataPC(SesiPC pc[], int jumlah){
    for (int i = 0; i < jumlah; i++) {
        pc[i].nomorPC = i + 1;
        strcpy(pc[i].namaPenyewa, "-");
        pc[i].durasiTotal = 0;
    }

    strcpy(pc[0].namaPenyewa, "Andi");
    pc[0].durasiTotal = 60;

    strcpy(pc[2].namaPenyewa, "Budi");
    pc[2].durasiTotal = 120;

    strcpy(pc[4].namaPenyewa, "Citra");
    pc[4].durasiTotal = 180;

    strcpy(pc[7].namaPenyewa, "Dimas");
    pc[7].durasiTotal = 60;

    strcpy(pc[11].namaPenyewa, "Eka");
    pc[11].durasiTotal = 240;
}