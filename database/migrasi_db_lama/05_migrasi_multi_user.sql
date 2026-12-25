-- WEDORA - migrasi ke data per pengguna (untuk database yang SUDAH berisi data versi lama).
-- Versi lama: semua akun memakai satu wedding plan yang sama.
-- Versi baru: setiap akun punya wedding plan, checklist, timeline, dan budget sendiri;
--             katalog vendor tetap dipakai bersama.
-- Data lama TIDAK dihapus: semuanya dipindah menjadi milik admin pertama.
-- Jalankan SEKALI saja, saat server WEDORA mati. Database baru cukup memakai 02 + 03.

USE wedora_db;
SET NAMES utf8mb4;

SET @pemilik = (SELECT id FROM users WHERE role = 'admin' ORDER BY id LIMIT 1);

-- 1. Wedding plan: dari satu baris (id = 1) menjadi satu baris per pengguna
CREATE TABLE wedding_plan_baru (
  user_id       INT          NOT NULL PRIMARY KEY,
  nama_pasangan VARCHAR(150) NOT NULL DEFAULT '',
  tanggal       DATE         NULL,
  lokasi        VARCHAR(200) NOT NULL DEFAULT '',
  jumlah_tamu   INT          NOT NULL DEFAULT 0,
  konsep        VARCHAR(200) NOT NULL DEFAULT '',
  total_budget  BIGINT       NOT NULL DEFAULT 0,
  CONSTRAINT ck_budget_positif CHECK (total_budget >= 0),
  CONSTRAINT ck_tamu_positif CHECK (jumlah_tamu >= 0),
  CONSTRAINT fk_plan_user FOREIGN KEY (user_id) REFERENCES users (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
INSERT INTO wedding_plan_baru (user_id, nama_pasangan, tanggal, lokasi, jumlah_tamu, konsep, total_budget)
  SELECT @pemilik, nama_pasangan, tanggal, lokasi, jumlah_tamu, konsep, total_budget
  FROM wedding_plan WHERE id = 1;
DROP TABLE wedding_plan;
RENAME TABLE wedding_plan_baru TO wedding_plan;

-- 2. Vendor: status "dipilih" pindah ke tabel vendor_dipilih
ALTER TABLE vendors ADD COLUMN IF NOT EXISTS foto VARCHAR(255) NOT NULL DEFAULT '';
CREATE TABLE vendor_dipilih (
  user_id   INT NOT NULL,
  vendor_id INT NOT NULL,
  PRIMARY KEY (user_id, vendor_id),
  CONSTRAINT fk_pilih_user FOREIGN KEY (user_id) REFERENCES users (id) ON DELETE CASCADE,
  CONSTRAINT fk_pilih_vendor FOREIGN KEY (vendor_id) REFERENCES vendors (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
INSERT INTO vendor_dipilih (user_id, vendor_id) SELECT @pemilik, id FROM vendors WHERE dipilih = 1;
ALTER TABLE vendors DROP COLUMN dipilih;

-- 3. Checklist, timeline, dan pengeluaran mendapat kolom pemilik (user_id)
ALTER TABLE checklist_tasks ADD COLUMN user_id INT NOT NULL DEFAULT 0 FIRST;
UPDATE checklist_tasks SET user_id = @pemilik;
ALTER TABLE checklist_tasks
  ALTER COLUMN user_id DROP DEFAULT,
  DROP PRIMARY KEY, ADD PRIMARY KEY (user_id, id),
  ADD CONSTRAINT fk_task_user FOREIGN KEY (user_id) REFERENCES users (id) ON DELETE CASCADE;

ALTER TABLE timeline_events ADD COLUMN user_id INT NOT NULL DEFAULT 0 FIRST;
UPDATE timeline_events SET user_id = @pemilik;
ALTER TABLE timeline_events
  ALTER COLUMN user_id DROP DEFAULT,
  DROP PRIMARY KEY, ADD PRIMARY KEY (user_id, id),
  ADD CONSTRAINT fk_event_user FOREIGN KEY (user_id) REFERENCES users (id) ON DELETE CASCADE;

ALTER TABLE expenses ADD COLUMN user_id INT NOT NULL DEFAULT 0 FIRST;
UPDATE expenses SET user_id = @pemilik;
ALTER TABLE expenses
  ALTER COLUMN user_id DROP DEFAULT,
  DROP PRIMARY KEY, ADD PRIMARY KEY (user_id, id),
  ADD CONSTRAINT fk_expense_user FOREIGN KEY (user_id) REFERENCES users (id) ON DELETE CASCADE;
