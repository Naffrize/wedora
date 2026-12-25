# Dokumentasi API

API berjalan di alamat yang sama dengan aplikasi, secara bawaan `http://localhost:8080`. Permintaan dan respons memakai JSON, kecuali unggah foto dan unduh laporan.

## Autentikasi

Login menghasilkan token yang dikirim pada setiap permintaan berikutnya:

```bash
curl -X POST http://localhost:8080/api/login \
  -H "Content-Type: application/json" \
  -d '{"email": "admin@wedora.id", "password": "admin123"}'

curl http://localhost:8080/api/budget -H "Authorization: Bearer <token>"
```

Kolom **Akses** pada tabel di bawah berarti:

- **Publik**: tanpa token
- **Login**: semua pengguna yang sudah login
- **Admin**: hanya akun dengan peran admin

Akun terkunci selama 5 menit setelah 5 kali gagal login.

## Akun

| Endpoint | Akses | Keterangan |
|---|---|---|
| `POST /api/register` | Publik | `{nama, email, password, konfirmasi}`. Password minimal 8 karakter, berisi huruf dan angka |
| `POST /api/login` | Publik | `{email, password}` |
| `POST /api/logout` | Login | Menghapus sesi |
| `GET /api/me` | Login | Data pengguna yang sedang login |
| `PUT /api/me` | Login | `{nama}` |
| `PUT /api/me/password` | Login | `{passwordLama, passwordBaru, konfirmasi}` |

## Rencana pernikahan

| Endpoint | Akses | Keterangan |
|---|---|---|
| `GET /api/dashboard` | Login | Ringkasan untuk halaman Dashboard |
| `GET /api/wedding-plan` | Login | Detail pernikahan dan vendor terpilih |
| `PUT /api/wedding-plan` | Login | `{pasangan, tanggal, lokasi, konsep, jumlahTamu}` |

## Budget

| Endpoint | Akses | Keterangan |
|---|---|---|
| `GET /api/budget` | Login | Total, pemakaian, sisa, `tingkatAnggaran`, dan `batasAnggaran` |
| `PUT /api/budget` | Login | `{total}` |
| `POST /api/budget/pengeluaran` | Login | `{deskripsi, kategori, jumlah}` |
| `DELETE /api/budget/pengeluaran/{id}` | Login | Hanya untuk pengeluaran manual |

## Vendor dan paket

| Endpoint | Akses | Keterangan |
|---|---|---|
| `GET /api/vendors` | Login | Filter opsional: `provinsi`, `kota`, `kecamatan`, `kategori`, dan `q` (nama vendor). Semua filter digabung |
| `POST /api/vendors/{id}/pilih` | Login | Memilih vendor dan mencatat pengeluarannya |
| `POST /api/vendors/{id}/batal` | Login | Membatalkan pilihan vendor |
| `GET /api/paket` | Login | Paket Hemat, Menengah, dan Premium beserta rekomendasinya |
| `POST /api/paket/terapkan` | Login | `{vendorIds: [1, 2, 3]}`. Semua vendor dipilih sekaligus atau tidak sama sekali |
| `GET /api/batas-harga` | Login | Batas tingkat harga tiap kategori |
| `PUT /api/admin/batas-harga` | Admin | `{kategori, batasHemat, batasMenengah}` |
| `POST /api/vendors` | Admin | Menambah vendor |
| `PUT /api/vendors/{id}` | Admin | Mengubah vendor |
| `DELETE /api/vendors/{id}` | Admin | Menghapus vendor |
| `POST /api/vendors/{id}/foto` | Admin | `multipart/form-data`, field `foto`. JPG, PNG, WEBP, atau GIF, maksimal 2 MB |
| `DELETE /api/vendors/{id}/foto` | Admin | Mengembalikan foto bawaan kategori |

