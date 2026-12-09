# Pengujian Program: Sistem Operator Warnet


| No. | Skenario / input | Hasil diharapkan | Hasil aktual | Status | Catatan |
| :--- | :--- | :--- | :--- | :--- | :--- |
| 1 | Check-in PC `1` (nama `Raka`, durasi `2` jam), lalu tambah waktu `1` jam. | PC01 aktif, durasi jadi 180 menit, biaya Rp 15.000, pendapatan naik dan tersimpan ke `data/data.txt`. | Sesuai harapan, PC01 muncul di tabel dan data tersimpan. | Berhasil | Alur normal valid. |
| 2 | Check-out semua PC aktif, lalu pilih menu `4` (PC Terisi). | Menampilkan pesan `Belum ada unit PC yang sedang digunakan.` dan PC terisi `00/20`. | Pesan tampil di tabel dan program tidak error. | Berhasil | Kondisi belum ada data. |
| 3 | Menu `6` -> `[1]` nomor PC `8`, lalu menu `6` -> `[2]` nama `dim` dan `a`. | PC08 ketemu lewat Binary Search; `dim` ketemu `Dimas` dan `a` menampilkan beberapa PC yang cocok. | Semua data yang dicari tampil lengkap. | Berhasil | Pencarian ditemukan (case-insensitive & substring). |
| 4 | Menu `6` -> `[2]` masukkan nama `Zaky`. | Muncul pesan data tidak ditemukan. | Pesan `[!] Data PC atau penyewa yang dicari tidak ditemukan.` muncul. | Berhasil | Pencarian tidak ditemukan. |
| 5 | Data awal acak (PC01 40 mnt, PC03 30 mnt, PC05 100 mnt, PC08 5 mnt, PC12 140 mnt). Cek menu `4` dan `5`. | Menu `4` urut sisa waktu terkecil (`PC08`, `PC03`, `PC01`, `PC05`, `PC12`). Menu `5` urut `PC01`-`PC20`. | Urutan pada kedua tampilan sesuai. | Berhasil | Pengurutan Selection Sort. |
| 6 | Input huruf `abc` / angka `9` di menu, check-in PC yang sudah terisi, nama diisi spasi saja. | Semua input salah ditolak dan diminta isi ulang. | Ditolak dengan pesan error `[!]`, program tetap jalan. | Berhasil | Pengujian validasi input. |
| 7 | Masuk menu `1`, lalu tekan `ESC` saat diminta nomor PC. | Check-in batal dan balik ke menu utama. | Awalnya tombol `ESC` tidak merespons. Setelah diperbaiki, langsung batal. | Berhasil (setelah perbaikan) | Kondisi `!izinkan_batal` terbalik di `ui.c`. |
| 8 | Input batas atas: menu `7`, opsi cari `[2]`, atau PC `20`. | Angka batas atas tetap diterima. | Awalnya selalu ditolak. Setelah diperbaiki, diterima normal. | Berhasil (setelah perbaikan) | Syarat di `ui.c` sempat pakai `< max`, bukan `<= max`. |
| 9 | Check-out PC aktif (contoh PC02 biaya Rp 30.000). | PC02 kosong, pendapatan tetap, notifikasi tampil `Rp 30000`. | Awalnya notifikasi tampil `Rp 0`. Setelah diperbaiki, tampil `Rp 30000`. | Berhasil (setelah perbaikan) | `totalTagihan` sempat dibaca setelah `checkOutPC()` mereset biaya ke `0`. |

## Perbaikan dari Hasil Pengujian

* **Bug tombol `ESC` (`src/library/ui.c`):** Di `bacaBarisRealtime()`, kondisi `if (ch == 27 && !izinkan_batal)` diubah jadi `if (ch == 27 && izinkan_batal)`.
* **Bug batas atas angka (`src/library/ui.c`):** Di `bacaInputAngka()`, kondisi `nilai < max` diubah jadi `nilai <= max`.
* **Bug tagihan Rp 0 (`src/main.c`):** Pada `case 2`, baris `int totalTagihan = daftarPC[no - 1].totalBiaya;` dipindah ke sebelum `checkOutPC(daftarPC, no)`.
