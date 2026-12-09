# Pernyataan Penggunaan AI dan Sumber Lain

## Pernyataan Penggunaan AI

Saya menggunakan AI dalam tugas ini. Bantuan yang saya peroleh adalah penjelasan konsep dan sintaks bahasa C, pencarian penyebab bug/error pada kode, masukan terhadap logika program, serta saran contoh implementasi saat menghadapi kebuntuan di fitur lanjutan; bagian yang terpengaruh adalah modul `src/library/algorithm.c`, `src/library/billing.c`, `src/library/ui.c`, `src/library/ui.h`, `src/library/models.h`, `src/main.c`, serta bantuan penyusunan dokumentasi; kontribusi saya adalah merancang masalah dan alur sistem, menulis dan mengintegrasikan kode secara bertahap, menyesuaikan tampilan warna, struktur fungsi, dan fitur pencarian multi-hasil sesuai kebutuhan sendiri, serta melakukan pengujian langsung; dan cara saya memeriksa hasilnya adalah dengan mengompilasi program menggunakan `gcc -Wall -Wextra` hingga tidak ada peringatan, membaca ulang alur kode agar bisa dijelaskan, dan menguji setiap fitur secara langsung di terminal sesuai skenario di `docs/pengujian.md`.

## 3 Interaksi Paling Berpengaruh

### 1. Mencari Informasi dan Membantu Belajar (Tahap Awal sampai Implementasi Inti)
* **Kondisi & Prompt:** Pada awal pengerjaan sampai tahap implementasi fungsi inti dan loop menu utama, saya menggunakan AI untuk mencari tahu sintaks dan fungsi bahasa C yang dibutuhkan agar bisa dipelajari sebelum dipakai di kode. Contoh hal yang saya tanyakan dan pelajari:
  * `typedef struct` dan `typedef enum` — dipakai untuk membungkus atribut satu unit PC (`SesiPC`) serta membuat daftar status PC (`StatusPC`) dan mode tampilan (`ViewMode`) agar lebih mudah dibaca.
  * `scanf(" %49[^\n]", nama)` dan `while (getchar() != '\n');` — dipakai untuk membaca input nama penyewa yang memiliki spasi dan membersihkan sisa karakter *newline* di buffer input supaya tidak melompati input berikutnya.
  * Format lebar kolom pada `printf` seperti `%-15s` dan `%02d` — dipakai untuk merapikan kolom tabel agar sejajar dan menampilkan nomor PC dua digit (`PC01`).
  * Pointer sebagai parameter fungsi (`int *terisi`, `int *pendapatan`) dan fungsi `<string.h>` (`strcpy`, `strcmp`) — dipakai agar `hitungStatistik()` bisa mengembalikan beberapa angka sekaligus serta menyalin dan membandingkan string.
* **Ringkasan keluaran:** Penjelasan singkat mengenai cara kerja masing-masing sintaks beserta contoh pemakaiannya di bahasa C.
* **Bagian yang diterima / diubah / ditolak:** Konsep dan sintaks dasar diterima untuk dipelajari, lalu diterapkan sendiri ke dalam struktur modul `models.h`, `billing.c`, `algorithm.c`, `ui.c`, dan `main.c`.
* **Cara memeriksa hasil:** Mencoba langsung tiap sintaks di program, mengompilasi lewat `Makefile`, dan mengecek apakah hasil input-output dan tabel di terminal tampil sesuai yang diharapkan.

### 2. Mencari Penyebab Error, Masukan Kode, dan Saran Logika (Tahap UI & Pengembangan Pencarian)
* **Kondisi & Prompt:** Saat membangun modul `ui.c` dan menyambungkannya ke `main.c`, saya meminta bantuan untuk mengecek kenapa bagian body tabel di `VIEW_PC_TERISI` tidak muncul, meminta masukan atas kode `billing.c`, serta meminta saran logika agar pencarian nama penyewa bisa *case-insensitive* dan menampilkan lebih dari satu hasil dengan potongan nama (*substring*).
* **Ringkasan keluaran:** Ditemukan bug *infinite loop* di `ui.c` (kondisi loop tertulis `jumlah_aktif` bukan `i < jumlah_aktif` dan increment tertulis `i++` bukan `j++`), ditemukan typo di `sortByNomorPC`, serta diberikan saran memakai `tolower()` dari `<ctype.h>` dan array `hasil[]` untuk menampung banyak indeks hasil pencarian.
* **Bagian yang diterima / diubah / ditolak:** Perbaikan bug loop dan saran array `hasil[]` diterima. Untuk logika pencarian, saya memilih tetap memisahkan fungsi helper `caseInsensitive` dan `matchSubstring`, tetapi menggabungkan pemanggilannya dalam satu loop `for` di `linearSearchByPenyewa()`.
* **Cara memeriksa hasil:** Mengompilasi ulang dengan `-Wall -Wextra` lalu menguji tampilan `VIEW_PC_TERISI`, `VIEW_SEMUA_PC`, dan `VIEW_HASIL_CARI` dengan kata kunci huruf besar/kecil maupun potongan nama seperti `dim` dan `a`.

### 3. Meminta Saran Contoh Kode Saat Buntu pada Fitur Lanjutan (Tahap Realtime hingga Input Non-Blocking)
* **Kondisi & Prompt:** Saat mengembangkan program agar waktu berjalan realtime berbasis `time_t`, menyimpan data ke `data/data.txt`, memakai warna ANSI, menghilangkan kedip layar dengan `FrameBuffer`, dan membuat input realtime yang bisa dibatalkan dengan `ESC`, saya sempat buntu di beberapa bagian teknis sehingga meminta saran tahapan pengerjaan serta contoh implementasinya untuk diterapkan ke proyek saya.
* **Ringkasan keluaran:** Saran alur pengerjaan bertahap (dari `time_t`, file I/O, formatter warna, `FrameBuffer` + `UIContext`, sampai `_kbhit`/`_getch` untuk input realtime) beserta contoh kode penerapannya.
* **Bagian yang diterima / diubah / ditolak:** Konsep `time_t`, persistensi `data/data.txt`, `FrameBuffer`, dan input realtime diterima dan diterapkan. Bagian yang saya ubah: mengubah skema warna dan kolom panel atas sesuai keinginan saya (menghapus kolom `Kosong` dan menggantinya dengan `Hampir Habis`).
* **Cara memeriksa hasil:** Menjalankan program di terminal Windows, mengecek perubahan timer per detik, mengecek isi `data/data.txt` setelah keluar-masuk program.

## Sumber Pustaka dan Referensi yang Digunakan


* **Referensi Dasar Bahasa C:** [W3Schools C Tutorial](https://www.w3schools.com/c/) — digunakan sebagai referensi sintaks dasar C, fungsi, array, struct, dan manajemen file.
* **Referensi Selection Sort:** [GeeksforGeeks - C Program for Selection Sort](https://www.geeksforgeeks.org/c/c-program-for-selection-sort/) — digunakan sebagai acuan algoritma Selection Sort pada `sortBySisaWaktu()` dan `sortByNomorPC()` di `src/library/algorithm.c`.
* **Referensi Binary Search:** [GeeksforGeeks - Binary Search](https://www.geeksforgeeks.org/dsa/binary-search/) — digunakan sebagai acuan algoritma Binary Search pada `binarySearchByNomorPC()` di `src/library/algorithm.c`.
* **Referensi Linear Search:** [GeeksforGeeks - C Program for Linear Search](https://www.geeksforgeeks.org/c/c-c-program-for-linear-search/) — digunakan sebagai acuan algoritma Linear Search pada `linearSearchByPenyewa()` di `src/library/algorithm.c`.
