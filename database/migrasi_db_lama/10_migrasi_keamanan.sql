-- WEDORA - migrasi KEAMANAN untuk database yang SUDAH berjalan:
--   * password di-hash dengan salt per akun
--   * password minimal 8 karakter (huruf + angka)
--   * admin bawaan tetap admin123; akun lama (non-admin) di-reset (harus daftar ulang).
-- Jalankan SAAT SERVER MATI, satu kali (aman diulang).

USE wedora_db;

-- 1. Kolom salt per akun
ALTER TABLE users
  ADD COLUMN IF NOT EXISTS salt VARCHAR(32) NOT NULL DEFAULT '';

-- 2. Admin bawaan: re-hash admin123 dengan salt tetap
UPDATE users
   SET salt = 'wedora_default_salt',
       password_hash = SHA2(CONCAT('wedora_default_salt','admin123'), 256)
 WHERE email = 'admin@wedora.id';

-- 3. Akun lama (non-admin): password dikosongkan, harus daftar ulang
UPDATE users
   SET salt = '', password_hash = ''
 WHERE email != 'admin@wedora.id';
