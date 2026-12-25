-- WEDORA - langkah 1: membuat database dan pengguna untuk server C++
-- Jalankan di MySQL Workbench sebagai root (File > Open SQL Script, lalu klik ikon petir).
-- File ini cocok untuk MariaDB (mis. XAMPP) dan aman dijalankan berulang kali.

CREATE DATABASE IF NOT EXISTS wedora_db
  CHARACTER SET utf8mb4
  COLLATE utf8mb4_unicode_ci;

-- Pengguna khusus aplikasi
CREATE USER IF NOT EXISTS 'wedora'@'localhost' IDENTIFIED BY 'wedora123';
-- Jika password pengguna sudah ada tapi berbeda, baris ini menyamakannya
ALTER USER 'wedora'@'localhost' IDENTIFIED BY 'wedora123';

GRANT ALL PRIVILEGES ON wedora_db.* TO 'wedora'@'localhost';
FLUSH PRIVILEGES;

-- Khusus MySQL 8 asli (bukan MariaDB): library klien di MSYS2 butuh plugin login lama.
-- Hapus tanda "-- " di depan baris berikut hanya jika server kamu MySQL 8:
-- ALTER USER 'wedora'@'localhost' IDENTIFIED WITH mysql_native_password BY 'wedora123';
