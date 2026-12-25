-- WEDORA - migrasi untuk database yang SUDAH berjalan (versi sebelum role admin/user).
-- Jangan jalankan jika kamu membuat database baru dengan 02_skema.sql versi terbaru.
-- Jalankan sekali saja. Jika muncul "Duplicate column name 'role'", artinya sudah pernah dijalankan.

USE wedora_db;

-- 1. Kolom role (pengguna lama otomatis menjadi 'user')
ALTER TABLE users
  ADD COLUMN role ENUM('admin','user') NOT NULL DEFAULT 'user' AFTER password_hash;

-- 2. Akun admin bawaan (dilewati jika emailnya sudah ada)
INSERT IGNORE INTO users (nama, email, password_hash, role)
VALUES ('Administrator', 'admin@wedora.id', SHA2('admin123', 256), 'admin');

-- 3. Menghapus event contoh lama. Timeline sekarang dibuat otomatis oleh server,
--    sehingga event lama akan tampil ganda jika tidak dihapus.
--    (Tidak ada fitur yang menambah isi tabel ini, jadi hanya data contoh yang terhapus.)
DELETE FROM timeline_events;
