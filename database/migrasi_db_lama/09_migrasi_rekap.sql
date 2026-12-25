-- WEDORA - migrasi untuk database yang SUDAH berjalan: waktu pemilihan vendor (rekap admin).
-- Jalankan SAAT SERVER MATI, satu kali (aman diulang: memakai IF NOT EXISTS).

USE wedora_db;

-- Kapan vendor dipilih oleh pengguna. Kolom diisi server saat vendor dipilih.
ALTER TABLE vendor_dipilih
  ADD COLUMN IF NOT EXISTS waktu_pilih DATETIME NULL;
