# Panduan Deployment

Server WEDORA adalah satu program yang menyajikan API sekaligus folder `public/`. Yang dibutuhkan di komputer tujuan adalah program hasil kompilasi, folder `public/`, dan database MariaDB.

## 1. Siapkan database

Ganti password `wedora123` di `database/01_buat_database.sql` dengan password yang kuat, lalu jalankan:

```bash
sudo mariadb < database/01_buat_database.sql
sudo mariadb < database/02_skema.sql
sudo mariadb < database/03_data_contoh.sql           # opsional, data contoh
sudo mariadb < database/08_data_contoh_tingkat.sql   # opsional, melengkapi data contoh
```

File `02_skema.sql` juga membuat akun admin bawaan. Ganti passwordnya setelah login pertama.

## 2. Kompilasi

**Windows (MSYS2 MINGW64)**

```bash
mingw32-make wedora_server
```

**Linux (Ubuntu/Debian)**

`Makefile` ditujukan untuk Windows karena menautkan `ws2_32`. Di Linux gunakan perintah berikut:

```bash
sudo apt install g++ libmariadb-dev
g++ -std=c++17 -O1 Server.cpp Database.cpp Utils.cpp Vendor.cpp ChecklistTask.cpp \
  TimelineEvent.cpp Expense.cpp Budget.cpp User.cpp WeddingPlan.cpp Report.cpp \
  SeedData.cpp TimelineGenerator.cpp TingkatHarga.cpp PaketVendor.cpp Excel.cpp \
  ChecklistOtomatis.cpp -o wedora_server -lmariadb -pthread
```

File `.exe` dari satu komputer Windows tidak dapat langsung dipakai di komputer lain tanpa DLL dari `C:\msys64\mingw64\bin`. Cara paling aman adalah mengompilasi ulang di komputer tujuan.

## 3. Atur variabel lingkungan

Semua variabel bersifat opsional.

| Variabel | Bawaan | Fungsi |
|---|---|---|
| `WEDORA_DB_HOST` | `127.0.0.1` | Host database |
| `WEDORA_DB_PORT` | `3306` | Port database |
| `WEDORA_DB_USER` | `wedora` | Pengguna database |
| `WEDORA_DB_PASS` | `wedora123` | Password database |
| `WEDORA_DB_NAME` | `wedora_db` | Nama database |
| `WEDORA_PORT` | `8080` | Port server web |
| `WEDORA_HOST` | `0.0.0.0` | Alamat yang didengarkan. Gunakan `127.0.0.1` di belakang reverse proxy |
| `WEDORA_CORS_ORIGIN` | `*` | Origin yang boleh memanggil API dari domain lain |

## 4. Jalankan

Jalankan dari folder proyek agar folder `public/` ditemukan:

```bash
WEDORA_DB_PASS='password-baru' ./wedora_server
```

## Sebelum dibuka untuk umum

- Ganti password admin bawaan lewat menu Settings.
- Server ini memakai HTTP biasa. Pasang di belakang reverse proxy ber-HTTPS, misalnya Nginx dengan Let's Encrypt, supaya password dan token login terenkripsi.
- Isi `WEDORA_CORS_ORIGIN` dengan domain yang dipakai.
- Cadangkan database serta folder `public/uploads/` (foto vendor) dan `laporan/`.

Sesi login disimpan di memori, sehingga pengguna perlu login ulang setelah server dimulai ulang.
