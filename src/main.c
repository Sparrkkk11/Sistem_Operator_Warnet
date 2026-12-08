#include "library/models.h"
#include "library/billing.h"
#include "library/ui.h"

#include <stdio.h>

int main(){
    SesiPC daftarPC[MAX_PC];
    initDataPC(daftarPC, MAX_PC);

    renderPanelStatik(6, 14, 2, 20000);
    renderViewportDinamis(daftarPC, MAX_PC, VIEW_PC_TERISI, -1);
    renderPanelBawah();
    bacaInputAngka(0, 7);

    return 0;
}