Kategori yang tersedia: `WO`, `Venue`, `Catering`, `Decoration`, `MUA`, `Bridal Attire`, `Documentation`, `Entertainment`, dan `Invitation`.

Isi permintaan untuk menambah atau mengubah vendor:

| Field | Wajib | Keterangan |
|---|:---:|---|
| `nama`, `kategori`, `harga` | Ya | `harga` berupa bilangan bulat dalam rupiah |
| `provinsiId`, `kotaId` | Ya | Kota harus berada di provinsi yang dipilih |
| `kecamatanId` | Tidak | Kecamatan harus berada di kota yang dipilih |
| `hargaMaks` | Tidak | Batas atas kisaran harga |
| `tingkat` | Tidak | `otomatis`, `hemat`, `menengah`, atau `premium` |
| `deskripsi`, `telepon`, `alamat` | Tidak | |

## Wilayah

| Endpoint | Akses | Keterangan |
|---|---|---|
| `GET /api/wilayah/provinsi` | Login | Daftar provinsi |
| `GET /api/wilayah/kota` | Login | Filter opsional: `provinsi` |
| `GET /api/wilayah/kecamatan` | Login | Filter opsional: `kota` |
| `POST /api/wilayah/kota` | Admin | `{provinsiId, nama, tipe}`. `tipe` berisi `Kota` atau `Kabupaten` |
| `POST /api/wilayah/kecamatan` | Admin | `{kotaId, nama}` |

## Checklist dan timeline

| Endpoint | Akses | Keterangan |
|---|---|---|
| `GET /api/checklist` | Login | Tugas otomatis dan tugas tambahan |
| `POST /api/checklist` | Login | `{judul, kategori, tenggat}`. `tenggat` opsional |
| `POST /api/checklist/{id}/selesai` | Login | Menandai tugas selesai |
| `POST /api/checklist/{id}/batal-selesai` | Login | Membatalkan tanda selesai |
| `DELETE /api/checklist/{id}` | Login | Menghapus tugas |
| `GET /api/timeline` | Login | Timeline otomatis dan event tambahan |
| `POST /api/timeline` | Login | `{judul, tanggal, label}`. `label` opsional |
| `DELETE /api/timeline/{id}` | Login | Menghapus event tambahan |

Tanggal memakai format `YYYY-MM-DD`.

## Laporan

| Endpoint | Akses | Keterangan |
|---|---|---|
| `GET /api/reports` | Login | Data halaman Laporan |
| `GET /api/reports/excel` | Login | Unduh laporan `.xlsx` (5 lembar) |
| `GET /api/reports/export` | Login | Unduh laporan `.txt` |

## Administrasi

| Endpoint | Akses | Keterangan |
|---|---|---|
| `GET /api/admin/users` | Admin | Daftar pengguna |
| `PUT /api/admin/users/{id}/role` | Admin | `{role}` berisi `admin` atau `user` |
| `GET /api/admin/rekap` | Admin | Rekap vendor terpilih dan ringkasan tiap pengguna |
| `GET /api/admin/rekap/excel` | Admin | Unduh rekap `.xlsx` (3 lembar) |
| `GET /api/admin/rekap/pengguna/{id}` | Admin | Rekap lengkap satu pengguna |
| `GET /api/admin/rekap/pengguna/{id}/excel` | Admin | Unduh laporan `.xlsx` satu pengguna |

## Format kesalahan

```json
{
  "status": "gagal",
  "kode": "login_salah",
  "pesan": "Email atau password salah."
}
```

| Status | Arti |
|---|---|
| `400` | Data tidak valid atau melanggar aturan, misalnya budget tidak cukup |
| `401` | Belum login, sesi habis, atau login gagal |
| `403` | Bukan admin |
| `404` | Data tidak ditemukan |
| `409` | Bentrok dengan data yang ada, misalnya vendor sedang dipilih pengguna |
| `429` | Login terkunci sementara |
| `500` | Gagal menyimpan atau membaca data di server |
