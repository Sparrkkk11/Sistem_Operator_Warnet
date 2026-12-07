# Rancangan: Sistem Operator Warnet

## 1. Rancangan Flowchart

![Flowchart](./image/Sistem%20Operator%20Warnet.jpg)

## 2. Rancangan Struct

```c
#define MAX_PC 20
#define TARIF_PER_JAM 5000

typedef enum {
    KOSONG = 0,
    AKTIF = 1,
    HAMPIR_HABIS = 2,
    WAKTU_HABIS = 3
} StatusPC;

typedef enum {
    VIEW_PC_TERISI = 0;
    VIEW_HASIL_CARI = 1;
    VIEW_SEMUA_PC = 2;
} ViewMode;

typedef struct {
    int nomorPC;
    char namaPenyewa[50];
    int durasiTotal;
    int durasiTerpakai;
    int sisaWaktu;
    int totalBiaya;
    StatusPC status;
} SesiPC;
```

## 3. Daftar Fungsi

* ### Modul `billing.c` (Pengolahan Data & Transaksi):
  * `void initDataPC(SesiPC pc[], int jumlah)`\
  Mengisi 20 slot awal dan 5 data contoh aktif.
  * `void updateSiklusWaktu(SesiPC pc[], int jumlah, int tambah_menit)`\
  Menambah progres durasi dan memperbarui status (AKTIF $\rightarrow$ HAMPIR_HABIS $\rightarrow$ WAKTU_HABIS).
  * `void hitungStatistik(SesiPC pc[], int jumlah, int *terisi, int *kosong, int *hampir_habis, int *pendapatan)`\
  Menghitung ringkasan angka untuk panel atas statik.
  * `int checkInPC(SesiPC pc[], int no_pc, char nama[], int paket_jam)`\
  Mengaktifkan PC kosong dengan data penyewa baru.
  * `int checkOutPC(SesiPC pc[], int no_pc)`\
  Mengakhiri sesi PC dan mereset status menjadi KOSONG.
  * `int tambahWaktuPC(SesiPC pc[], int no_pc, int tambahan_jam)`\
  Menambah durasi paket dan biaya pada PC aktif.
* ### Modul `algorithm.c` (Sorting & Searching):
  * `void sortBySisaWaktu(SesiPC temp[], int jumlah_aktif)`\
  Mengurutkan daftar PC terisi dari sisa waktu terkecil (Selection).
  * `void sortByNomorPC(SesiPC pc[], int jumlah)`\
  Memastikan array terurut berdasarkan nomor PC sebelum Binary Search.
  * `int binarySearchByNomorPC(SesiPC pc[], int jumlah, int target_no)`\
  Mencari indeks PC berdasarkan nomor unit.
  * `int linearSearchByPenyewa(SesiPC pc[], int jumlah, char keyword[])`\
  Mencari indeks PC berdasarkan nama pelanggan.
* ### Modul `ui.c` (Dual Panel & Validasi):
  * `void renderPanelStatik(int terisi, int kosong, int hampir_habis, int pendapatan)`\
  Menampilkan baris ringkasan atas.
  * `void renderViewportDinamis(SesiPC pc[], int jumlah, ViewMode mode, int indeks_cari)`\
  Menampilkan tabel sesuai ViewMode (PC_TERISI, HASIL_CARI, atau SEMUA_PC).
  * `void renderPanelBawah()`\
  Menampilkan daftar opsi menu operator.
  * `int bacaInputAngka(int min, int max)`\
  Validasi input menu dan rentang nomor PC.

## 4. Kode Non-Final

* ### `models.h`

```h
#ifndef MODELS_H
#define MODELS_H

#define MAX_PC 20

typedef struct {
    int nomorPC;
    char namaPenyewa[50];
    int durasiTotal; //dalam menit
} SesiPC;

#endif
```

* ### `billing.h`

```h
#ifndef BILLING_H
#define BILLING_H

#include "models.h"

void initDataPC(SesiPC pc[], int jumlah);

#endif
```

* ### `billing.c`

```c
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
```

* ### `main.c`

```c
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
```

* ### `Makefile`

```Makefile
TARGET = main.exe
SRCS = main.c library/billing.c
CFLAGS = -Ilibrary

all:
	@gcc $(CFLAGS) $(SRCS) -o $(TARGET)

run: all
	@./$(TARGET)

clean:
	@del /Q /F $(TARGET)

dev: all run clean
```

## 5. Kendala & Upaya

* **Kendala:** Saat menjalan program itu karena program menggunakan sistem modular, tidak bisa hanya menjalankan `main.c` saja, sehingga program error `undefined reference to 'initDataPC'`. Maksud dari error tersebut adalah compiler menemukan pemanggilan fungsi `iniDataPC`, tetapi tidak menemukan kode isi dari fungsi tersebut, karena isi dari kode nya berada di `billing.c` yang mana file tersebut tidak terkompilasi dan jalan bersamaan dengan `main.c`.
* **Upaya Perbaikan:** Membuat file `Makefile`, agar bisa membuat perintah runner unik yang bisa menjalankan kompilasi dan runner dengan beberapa file sekaligus. Runner unik tersebut juga dibuat agar selalu menghapus file `.exe` setelah program selesai dijalankan. Karena diketentuan, file `.exe` tidak perlu disertakan di repositori.