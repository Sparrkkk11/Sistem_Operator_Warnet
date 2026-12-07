#include "library/models.h"
#include "library/billing.h"

#include <stdio.h>

int main(){
    SesiPC daftarPC[MAX_PC];

    initDataPC(daftarPC, MAX_PC);

    printf("=== DATA AWAL UNIT PC (non-final ===)\n");
    for (int i = 0; i < MAX_PC; i++) {
        printf("PC %02d | Penyewa %-10s | Durasi: %d menit\n", 
                daftarPC[i].nomorPC,
                daftarPC[i].namaPenyewa,
                daftarPC[i].durasiTotal
        );
    }

    return 0;
}