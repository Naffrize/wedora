# WEDORA — Wedding Organizer

Aplikasi web wedding organizer untuk mengatur vendor, checklist, timeline, dan anggaran pernikahan.

## Tech Stack

- **Backend**: C++17 (httplib.h + nlohmann/json)
- **Database**: MariaDB (via XAMPP)
- **Frontend**: Vanilla HTML / CSS / JavaScript (Single Page Application)

## Prasyarat

1. **XAMPP** — untuk MySQL/MariaDB (cukup modul MySQL; Apache tidak dipakai)
2. **MSYS2** (https://www.msys2.org, install di `C:\msys64`) — untuk compiler C++. Setelah install, buka terminal **MSYS2 MINGW64** lalu jalankan:
   ```bash
   pacman -S --needed mingw-w64-x86_64-gcc mingw-w64-x86_64-make mingw-w64-x86_64-libmariadbclient
   ```
3. Koneksi internet saat membuka aplikasi (foto bawaan vendor dimuat dari Unsplash)

> File `.exe` hasil compile di satu laptop tidak bisa langsung dijalankan di laptop lain tanpa MSYS2 (butuh DLL dari `C:\msys64\mingw64\bin`). Compile ulang di laptop masing-masing.

## Cara Menjalankan

### 1. Setup Database

Buka XAMPP, start MySQL, lalu jalankan 4 file SQL di folder `database/` secara berurutan (server WEDORA harus mati):

- **phpMyAdmin** (http://localhost/phpmyadmin): tab **Import** → pilih `database/01_buat_database.sql` → **Import**. Ulangi untuk `02_skema.sql`, `03_data_contoh.sql`, lalu `08_data_contoh_tingkat.sql`.
- **atau terminal MySQL** (`C:\xampp\mysql\bin\mysql.exe -u root`):
  ```sql
  source database/01_buat_database.sql
  source database/02_skema.sql
  source database/03_data_contoh.sql
  source database/08_data_contoh_tingkat.sql
  ```

> **Database baru cukup 4 file di atas, sekali saja.** `02_skema.sql` sudah memuat semua fitur terbaru. File di `database/migrasi_db_lama/` **jangan dijalankan** untuk database baru (sebagian akan error karena kolomnya sudah ada). Jangan juga menjalankan ulang `02_skema.sql` setelah database berisi data: semua tabel akan dihapus.

Ini akan membuat:
- Database `wedora_db`
- User `wedora` (password: `wedora123`)
- Tabel: users, vendors, wilayah_provinsi, wilayah_kota, wilayah_kecamatan, wedding_plan, vendor_dipilih, checklist_tasks, timeline_events, expenses
- Data wilayah (38 provinsi, ±110 kota/kabupaten utama, kecamatan Samarinda, Balikpapan, Bontang, Jakarta Selatan)
- Data contoh (admin, 27 vendor dengan lokasi = 3 per kategori × 3 tingkat harga, tugas, budget)

#### Khusus database versi lama (`database/migrasi_db_lama/`)

Bagian ini **hanya** untuk yang sudah punya `wedora_db` dari versi WEDORA sebelumnya dan ingin memperbaruinya tanpa kehilangan data. Jalankan hanya migrasi yang belum pernah dijalankan.

**Sudah punya database WEDORA versi lama?** (versi di mana semua akun berbagi satu wedding plan)
Jangan jalankan 02 (akan menghapus data). Matikan server, lalu jalankan sekali:

```sql
source database/migrasi_db_lama/05_migrasi_multi_user.sql
```

Data lama dipertahankan dan menjadi milik akun admin. Server akan menolak start dengan pesan yang jelas jika migrasi ini belum dijalankan.

**Database sudah ada dan belum punya fitur lokasi vendor?** Matikan server, lalu jalankan sekali:

```sql
source database/migrasi_db_lama/06_migrasi_lokasi_vendor.sql
```

Tabel wilayah dan kolom baru di tabel `vendors` (deskripsi, telepon, alamat, lokasi, kisaran harga) ditambahkan; vendor lama tidak dihapus, hanya belum punya lokasi. Lengkapi lewat Admin → tombol **Ubah**. (Memakai sintaks MariaDB/XAMPP.)

**Database sudah ada dan belum punya fitur tingkat harga (Hemat/Menengah/Premium)?** Matikan server, lalu jalankan sekali:

```sql
source database/migrasi_db_lama/07_migrasi_tingkat_harga.sql
```

Menambahkan kolom `vendors.tingkat_manual` dan tabel `batas_harga` (batas per kategori, global untuk semua pengguna). Aman diulang. Untuk melengkapi contoh vendor menjadi 27 (3 per kategori × 3 tingkat), jalankan juga `database/08_data_contoh_tingkat.sql`.

**Database sudah ada dan belum punya kolom waktu pilih vendor (untuk rekap admin)?** Matikan server, lalu jalankan `database/migrasi_db_lama/09_migrasi_rekap.sql` (menambah `vendor_dipilih.waktu_pilih`).

**Database sudah ada dan belum pakai hash password ber-salt?** Matikan server, lalu jalankan `database/migrasi_db_lama/10_migrasi_keamanan.sql` (menambah `users.salt`, re-hash admin tetap `admin123`, akun lama di-reset). Pemilik akun lama cukup **daftar ulang dengan email yang sama**: password baru dipasang dan data wedding plan lamanya tetap ada.

### 2. Compile Server

Buka terminal **MSYS2 MINGW64** (atau Git Bash), lalu masuk ke folder proyek. Folder boleh di mana saja, tidak harus di `htdocs`:

```bash
export PATH="/c/msys64/mingw64/bin:$PATH"   # hanya perlu di Git Bash
cd /c/xampp/htdocs/wedora                    # sesuaikan dengan lokasi folder

# Cara 1: Pakai Makefile (di MSYS2 perintahnya mingw32-make, bukan make)
mingw32-make all       # membuat wedora.exe, wedora_server.exe, wedora_test.exe

# Cara 2: Manual
g++ -std=c++17 -Wall -Wextra -D_WIN32_WINNT=0x0A00 -O1 \
  Server.cpp Database.cpp Utils.cpp Vendor.cpp ChecklistTask.cpp \
  TimelineEvent.cpp Expense.cpp Budget.cpp User.cpp WeddingPlan.cpp \
  Report.cpp SeedData.cpp TimelineGenerator.cpp \
  -o wedora_server.exe -lmariadb -lws2_32 -pthread
```

> Jangan menambah data lewat SQL/phpMyAdmin **saat server sedang berjalan** — server menyimpan ulang tabel dari memorinya sehingga data tersebut akan tertimpa. Matikan server dulu, atau tambah lewat halaman Admin.

### 3. Jalankan Server

Cara termudah di Windows: **klik dua kali `jalankan_server.bat`**. File ini memasang PATH MSYS2 (DLL MariaDB), menjalankan server dari folder proyek, lalu membuka browser. Untuk mode tanpa database: `jalankan_server.bat --memori`.

Atau dari terminal MSYS2, di dalam folder proyek (supaya folder `public/` ditemukan):

```bash
./wedora_server.exe
```

Server berjalan di **http://localhost:8080**. Biarkan terminal tetap terbuka; tutup terminal atau tekan Ctrl+C untuk mematikan server.

### Program Konsol & Pengujian

```bash
./wedora.exe            # program konsol (menu 8: polymorphism, 9-10: laporan .txt, 11: paket vendor, 12: laporan Excel)
mingw32-make test       # menjalankan 122 skenario uji di tests.cpp
python tests_api.py     # uji API (server harus berjalan; butuh: pip install requests)
```

### 4. Login

- **Admin**: `admin@wedora.id` / `admin123`
- Atau daftar akun baru lewat halaman Register

Password minimal **8 karakter** dan harus mengandung **huruf dan angka**. Password disimpan sebagai hash dengan **salt** per akun. Setelah **5 kali salah login**, akun terkunci sementara selama **5 menit**.

Akun non-admin yang sudah ada sebelum `10_migrasi_keamanan.sql` dijalankan akan di-reset. Saat login, akun seperti ini mendapat pesan untuk **daftar ulang di halaman Register dengan email yang sama**. Data wedding plan lamanya tetap miliknya.

## Struktur Folder

```
wedora/
├── public/              # Frontend (static files)
│   ├── index.html       # Halaman utama SPA
│   ├── style.css        # Stylesheet
│   ├── script.js        # Logika frontend
│   └── assets/          # Gambar dekorasi (PNG)
├── database/            # SQL scripts
│   ├── 01_buat_database.sql      # database baru: jalankan 01, 02, 03, 08
│   ├── 02_skema.sql
│   ├── 03_data_contoh.sql
│   ├── 08_data_contoh_tingkat.sql
│   └── migrasi_db_lama/          # hanya untuk memperbarui database versi lama
│       ├── 04_migrasi_role.sql
│       ├── 05_migrasi_multi_user.sql
│       ├── 06_migrasi_lokasi_vendor.sql
│       ├── 07_migrasi_tingkat_harga.sql
│       ├── 09_migrasi_rekap.sql
│       └── 10_migrasi_keamanan.sql
├── lib/                 # Library header-only
│   ├── httplib.h        # HTTP server library
│   └── json.hpp         # JSON library
├── Server.cpp           # HTTP server & API endpoints
├── Wilayah.h            # Provinsi → Kota/Kabupaten → Kecamatan
├── Database.cpp/h       # Koneksi & query MariaDB
├── WeddingPlan.cpp/h    # Logika wedding plan
├── Budget.cpp/h         # Logika anggaran
├── Vendor.cpp/h         # Logika vendor
├── ChecklistTask.cpp/h  # Logika checklist
├── TimelineEvent.cpp/h  # Logika timeline
├── Report.cpp/h         # Laporan (.txt dan Excel .xlsx)
├── Excel.cpp/h          # Penulis file Excel .xlsx tanpa library (XML + ZIP)
├── TingkatHarga.cpp/h   # Tingkat harga vendor & tingkat anggaran (Hemat/Menengah/Premium)
├── PaketVendor.cpp/h    # Paket vendor per tingkat (satu vendor per kategori)
├── ChecklistOtomatis.cpp/h # Checklist yang tercentang sendiri dari alur (juga dipakai Timeline)
├── User.cpp/h           # Logika user & auth
├── SeedData.cpp/h       # Data awal
├── TimelineGenerator.cpp/h
├── Utils.cpp/h          # Utility functions
├── main.cpp             # Program konsol
├── tests.cpp            # Skenario uji class C++
├── tests_api.py         # Skenario uji API (Python)
├── Makefile             # Build script
└── README.md
```

## Fitur

Setiap akun punya wedding plan, checklist, timeline, dan budget **sendiri**. Katalog vendor dipakai bersama dan dikelola admin.

- **Alur Perencanaan** — Menu dan Dashboard mengikuti satu alur bernomor: **1 Wedding Plan → 2 Budget → 3 Pilih Vendor → 4 Checklist → 5 Laporan**. Dashboard dan Timeline diawali kartu alur (status tiap langkah, langkah berikutnya disorot, bisa diklik). Setiap halaman alur punya tombol "← sebelumnya / Lanjut →"
- **Dashboard** — Alur perencanaan dan Wedding Timeline di bagian atas, lalu ringkasan budget, vendor, checklist, dan progress
- **Wedding Plan** — Hanya detail pernikahan (pasangan, tanggal, lokasi, konsep, jumlah tamu). Pemilihan vendor dipusatkan di langkah 3 supaya tidak membingungkan
- **Tingkat anggaran (Low/Medium/High)** — Total budget pengguna dikelompokkan menjadi **Hemat (Low)**, **Menengah (Medium)**, atau **Premium (High)**. Batasnya = jumlah batas harga semua kategori (bawaan: Hemat sampai Rp54,5 juta, Menengah sampai Rp160 juta, di atasnya Premium) dan ikut berubah jika admin mengubah batas per kategori. Tingkat langsung terlihat saat mengetik total budget
- **Pilih Vendor (langkah 3)** — Satu halaman dengan dua tab: **Paket sesuai budget** dan **Pilih satu per satu (custom)**. Tab paket: Tiga paket (Hemat, Menengah, Premium), masing-masing satu vendor per kategori sesuai tingkat harga (vendor setingkat termurah; jika tidak ada, tingkat terdekat). Paket yang direkomendasikan = setingkat anggaran, atau tingkat di bawahnya jika tidak muat di sisa budget. Paket **bisa di-custom**: centang/lewati kategori dan ganti vendornya, total langsung dihitung, lalu semua vendor dipilih sekaligus (semua atau tidak sama sekali, tidak melebihi sisa budget). Kategori yang sudah punya vendor pilihan tidak diubah. Vendor yang sudah dipilih bisa dibatalkan langsung dari tabel paket lewat tombol ✕ di ujung kanan barisnya (dengan konfirmasi); jika semua kategori terisi, halaman menampilkan status lengkap
- **Vendors** — Pilih vendor dari 9 kategori (WO, Venue, Catering, Decoration, MUA, Bridal Attire, Documentation, Entertainment, Invitation); memilih vendor otomatis mencatat pengeluaran. Daftar bisa disaring berdasarkan **lokasi bertingkat** (Provinsi → Kota/Kabupaten → Kecamatan opsional), kategori, **tingkat harga** (Hemat/Menengah/Premium), dan nama vendor. Pengguna boleh memilih kota lebih dulu (provinsi terisi otomatis). Kartu vendor menampilkan lokasi, kisaran harga, lencana tingkat, deskripsi, dan tombol WhatsApp
- **Checklist** — Dua bagian: **Otomatis dari alur** (11 tugas: isi detail pernikahan, tentukan konsep & anggaran, dan pilih vendor tiap kategori) yang **tercentang sendiri** saat langkahnya selesai dan hilang centangnya jika vendor dibatalkan; serta **Tugas tambahan** yang ditambah, dicentang, di-uncheck, dan dihapus manual. Hitungan di Dashboard, Laporan, dan Excel memakai gabungan keduanya
- **Timeline** — Menu kedua setelah Dashboard. Jadwal otomatis dari tanggal pernikahan (termasuk memilih WO), vendor terpilih, dan tenggat checklist, plus event tambahan. Tiap item punya tombol aksi: item vendor → "Pilih vendor X" (Vendors dengan kategori itu) atau "Lihat paket"; item tugas → "Tandai selesai"; perencanaan → "Isi konsep" / "Atur budget"; hari H → "Lihat laporan"
- **Budget** — Atur total anggaran (paling atas, dengan tingkat anggaran), tambah/hapus pengeluaran manual, breakdown per kategori
- **Tab Pilih satu per satu** — Filter seperti di atas, ditambah saran "Tampilkan vendor [tingkat anggaranmu] saja"
- **Laporan** — Tabel vendor dipilih dan rincian anggaran per kategori, cetak, dan **unduh laporan Excel (.xlsx)** berisi 5 lembar bertabel: Ringkasan, Vendor Dipilih, Anggaran, Checklist, Timeline
- **Admin Panel** — Kelola role pengguna dan katalog vendor: nama, kategori, deskripsi, telepon/WhatsApp, provinsi, kota/kabupaten, kecamatan, alamat lengkap, harga atau kisaran harga, **tingkat harga (otomatis/manual)**, dan foto. Kota/kabupaten atau kecamatan yang belum ada bisa ditambah langsung dari form. Admin juga bisa mengubah **batas tingkat harga per kategori** dan melihat **rekap vendor dipilih** di bagian atas halaman Admin: daftar pengguna dengan ringkasan budget (tingkat anggaran, total budget, kategori terisi, total harga vendor, sisa); tombol **Lihat Rekap** membuka rekap lengkap satu pengguna (satu per satu): detail pernikahan, budget (total, terpakai, sisa, tingkat), vendor yang dipilih beserta kategori yang belum terisi, rincian anggaran per kategori, pengeluaran di luar vendor, dan progres checklist, plus unduh Excel untuk pengguna itu. Statistik total per kategori & tingkat dilipat di bawahnya. Rekap bisa **diunduh sebagai Excel** (3 lembar) atau dicetak (hanya bagian rekap).
- **Settings** — Ubah nama dan password

## Deploy

Server adalah satu file program yang menyajikan API sekaligus folder `public/`. Yang perlu dibawa ke server tujuan: program hasil compile, folder `public/`, dan database MariaDB/MySQL.

1. **Siapkan database** di server tujuan (jalankan 01, 02, dan opsional 03). Ganti password `wedora123` di `01_buat_database.sql` dengan password yang kuat.
2. **Compile di server tujuan.** Windows: seperti di atas. Linux (Ubuntu/Debian):
   ```bash
   sudo apt install g++ make libmariadb-dev
   g++ -std=c++17 -O1 Server.cpp Database.cpp Utils.cpp Vendor.cpp ChecklistTask.cpp \
     TimelineEvent.cpp Expense.cpp Budget.cpp User.cpp WeddingPlan.cpp Report.cpp \
     SeedData.cpp TimelineGenerator.cpp -o wedora_server -lmariadb -pthread
   ```
3. **Atur konfigurasi lewat environment variable** (semua opsional):

   | Variabel | Bawaan | Fungsi |
   |---|---|---|
   | `WEDORA_DB_HOST` | `127.0.0.1` | Host database |
   | `WEDORA_DB_PORT` | `3306` | Port database |
   | `WEDORA_DB_USER` | `wedora` | User database |
   | `WEDORA_DB_PASS` | `wedora123` | Password database |
   | `WEDORA_DB_NAME` | `wedora_db` | Nama database |
   | `WEDORA_PORT` | `8080` | Port web server |
   | `WEDORA_HOST` | `0.0.0.0` | Alamat yang didengarkan (`127.0.0.1` jika di belakang reverse proxy) |
   | `WEDORA_CORS_ORIGIN` | `*` | Origin yang boleh memanggil API dari domain lain |

4. **Jalankan dari folder project** (agar `public/` ditemukan): `./wedora_server`
5. **Setelah online:** login sebagai admin dan **ganti password admin** lewat Settings.
6. **HTTPS:** server ini HTTP biasa. Untuk diakses publik, pasang di belakang reverse proxy ber-HTTPS (mis. Nginx + Let's Encrypt, atau Cloudflare Tunnel) supaya token login dan password tidak terkirim tanpa enkripsi.

Catatan: sesi login disimpan di memori, jadi pengguna perlu login ulang setelah server di-restart. Folder `public/uploads/` (foto vendor) dan `laporan/` perlu ikut di-backup.

## Filter Lokasi Vendor (API)

Lokasi disimpan sebagai id wilayah di tabel `vendors` (`provinsi_id`, `kota_id`, `kecamatan_id`), bukan teks alamat, sehingga filter tetap akurat dan tetap berfungsi setelah server dimatikan dan dijalankan kembali.

| Endpoint | Fungsi |
|---|---|
| `GET /api/vendors?provinsi=&kota=&kecamatan=&kategori=&q=` | Daftar vendor; semua parameter opsional dan digabung (AND). `q` mencari nama vendor |
| `GET /api/wilayah/provinsi` | Daftar provinsi |
| `GET /api/wilayah/kota[?provinsi=ID]` | Daftar kota/kabupaten (semua, atau satu provinsi) |
| `GET /api/wilayah/kecamatan[?kota=ID]` | Daftar kecamatan |
| `POST /api/wilayah/kota` (admin) | Tambah kota/kabupaten: `{provinsiId, nama, tipe}` |
| `POST /api/wilayah/kecamatan` (admin) | Tambah kecamatan: `{kotaId, nama}` |

Aturan: provinsi dan kota wajib diisi untuk vendor baru; kecamatan opsional; kota harus berada di provinsi yang dipilih dan kecamatan di kota yang dipilih. Vendor yang sedang dipilih pengguna tetap bisa diubah lokasi, kontak, dan deskripsinya (nama, kategori, dan harga terkunci karena sudah tercatat di budget).

## Paket Vendor & Laporan (API)

| Endpoint | Fungsi |
|---|---|
| `GET /api/budget` | Ditambah `tingkatAnggaran` (`hemat`/`menengah`/`premium`, `null` jika budget 0) dan `batasAnggaran` `{hemat, menengah}` |
| `GET /api/paket` | Tiga paket + `tingkatAnggaran`, `rekomendasi`, sisa budget; tiap paket: `item` per kategori, `totalBaru`, `cukup` |
| `POST /api/paket/terapkan` | Pilih banyak vendor sekaligus: `{vendorIds: [..]}`. Ditolak semua jika ada yang sudah dipilih/tidak ada atau total melebihi sisa budget |
| `GET /api/reports/excel` | Unduh laporan pengguna (.xlsx, 5 lembar) |
| `GET /api/admin/rekap` (admin) | Rekap vendor dipilih + `perPengguna` |
| `GET /api/admin/rekap/excel` (admin) | Unduh rekap (.xlsx, 3 lembar) |
| `GET /api/admin/rekap/pengguna/{id}` (admin) | Rekap lengkap satu pengguna (pernikahan, budget, pengeluaran, vendor, checklist) |
| `GET /api/admin/rekap/pengguna/{id}/excel` (admin) | Unduh laporan Excel satu pengguna |

File .xlsx dibuat oleh class `BukuExcel` (Excel.cpp) tanpa library tambahan: XML Office Open XML dibungkus ZIP, dengan header berwarna, garis tabel, format Rupiah dan persen, serta baris total. Sudah diuji terbuka di Microsoft Excel tanpa peringatan perbaikan.

## Update Terakhir

**Revisi (Desember 2026):** pengelompokan anggaran pengguna Low/Medium/High; ukuran tulisan diperbesar; alur bernomor dari Wedding Plan sampai Laporan dengan Timeline di awal dan tombol aksi yang langsung membuka halaman terkait; Paket Vendor yang bisa di-custom; laporan dan rekap admin dalam bentuk Excel bertabel; rekap admin per pengguna.


0. Filter vendor berdasarkan lokasi bertingkat + form vendor admin lengkap (lihat bagian *Filter Lokasi Vendor*)

1. Vendor tersedia untuk semua 9 kategori
2. Checklist bisa di-uncheck (batal selesai) — backend + frontend
3. Vendor card menampilkan gambar (image)
4. Filter vendor berupa plain text links (sesuai desain Figma)
5. Checklist tanpa pill badge (sesuai desain Figma)
6. Reports "Wedding Plan Status" dengan left border accent
7. Dashboard dengan dekorasi flower band di bagian bawah
8. Dekorasi CSS menggunakan gambar PNG (gold-leaves, butterfly, flower-bouquet, dll)
9. Admin bisa mengunggah foto vendor langsung di form Tambah/Ubah Vendor (dengan pratinjau) atau lewat tombol "Ganti Foto" di tabel (JPG/PNG/WEBP/GIF, maks 2 MB, disimpan di `public/uploads/`)
10. Timeline: tombol "+ Tambah Event", dan halaman Dashboard/Timeline/Reports memperbarui diri tiap 15 detik
11. Reports: tombol "Unduh Laporan (.txt)" (File I/O dengan ofstream/ifstream)
12. Program pengujian `tests.cpp` (`mingw32-make test`)
13. Data terpisah per akun (sebelumnya semua akun berbagi satu wedding plan) — migrasi: `05_migrasi_multi_user.sql`
14. Budget: tombol "+ Tambah Pengeluaran" dan hapus pengeluaran manual
15. Checklist: hapus tugas
16. Settings: ubah nama dan password
17. Validasi panjang teks dan password minimal 6 karakter di server

## Tema Warna

| Warna     | Kode Hex  |
|-----------|-----------|
| Burgundy  | `#7a1f2b` |
| Gold      | `#c9a227` |
| Ivory     | `#fbf8f1` |
