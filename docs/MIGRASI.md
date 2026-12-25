# Migrasi Database Versi Lama

Panduan ini hanya untuk pemilik `wedora_db` dari versi sebelumnya yang ingin memperbarui skema tanpa kehilangan data. Untuk database baru, ikuti [README](../README.md#2-siapkan-database) dan lewati halaman ini.

## Sebelum mulai

1. Matikan server WEDORA.
2. Cadangkan database lewat menu **Export** di phpMyAdmin.
3. Jangan jalankan `02_skema.sql` karena file tersebut menghapus semua tabel.

## Urutan migrasi

File berada di `database/migrasi_db_lama/`. Jalankan berurutan, hanya yang belum pernah dijalankan.

| File | Dijalankan jika database belum memiliki | Perubahan |
|---|---|---|
| `04_migrasi_role.sql` | Peran admin dan pengguna | Menambah kolom `users.role` dan akun admin bawaan, serta mengosongkan tabel `timeline_events` |
| `05_migrasi_multi_user.sql` | Data terpisah per akun | Data lama menjadi milik akun admin |
| `06_migrasi_lokasi_vendor.sql` | Lokasi vendor | Menambah tabel wilayah serta kolom lokasi, kontak, dan kisaran harga vendor |
| `07_migrasi_tingkat_harga.sql` | Tingkat harga | Menambah `vendors.tingkat_manual` dan tabel `batas_harga` |
| `09_migrasi_rekap.sql` | Waktu pemilihan vendor | Menambah `vendor_dipilih.waktu_pilih` |
| `10_migrasi_keamanan.sql` | Password dengan salt | Menambah `users.salt` dan mengatur ulang akun lama |

Setelah migrasi `07`, file `database/08_data_contoh_tingkat.sql` dapat dijalankan untuk melengkapi contoh vendor.

## Catatan

- Setelah migrasi `06`, vendor lama belum memiliki lokasi. Lengkapi melalui halaman Admin dengan tombol **Ubah**.
- Setelah migrasi `10`, password akun admin bawaan kembali menjadi `admin123`. Pengguna lain perlu mendaftar ulang dengan email yang sama, dan rencana pernikahannya tetap tersimpan.
