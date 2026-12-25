-- WEDORA - langkah 3 (opsional): mengisi data contoh sesuai desain Figma.
-- Jalankan setelah 02_skema.sql, SAAT SERVER WEDORA SEDANG MATI
-- (server menyimpan data dari memorinya, jadi insert manual saat server jalan bisa tertimpa).

USE wedora_db;
SET NAMES utf8mb4;

-- Katalog vendor: satu vendor untuk setiap kategori. Foto kosong = gambar bawaan kategori.
-- Lokasi dirujuk lewat tabel wilayah (dibuat oleh 02_skema.sql). Contoh ini sengaja tersebar
-- di Samarinda, Balikpapan, dan Jakarta Selatan supaya filter lokasi bisa dicoba.
SET @samarinda = (SELECT id FROM wilayah_kota WHERE nama = 'Samarinda' AND tipe = 'Kota');
SET @balikpapan = (SELECT id FROM wilayah_kota WHERE nama = 'Balikpapan' AND tipe = 'Kota');
SET @jaksel = (SELECT id FROM wilayah_kota WHERE nama = 'Jakarta Selatan' AND tipe = 'Kota');
SET @kaltim = (SELECT id FROM wilayah_provinsi WHERE nama = 'Kalimantan Timur');
SET @dki = (SELECT id FROM wilayah_provinsi WHERE nama = 'DKI Jakarta');

INSERT INTO vendors (id, nama, kategori, harga, harga_maks, deskripsi, telepon,
                     provinsi_id, kota_id, kecamatan_id, alamat) VALUES
  (1, 'Elegant Garden Venue', 'Venue', 10000000, 20000000,
      'Venue taman terbuka dengan kapasitas hingga 500 tamu.', '081234567801',
      @kaltim, @samarinda,
      (SELECT id FROM wilayah_kecamatan WHERE kota_id = @samarinda AND nama = 'Samarinda Ulu'),
      'Jl. Juanda No. 12'),
  (2, 'Royal Catering', 'Catering', 15000000, 0,
      'Prasmanan dan buffet untuk 300 - 1000 tamu, menu nusantara dan internasional.', '081234567802',
      @kaltim, @samarinda,
      (SELECT id FROM wilayah_kecamatan WHERE kota_id = @samarinda AND nama = 'Sungai Pinang'),
      'Jl. Pangeran Antasari No. 5'),
  (3, 'Royal Decoration', 'Decoration', 12000000, 25000000,
      'Dekorasi pelaminan dan panggung bertema modern, rustic, atau adat.', '081234567803',
      @kaltim, @balikpapan,
      (SELECT id FROM wilayah_kecamatan WHERE kota_id = @balikpapan AND nama = 'Balikpapan Selatan'),
      'Jl. Jenderal Sudirman No. 20'),
  (4, 'Beauty MUA', 'MUA', 5000000, 0,
      'Riasan pengantin adat dan modern, termasuk keluarga inti.', '081234567804',
      @kaltim, @samarinda, NULL, 'Jl. Gajah Mada No. 8'),
  (5, 'Elegance Wedding Organizer', 'WO', 25000000, 60000000,
      'Paket full planning dan on-the-day coordinator.', '081234567805',
      @kaltim, @balikpapan, NULL, ''),
  (6, 'Aurelia Bridal House', 'Bridal Attire', 18000000, 0,
      'Sewa dan custom gaun pengantin, jas, serta busana keluarga.', '081234567806',
      @dki, @jaksel,
      (SELECT id FROM wilayah_kecamatan WHERE kota_id = @jaksel AND nama = 'Kebayoran Baru'),
      'Jl. Senopati No. 3'),
  (7, 'Moment Capture Photography', 'Documentation', 12000000, 0,
      'Foto dan video pernikahan, termasuk prewedding dan album.', '081234567807',
      @kaltim, @samarinda,
      (SELECT id FROM wilayah_kecamatan WHERE kota_id = @samarinda AND nama = 'Samarinda Ilir'),
      'Jl. Mulawarman No. 17'),
  (8, 'Harmoni Entertainment', 'Entertainment', 10000000, 15000000,
      'Live band, MC, dan sound system untuk resepsi.', '081234567808',
      @kaltim, @balikpapan, NULL, ''),
  (9, 'Pesona Invitation Studio', 'Invitation', 5000000, 0,
      'Undangan cetak dan digital dengan desain eksklusif.', '081234567809',
      @kaltim, @samarinda, NULL, '');

-- Contoh wedding plan milik akun admin (id 1). Pengguna baru mulai dengan plan kosong.
INSERT INTO wedding_plan (user_id, nama_pasangan, tanggal, lokasi, jumlah_tamu, konsep, total_budget)
VALUES (1, 'Sarira & Leya', '2027-06-20', 'Samarinda', 500, 'Elegant', 150000000);

INSERT INTO checklist_tasks (user_id, id, judul, kategori, tenggat, selesai) VALUES
  (1, 1, 'Finalize catering menu',      'Catering',      '2027-02-15', 1),
  (1, 2, 'Confirm MUA',                 'MUA',           '2027-03-18', 1),
  (1, 3, 'Finalize decoration concept', 'Decoration',    '2027-03-20', 0),
  (1, 4, 'Send wedding invitations',    'Invitation',    '2027-05-05', 0),
  (1, 5, 'Book wedding photographer',   'Documentation', '2027-04-06', 0);
