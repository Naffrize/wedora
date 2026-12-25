-- WEDORA - migrasi untuk database yang SUDAH berjalan: tingkat harga vendor (Hemat, Menengah, Premium).
-- Jalankan SAAT SERVER WEDORA SEDANG MATI, satu kali saja (aman diulang; memakai IF NOT EXISTS / INSERT IGNORE).
-- Untuk database baru (belum ada data), tidak perlu skrip ini: 02_skema.sql + 03_data_contoh.sql sudah memuatnya.

USE wedora_db;

-- 1. Kolom penimpaan tingkat oleh admin (kosong = otomatis dari harga)
ALTER TABLE vendors
  ADD COLUMN IF NOT EXISTS tingkat_manual ENUM('hemat','menengah','premium') NULL;

-- 2. Tabel batas harga per kategori (global untuk semua pengguna)
CREATE TABLE IF NOT EXISTS batas_harga (
  kategori       ENUM('WO','Venue','Catering','Decoration','MUA',
                'Bridal Attire','Documentation','Entertainment','Invitation') NOT NULL PRIMARY KEY,
  batas_hemat    BIGINT NOT NULL,
  batas_menengah BIGINT NOT NULL,
  CONSTRAINT ck_batas_urut CHECK (batas_hemat > 0 AND batas_menengah > batas_hemat)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 3. Batas bawaan (dalam rupiah; hemat / menengah). Baris yang sudah ada tidak ditimpa.
INSERT IGNORE INTO batas_harga (kategori, batas_hemat, batas_menengah) VALUES
  ('WO', 5000000, 15000000),
  ('Venue', 10000000, 30000000),
  ('Catering', 15000000, 40000000),
  ('Decoration', 8000000, 25000000),
  ('MUA', 3000000, 8000000),
  ('Bridal Attire', 4000000, 12000000),
  ('Documentation', 5000000, 15000000),
  ('Entertainment', 3000000, 10000000),
  ('Invitation', 1500000, 5000000);
