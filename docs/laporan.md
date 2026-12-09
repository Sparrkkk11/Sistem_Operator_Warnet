# Laporan Akhir: Sistem Operator Warnet

## 1. Analisis Masalah & Bukti Pengamatan (Empathize)

* **Pengguna Utama:** Operator warnet yang masih mengelola unit PC secara manual.
* **Masalah:** Operator sering harus memantau bilik PC secara langsung dan mengatur durasi main pelanggan memakai timer fisik secara terpisah, sehingga kurang efisien ketika jumlah pelanggan mulai ramai.
* **Bukti Pengamatan:** Dari pengamatan saat berada di warnet dengan sistem operator manual, operator harus bolak-balik mengecek bilik PC dan melihat timer fisik satu per satu. Akibatnya, cukup sulit mengetahui unit PC mana yang waktunya paling cepat habis serta lambat saat perlu mencari data pelanggan yang ingin menambah waktu.

## 2. Solusi dan Alur Kerja Program

Program ini dibuat berbasis terminal (CLI) menggunakan bahasa C untuk membantu operator memantau 20 unit PC (`PC01`–`PC20`) dari satu layar. Sistem berjalan dengan skema bayar di awal (pendapatan langsung bertambah saat Check-in atau Tambah Waktu) dan tetap tersimpan saat Check-out.

**Alur utama program:**
1. Program memuat data sesi dari `data/data.txt` (atau membuat 5 data contoh jika file belum ada) lalu menyiapkan tampilan terminal.
2. Selama program aktif, sistem menyinkronkan sisa waktu tiap PC dengan jam komputer secara realtime (`time_t`) dan memperbarui status (`AKTIF`, `HAMPIR_HABIS` jika sisa ≤ 10 menit, atau `WAKTU_HABIS` jika sisa 0).
3. Layar menampilkan panel atas (statistik, jam, pendapatan, peringatan), viewport dinamis (PC terisi / seluruh PC / hasil cari), dan menu operator (`0`–`7`).
4. Operator bisa melakukan Check-in, Check-out, Tambah Waktu, ganti tampilan, cari PC, simulasi waktu (+10 menit), atau membatalkan aksi dengan `ESC`.
5. Setiap perubahan transaksi dan saat keluar program (`0`), data otomatis disimpan ke `data/data.txt`.

## 3. Rancangan Data Final

Data utama disimpan menggunakan *array of struct* `SesiPC daftarPC[MAX_PC]` (`MAX_PC = 20`, `TARIF_PER_JAM = 5000`, `BATAS_HAMPIR_HABIS_DETIK = 600`) di `src/library/models.h`:

* `SesiPC`: menyimpan `nomorPC`, `namaPenyewa[50]`, `durasiTotal` (menit), `durasiTerpakai` (menit), `sisaWaktu` (menit), `sisaDetik` (detik realtime), `totalBiaya`, `status` (`enum StatusPC`: `KOSONG`, `AKTIF`, `HAMPIR_HABIS`, `WAKTU_HABIS`), `waktuMulai` (`time_t`), dan `waktuSelesai` (`time_t`).
* `UIContext` (`src/library/ui.h`): menyimpan state tampilan layar (`daftarPC`, `jumlahPC`, `activeView` dengan `enum ViewMode`, `hasilCari[MAX_PC]`, `jumlahHasilCari`, serta pesan notifikasi sementara `pesanStatus`, `pesanIsError`, `pesanExpiredAt`).
* Penyimpanan file (`data/data.txt`): menyimpan `PENDAPATAN_SELESAI` dan data 20 unit PC dengan pemisah `|`.

## 4. Pembagian Modul dan Fungsi

Program dibagi menjadi empat berkas sumber agar tanggung jawab tiap bagian jelas:

* **`src/library/billing.c`** (data, transaksi, waktu & file): `initDataPC`, `muatDataDariFile`, `simpanDataKeFile`, `getDataFilePath`, `checkInPC`, `checkOutPC`, `tambahWaktuPC`, `sinkronisasiWaktuRealtime`, `updateSiklusWaktu`, `hitungStatistik`, `hitungWaktuHabis`.
* **`src/library/algorithm.c`** (pengurutan & pencarian): `sortBySisaWaktu`, `sortByNomorPC`, `binarySearchByNomorPC`, `linearSearchByPenyewa` (dibantu `caseInsensitive` dan `matchSubstring`).
* **`src/library/ui.c`** (tampilan terminal & input): `initUI`, `bersihkanLayarPenuh`, `setPesanStatus`, `renderPanelStatik`, `renderViewportDinamis`, `renderPanelBawah`, `renderDashboard` (menggunakan `FrameBuffer` agar layar tidak berkedip), `bacaInputAngka`, `bacaInputTeks`.
* **`src/main.c`**: mengatur inisialisasi, loop menu operator `0`–`7`, dan menghubungkan semua modul.

## 5. Pemilihan Algoritma Sorting dan Searching

* **Selection Sort (`sortBySisaWaktu` dan `sortByNomorPC`):** Dipilih karena jumlah data tetap dan kecil (`MAX_PC = 20`), sehingga prosesnya tetap cepat, sederhana, dan hemat pertukaran (*swap*) elemen `struct SesiPC`. Pada tampilan PC terisi, pengurutan memakai `sisaDetik` terkecil (dengan *tie-breaker* `nomorPC`) agar PC yang hampir habis selalu di atas.
* **Binary Search (`binarySearchByNomorPC`):** Dipilih untuk pencarian berdasarkan nomor PC karena nomor PC unik dan berupa angka. Sebelum Binary Search dipanggil, data dipastikan terurut menaik terlebih dahulu dengan `sortByNomorPC()`.
* **Linear Search (`linearSearchByPenyewa`):** Dipilih untuk pencarian berdasarkan nama penyewa karena data tidak diurutkan berdasarkan nama. Pencarian dibuat *case-insensitive* dan mendukung potongan nama (*substring*), serta mampu mengembalikan lebih dari satu unit PC ke array `hasil[]` jika ada beberapa nama yang cocok.

## 6. Batasan Sistem

* Program hanya menghitung dan mencatat waktu serta biaya di sisi komputer operator; tidak terhubung lewat jaringan untuk mengunci atau mematikan komputer klien secara fisik.
* Fitur tampilan warna ANSI dan input *non-blocking* realtime (`_kbhit`/`_getch`) dioptimalkan untuk terminal Windows (MinGW GCC).
