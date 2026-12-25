<div align="center">

# WEDORA

**Aplikasi perencanaan pernikahan berbasis web dengan backend C++17**

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![MariaDB](https://img.shields.io/badge/MariaDB-XAMPP-003545?logo=mariadb&logoColor=white)
![JavaScript](https://img.shields.io/badge/JavaScript-Vanilla-F7DF1E?logo=javascript&logoColor=black)
![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20Linux-7a1f2b)

[Fitur](#fitur) •
[Instalasi](#instalasi) •
[Pengujian](#pengujian) •
[Dokumentasi](#dokumentasi) •
[Tim](#tim-pengembang)

<img src="docs/screenshots/dashboard.png" alt="Halaman Dashboard WEDORA" width="800">

</div>

## Tentang Proyek

WEDORA membantu calon pengantin menyusun rencana pernikahan dalam satu alur: mengisi detail acara, menetapkan anggaran, memilih vendor, memantau tugas, lalu mengunduh laporan. Setiap akun memiliki rencana pernikahan sendiri, sedangkan katalog vendor dikelola oleh admin dan dipakai bersama.

Proyek ini dikerjakan oleh Kelompok 2 Kelas D untuk mata kuliah Pemrograman Berorientasi Objek, Program Studi Teknik Informatika, Universitas Muhammadiyah Kalimantan Timur (2026).

## Fitur

**Pengguna**

- **Alur perencanaan** lima langkah: Wedding Plan, Budget, Pilih Vendor, Checklist, dan Laporan. Status setiap langkah terlihat di Dashboard.
- **Tingkat anggaran** Hemat, Menengah, dan Premium yang ditentukan otomatis dari total budget.
- **Paket vendor** sesuai anggaran, berisi satu vendor untuk tiap kategori. Isi paket dapat diganti atau dilewati sebelum dipilih.
- **Katalog vendor** dalam 9 kategori dengan filter lokasi (provinsi, kota/kabupaten, kecamatan), kategori, tingkat harga, dan nama.
- **Checklist otomatis** yang tercentang saat langkah terkait selesai, ditambah tugas yang dibuat sendiri.
- **Timeline** yang disusun dari tanggal pernikahan, vendor terpilih, dan tenggat tugas.
- **Laporan** yang dapat dicetak atau diunduh sebagai file Excel (`.xlsx`).

**Admin**

- Mengelola katalog vendor, foto, dan wilayah.
- Mengatur batas tingkat harga per kategori dan peran pengguna.
- Melihat rekap tiap pengguna dan mengunduhnya sebagai Excel.

## Tampilan Aplikasi

| Login | Pilih Vendor |
|:---:|:---:|
| <img src="docs/screenshots/login.png" alt="Halaman login"> | <img src="docs/screenshots/pilih-vendor.png" alt="Halaman Pilih Vendor"> |
| **Budget** | **Checklist** |
| <img src="docs/screenshots/budget.png" alt="Halaman Budget"> | <img src="docs/screenshots/checklist.png" alt="Halaman Checklist"> |
| **Timeline** | **Laporan** |
| <img src="docs/screenshots/timeline.png" alt="Halaman Timeline"> | <img src="docs/screenshots/laporan.png" alt="Halaman Laporan"> |

## Teknologi

| Bagian | Teknologi |
|---|---|
| Backend | C++17, [cpp-httplib](https://github.com/yhirose/cpp-httplib), [nlohmann/json](https://github.com/nlohmann/json) |
| Database | MariaDB (melalui XAMPP) |
| Frontend | HTML, CSS, dan JavaScript tanpa framework (*single-page application*) |
| Build | GNU Make, GCC (MSYS2 MinGW64 di Windows) |

```mermaid
flowchart LR
    A["Browser<br/>public/"] -- "HTTP + JSON" --> B["Server.cpp<br/>REST API"]
    B --> C["Class domain<br/>WeddingPlan, Budget, Vendor, ..."]
    B --> D["Database.cpp"]
    D --> E[("MariaDB<br/>wedora_db")]
```

### Penerapan PBO

| Konsep | Penerapan |
|---|---|
| Abstraction | `BaseEntity` adalah class abstrak dengan *pure virtual function* `tampilkan()` |
| Inheritance | `Vendor`, `ChecklistTask`, `TimelineEvent`, dan `Expense` diturunkan dari `BaseEntity` |
| Polymorphism | Setiap class turunan meng-*override* `tampilkan()` |
| Encapsulation | Data disimpan sebagai atribut `private`/`protected` dan diubah melalui method yang memvalidasi masukan |

## Instalasi

### Prasyarat

- [XAMPP](https://www.apachefriends.org) (cukup modul MySQL)
- [MSYS2](https://www.msys2.org) dengan paket berikut, dipasang dari terminal **MSYS2 MINGW64**:

  ```bash
  pacman -S --needed mingw-w64-x86_64-gcc mingw-w64-x86_64-make mingw-w64-x86_64-libmariadbclient
  ```

### 1. Ambil kode

```bash
git clone https://github.com/Naffrize/wedora.git
cd wedora
```

Tanpa Git, tekan **Code → Download ZIP** di halaman ini, lalu ekstrak.

### 2. Siapkan database

Aktifkan MySQL di XAMPP, buka <http://localhost/phpmyadmin>, lalu impor empat file dari folder `database/` **secara berurutan**:

1. `01_buat_database.sql`
2. `02_skema.sql`
3. `03_data_contoh.sql`
4. `08_data_contoh_tingkat.sql`

> [!WARNING]
> Menjalankan ulang `02_skema.sql` akan menghapus semua data yang sudah tersimpan. Pemilik database versi lama sebaiknya mengikuti [panduan migrasi](docs/MIGRASI.md).

### 3. Kompilasi

Dari terminal **MSYS2 MINGW64** di folder proyek:

```bash
mingw32-make all
```

Untuk Linux, lihat [panduan deployment](docs/DEPLOYMENT.md).

### 4. Jalankan

```bash
./wedora_server.exe
```

Buka <http://localhost:8080>. Di Windows, server juga dapat dijalankan dengan klik dua kali `jalankan_server.bat`.

| Akun contoh | Email | Password |
|---|---|---|
| Admin | `admin@wedora.id` | `admin123` |

Pengguna biasa dapat mendaftar melalui halaman Register. Segera ganti password admin lewat menu Settings jika aplikasi dipakai di luar komputer sendiri.

> [!NOTE]
> Matikan server sebelum mengubah data lewat phpMyAdmin. Server menyimpan ulang data dari memori, sehingga perubahan dari luar dapat tertimpa.

Untuk mencoba tanpa database, jalankan `./wedora_server.exe --memori`. Data pada mode ini hilang saat server dimatikan.

## Pengujian

```bash
mingw32-make test       # 122 skenario uji class C++
python tests_api.py     # 24 skenario uji API
```

Uji API memerlukan server yang sedang berjalan dan pustaka `requests` (`pip install requests`). Jalankan pada database uji karena skrip ini membuat akun dan data baru.

Program konsol untuk mendemonstrasikan class tanpa web tersedia melalui `./wedora.exe`.

## Struktur Proyek

```text
wedora/
├── public/            Frontend (HTML, CSS, JavaScript, gambar)
├── database/          Skema, data contoh, dan migrasi SQL
├── docs/              Dokumentasi dan tangkapan layar
├── figma/             Rancangan antarmuka
├── data/              Contoh laporan teks
├── lib/               cpp-httplib dan nlohmann/json
├── Server.cpp         Server HTTP dan endpoint API
├── Database.*         Koneksi dan query MariaDB
├── BaseEntity.h       Class dasar abstrak
├── WeddingPlan.*      Pusat data rencana pernikahan
├── Vendor.*           Data vendor
├── PaketVendor.*      Penyusun paket vendor per tingkat harga
├── TingkatHarga.*     Kebijakan tingkat harga dan anggaran
├── Budget.*           Anggaran
├── Expense.*          Pengeluaran
├── Checklist*.*       Tugas manual dan otomatis
├── Timeline*.*        Event dan penyusun timeline
├── Report.*, Excel.*  Laporan teks dan Excel
├── User.*             Pengguna dan autentikasi
├── main.cpp           Program konsol
├── tests.cpp          Uji class C++
├── tests_api.py       Uji API
└── Makefile
```

## Dokumentasi

| Dokumen | Isi |
|---|---|
| [docs/API.md](docs/API.md) | Daftar endpoint, hak akses, dan format permintaan |
| [docs/DEPLOYMENT.md](docs/DEPLOYMENT.md) | Kompilasi di Linux, variabel lingkungan, dan HTTPS |
| [docs/MIGRASI.md](docs/MIGRASI.md) | Memperbarui database dari versi lama |

## Tim Pengembang

Kelompok 2, Kelas D, Teknik Informatika UMKT:

- Syifa Aulia Putri Ashari
- Nafarie Hanif ([@Naffrize](https://github.com/Naffrize))
- Ahmat Aril Saputra
- Hamidah As Syadiah
- Ahmad Raihan
- Ade Wahyu Sopian

## Lisensi

Proyek ini dibuat untuk keperluan akademik. Pustaka cpp-httplib dan nlohmann/json di folder `lib/` menggunakan lisensi MIT dari pemiliknya masing-masing.
