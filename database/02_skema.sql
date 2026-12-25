-- WEDORA - langkah 2: membuat tabel
-- PERINGATAN: skrip ini menghapus tabel lama (DROP TABLE) lalu membuat ulang.
-- Database yang sudah berisi data versi lama: pakai file di migrasi_db_lama/ (mis. 05_migrasi_multi_user.sql), bukan file ini.

USE wedora_db;
SET NAMES utf8mb4;

DROP TABLE IF EXISTS expenses;
DROP TABLE IF EXISTS vendor_dipilih;
DROP TABLE IF EXISTS vendors;
DROP TABLE IF EXISTS wilayah_kecamatan;
DROP TABLE IF EXISTS wilayah_kota;
DROP TABLE IF EXISTS wilayah_provinsi;
DROP TABLE IF EXISTS checklist_tasks;
DROP TABLE IF EXISTS timeline_events;
DROP TABLE IF EXISTS wedding_plan;
DROP TABLE IF EXISTS users;

-- Pengguna aplikasi (halaman Login dan Register). Password disimpan sebagai hash SHA-256.
-- role: 'user' (bawaan untuk pendaftar baru) atau 'admin'.
CREATE TABLE users (
  id            INT AUTO_INCREMENT PRIMARY KEY,
  nama          VARCHAR(100) NOT NULL,
  email         VARCHAR(150) NOT NULL,
  password_hash CHAR(64)     NOT NULL,
  salt          VARCHAR(32)  NOT NULL DEFAULT '',
  role          ENUM('admin','user') NOT NULL DEFAULT 'user',
  dibuat        TIMESTAMP    NOT NULL DEFAULT CURRENT_TIMESTAMP,
  CONSTRAINT uq_users_email UNIQUE (email)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Akun admin bawaan (id 1). Ganti passwordnya lewat halaman Settings sebelum aplikasi dipublikasikan.
INSERT INTO users (nama, email, password_hash, salt, role)
VALUES ('Administrator', 'admin@wedora.id', SHA2(CONCAT('wedora_default_salt','admin123'), 256), 'wedora_default_salt', 'admin');

-- Wilayah bertingkat: Provinsi -> Kota/Kabupaten -> Kecamatan.
-- Data awal mencakup seluruh provinsi dan kota/kabupaten utama; kota, kabupaten, dan kecamatan
-- lain bisa ditambah admin lewat form vendor (tanpa menyentuh SQL).
CREATE TABLE IF NOT EXISTS wilayah_provinsi (
  id   INT          NOT NULL PRIMARY KEY,
  nama VARCHAR(100) NOT NULL,
  CONSTRAINT uq_provinsi_nama UNIQUE (nama)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS wilayah_kota (
  id          INT AUTO_INCREMENT PRIMARY KEY,
  provinsi_id INT          NOT NULL,
  nama        VARCHAR(100) NOT NULL,
  tipe        ENUM('Kota','Kabupaten') NOT NULL DEFAULT 'Kota',
  CONSTRAINT uq_kota UNIQUE (provinsi_id, nama, tipe),
  CONSTRAINT fk_kota_provinsi FOREIGN KEY (provinsi_id) REFERENCES wilayah_provinsi (id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS wilayah_kecamatan (
  id      INT AUTO_INCREMENT PRIMARY KEY,
  kota_id INT          NOT NULL,
  nama    VARCHAR(100) NOT NULL,
  CONSTRAINT uq_kecamatan UNIQUE (kota_id, nama),
  CONSTRAINT fk_kecamatan_kota FOREIGN KEY (kota_id) REFERENCES wilayah_kota (id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

INSERT IGNORE INTO wilayah_provinsi (id, nama) VALUES
  (1, 'Aceh'),
  (2, 'Sumatera Utara'),
  (3, 'Sumatera Barat'),
  (4, 'Riau'),
  (5, 'Jambi'),
  (6, 'Sumatera Selatan'),
  (7, 'Bengkulu'),
  (8, 'Lampung'),
  (9, 'Kepulauan Bangka Belitung'),
  (10, 'Kepulauan Riau'),
  (11, 'DKI Jakarta'),
  (12, 'Jawa Barat'),
  (13, 'Jawa Tengah'),
  (14, 'DI Yogyakarta'),
  (15, 'Jawa Timur'),
  (16, 'Banten'),
  (17, 'Bali'),
  (18, 'Nusa Tenggara Barat'),
  (19, 'Nusa Tenggara Timur'),
  (20, 'Kalimantan Barat'),
  (21, 'Kalimantan Tengah'),
  (22, 'Kalimantan Selatan'),
  (23, 'Kalimantan Timur'),
  (24, 'Kalimantan Utara'),
  (25, 'Sulawesi Utara'),
  (26, 'Sulawesi Tengah'),
  (27, 'Sulawesi Selatan'),
  (28, 'Sulawesi Tenggara'),
  (29, 'Gorontalo'),
  (30, 'Sulawesi Barat'),
  (31, 'Maluku'),
  (32, 'Maluku Utara'),
  (33, 'Papua'),
  (34, 'Papua Barat'),
  (35, 'Papua Selatan'),
  (36, 'Papua Tengah'),
  (37, 'Papua Pegunungan'),
  (38, 'Papua Barat Daya');

INSERT IGNORE INTO wilayah_kota (id, provinsi_id, nama, tipe) VALUES
  (1, 1, 'Banda Aceh', 'Kota'),
  (2, 1, 'Lhokseumawe', 'Kota'),
  (3, 1, 'Langsa', 'Kota'),
  (4, 2, 'Medan', 'Kota'),
  (5, 2, 'Binjai', 'Kota'),
  (6, 2, 'Pematangsiantar', 'Kota'),
  (7, 2, 'Tebing Tinggi', 'Kota'),
  (8, 2, 'Deli Serdang', 'Kabupaten'),
  (9, 3, 'Padang', 'Kota'),
  (10, 3, 'Bukittinggi', 'Kota'),
  (11, 3, 'Payakumbuh', 'Kota'),
  (12, 4, 'Pekanbaru', 'Kota'),
  (13, 4, 'Dumai', 'Kota'),
  (14, 5, 'Jambi', 'Kota'),
  (15, 5, 'Sungai Penuh', 'Kota'),
  (16, 6, 'Palembang', 'Kota'),
  (17, 6, 'Prabumulih', 'Kota'),
  (18, 6, 'Lubuklinggau', 'Kota'),
  (19, 7, 'Bengkulu', 'Kota'),
  (20, 8, 'Bandar Lampung', 'Kota'),
  (21, 8, 'Metro', 'Kota'),
  (22, 9, 'Pangkalpinang', 'Kota'),
  (23, 10, 'Batam', 'Kota'),
  (24, 10, 'Tanjungpinang', 'Kota'),
  (25, 11, 'Jakarta Pusat', 'Kota'),
  (26, 11, 'Jakarta Utara', 'Kota'),
  (27, 11, 'Jakarta Barat', 'Kota'),
  (28, 11, 'Jakarta Selatan', 'Kota'),
  (29, 11, 'Jakarta Timur', 'Kota'),
  (30, 11, 'Kepulauan Seribu', 'Kabupaten'),
  (31, 12, 'Bandung', 'Kota'),
  (32, 12, 'Bekasi', 'Kota'),
  (33, 12, 'Bogor', 'Kota'),
  (34, 12, 'Depok', 'Kota'),
  (35, 12, 'Cimahi', 'Kota'),
  (36, 12, 'Cirebon', 'Kota'),
  (37, 12, 'Sukabumi', 'Kota'),
  (38, 12, 'Tasikmalaya', 'Kota'),
  (39, 12, 'Banjar', 'Kota'),
  (40, 12, 'Bandung', 'Kabupaten'),
  (41, 12, 'Bogor', 'Kabupaten'),
  (42, 12, 'Bekasi', 'Kabupaten'),
  (43, 12, 'Karawang', 'Kabupaten'),
  (44, 13, 'Semarang', 'Kota'),
  (45, 13, 'Surakarta', 'Kota'),
  (46, 13, 'Magelang', 'Kota'),
  (47, 13, 'Pekalongan', 'Kota'),
  (48, 13, 'Salatiga', 'Kota'),
  (49, 13, 'Tegal', 'Kota'),
  (50, 14, 'Yogyakarta', 'Kota'),
  (51, 14, 'Sleman', 'Kabupaten'),
  (52, 14, 'Bantul', 'Kabupaten'),
  (53, 14, 'Kulon Progo', 'Kabupaten'),
  (54, 14, 'Gunungkidul', 'Kabupaten'),
  (55, 15, 'Surabaya', 'Kota'),
  (56, 15, 'Malang', 'Kota'),
  (57, 15, 'Kediri', 'Kota'),
  (58, 15, 'Blitar', 'Kota'),
  (59, 15, 'Madiun', 'Kota'),
  (60, 15, 'Mojokerto', 'Kota'),
  (61, 15, 'Pasuruan', 'Kota'),
  (62, 15, 'Probolinggo', 'Kota'),
  (63, 15, 'Batu', 'Kota'),
  (64, 15, 'Sidoarjo', 'Kabupaten'),
  (65, 16, 'Serang', 'Kota'),
  (66, 16, 'Tangerang', 'Kota'),
  (67, 16, 'Tangerang Selatan', 'Kota'),
  (68, 16, 'Cilegon', 'Kota'),
  (69, 17, 'Denpasar', 'Kota'),
  (70, 17, 'Badung', 'Kabupaten'),
  (71, 17, 'Gianyar', 'Kabupaten'),
  (72, 18, 'Mataram', 'Kota'),
  (73, 18, 'Bima', 'Kota'),
  (74, 19, 'Kupang', 'Kota'),
  (75, 20, 'Pontianak', 'Kota'),
  (76, 20, 'Singkawang', 'Kota'),
  (77, 21, 'Palangka Raya', 'Kota'),
  (78, 22, 'Banjarmasin', 'Kota'),
  (79, 22, 'Banjarbaru', 'Kota'),
  (80, 23, 'Balikpapan', 'Kota'),
  (81, 23, 'Samarinda', 'Kota'),
  (82, 23, 'Bontang', 'Kota'),
  (83, 23, 'Kutai Kartanegara', 'Kabupaten'),
  (84, 23, 'Kutai Barat', 'Kabupaten'),
  (85, 23, 'Kutai Timur', 'Kabupaten'),
  (86, 23, 'Paser', 'Kabupaten'),
  (87, 23, 'Berau', 'Kabupaten'),
  (88, 23, 'Penajam Paser Utara', 'Kabupaten'),
  (89, 23, 'Mahakam Ulu', 'Kabupaten'),
  (90, 24, 'Tarakan', 'Kota'),
  (91, 24, 'Bulungan', 'Kabupaten'),
  (92, 24, 'Nunukan', 'Kabupaten'),
  (93, 25, 'Manado', 'Kota'),
  (94, 25, 'Bitung', 'Kota'),
  (95, 25, 'Tomohon', 'Kota'),
  (96, 26, 'Palu', 'Kota'),
  (97, 27, 'Makassar', 'Kota'),
  (98, 27, 'Parepare', 'Kota'),
  (99, 27, 'Palopo', 'Kota'),
  (100, 28, 'Kendari', 'Kota'),
  (101, 28, 'Baubau', 'Kota'),
  (102, 29, 'Gorontalo', 'Kota'),
  (103, 30, 'Mamuju', 'Kabupaten'),
  (104, 31, 'Ambon', 'Kota'),
  (105, 32, 'Ternate', 'Kota'),
  (106, 32, 'Tidore Kepulauan', 'Kota'),
  (107, 33, 'Jayapura', 'Kota'),
  (108, 34, 'Manokwari', 'Kabupaten'),
  (109, 35, 'Merauke', 'Kabupaten'),
  (110, 36, 'Nabire', 'Kabupaten'),
  (111, 37, 'Jayawijaya', 'Kabupaten'),
  (112, 38, 'Sorong', 'Kota');

INSERT IGNORE INTO wilayah_kecamatan (id, kota_id, nama) VALUES
  (1, 81, 'Palaran'),
  (2, 81, 'Samarinda Seberang'),
  (3, 81, 'Samarinda Ulu'),
  (4, 81, 'Samarinda Ilir'),
  (5, 81, 'Loa Janan Ilir'),
  (6, 81, 'Sungai Kunjang'),
  (7, 81, 'Sambutan'),
  (8, 81, 'Sungai Pinang'),
  (9, 81, 'Samarinda Utara'),
  (10, 81, 'Loa Bakung'),
  (11, 80, 'Balikpapan Kota'),
  (12, 80, 'Balikpapan Barat'),
  (13, 80, 'Balikpapan Selatan'),
  (14, 80, 'Balikpapan Tengah'),
  (15, 80, 'Balikpapan Timur'),
  (16, 80, 'Balikpapan Utara'),
  (17, 82, 'Bontang Utara'),
  (18, 82, 'Bontang Selatan'),
  (19, 82, 'Bontang Barat'),
  (20, 28, 'Cilandak'),
  (21, 28, 'Jagakarsa'),
  (22, 28, 'Kebayoran Baru'),
  (23, 28, 'Kebayoran Lama'),
  (24, 28, 'Mampang Prapatan'),
  (25, 28, 'Pancoran'),
  (26, 28, 'Pasar Minggu'),
  (27, 28, 'Pesanggrahan'),
  (28, 28, 'Setiabudi'),
  (29, 28, 'Tebet');

-- Katalog vendor bersama, dikelola admin.
-- harga       = harga (atau harga mulai dari) -> dipakai untuk perhitungan budget
-- harga_maks  = batas atas kisaran harga; 0 = harga tunggal
-- Lokasi disimpan sebagai id wilayah (bukan teks bebas) supaya filter akurat dan tetap
-- berfungsi setelah server dimatikan/dihidupkan. kecamatan_id boleh kosong (opsional).
CREATE TABLE vendors (
  id           INT           NOT NULL PRIMARY KEY,
  nama         VARCHAR(150)  NOT NULL,
  kategori     ENUM('WO','Venue','Catering','Decoration','MUA',
                    'Bridal Attire','Documentation','Entertainment','Invitation') NOT NULL,
  harga        BIGINT        NOT NULL,
  harga_maks   BIGINT        NOT NULL DEFAULT 0,
  foto         VARCHAR(255)  NOT NULL DEFAULT '',   -- path di folder public, mis. uploads/vendor-3-1700000000.jpg
  deskripsi    VARCHAR(1000) NOT NULL DEFAULT '',
  telepon      VARCHAR(25)   NOT NULL DEFAULT '',   -- nomor telepon / WhatsApp
  provinsi_id  INT           NULL,
  kota_id      INT           NULL,
  kecamatan_id INT           NULL,
  alamat       VARCHAR(255)  NOT NULL DEFAULT '',
  tingkat_manual ENUM('hemat','menengah','premium') NULL,
  CONSTRAINT ck_harga_positif CHECK (harga >= 0),
  CONSTRAINT ck_harga_maks CHECK (harga_maks = 0 OR harga_maks >= harga),
  CONSTRAINT fk_vendor_provinsi FOREIGN KEY (provinsi_id) REFERENCES wilayah_provinsi (id),
  CONSTRAINT fk_vendor_kota FOREIGN KEY (kota_id) REFERENCES wilayah_kota (id),
  CONSTRAINT fk_vendor_kecamatan FOREIGN KEY (kecamatan_id) REFERENCES wilayah_kecamatan (id),
  INDEX idx_vendor_provinsi (provinsi_id),
  INDEX idx_vendor_kota (kota_id),
  INDEX idx_vendor_kecamatan (kecamatan_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Batas tingkat harga per kategori (global untuk semua pengguna). Harga sampai batas_hemat = Hemat,
-- sampai batas_menengah = Menengah, di atasnya = Premium.
CREATE TABLE batas_harga (
  kategori       ENUM('WO','Venue','Catering','Decoration','MUA',
                'Bridal Attire','Documentation','Entertainment','Invitation') NOT NULL PRIMARY KEY,
  batas_hemat    BIGINT NOT NULL,
  batas_menengah BIGINT NOT NULL,
  CONSTRAINT ck_batas_urut CHECK (batas_hemat > 0 AND batas_menengah > batas_hemat)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

INSERT INTO batas_harga (kategori, batas_hemat, batas_menengah) VALUES
  ('WO', 5000000, 15000000),
  ('Venue', 10000000, 30000000),
  ('Catering', 15000000, 40000000),
  ('Decoration', 8000000, 25000000),
  ('MUA', 3000000, 8000000),
  ('Bridal Attire', 4000000, 12000000),
  ('Documentation', 5000000, 15000000),
  ('Entertainment', 3000000, 10000000),
  ('Invitation', 1500000, 5000000);

-- Satu wedding plan untuk setiap pengguna. total_budget = Total Budget di halaman Budget.
CREATE TABLE wedding_plan (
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

-- Vendor yang dipilih setiap pengguna
CREATE TABLE vendor_dipilih (
  user_id   INT NOT NULL,
  vendor_id INT NOT NULL,
  waktu_pilih DATETIME NULL,   -- kapan vendor dipilih (untuk rekap admin)
  PRIMARY KEY (user_id, vendor_id),
  CONSTRAINT fk_pilih_user FOREIGN KEY (user_id) REFERENCES users (id) ON DELETE CASCADE,
  CONSTRAINT fk_pilih_vendor FOREIGN KEY (vendor_id) REFERENCES vendors (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE checklist_tasks (
  user_id  INT          NOT NULL,
  id       INT          NOT NULL,
  judul    VARCHAR(200) NOT NULL,
  kategori ENUM('WO','Venue','Catering','Decoration','MUA',
                'Bridal Attire','Documentation','Entertainment','Invitation') NOT NULL,
  tenggat  DATE         NULL,
  selesai  TINYINT(1)   NOT NULL DEFAULT 0,
  PRIMARY KEY (user_id, id),
  CONSTRAINT fk_task_user FOREIGN KEY (user_id) REFERENCES users (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Event tambahan (tombol "+ Tambah Event"). Jadwal otomatis tidak disimpan, selalu dihitung ulang.
CREATE TABLE timeline_events (
  user_id INT          NOT NULL,
  id      INT          NOT NULL,
  judul   VARCHAR(200) NOT NULL,
  tanggal DATE         NULL,
  label   VARCHAR(50)  NOT NULL DEFAULT '',
  PRIMARY KEY (user_id, id),
  CONSTRAINT fk_event_user FOREIGN KEY (user_id) REFERENCES users (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Pengeluaran budget. vendor_id terisi jika pengeluaran berasal dari vendor yang dipilih.
CREATE TABLE expenses (
  user_id   INT          NOT NULL,
  id        INT          NOT NULL,
  deskripsi VARCHAR(200) NOT NULL,
  kategori  ENUM('WO','Venue','Catering','Decoration','MUA',
                 'Bridal Attire','Documentation','Entertainment','Invitation') NOT NULL,
  jumlah    BIGINT       NOT NULL,
  vendor_id INT          NULL,
  PRIMARY KEY (user_id, id),
  CONSTRAINT ck_jumlah_positif CHECK (jumlah > 0),
  CONSTRAINT fk_expense_user FOREIGN KEY (user_id) REFERENCES users (id) ON DELETE CASCADE,
  CONSTRAINT fk_expense_vendor FOREIGN KEY (vendor_id) REFERENCES vendors (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
