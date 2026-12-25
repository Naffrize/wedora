-- WEDORA - data contoh TAMBAHAN untuk tingkat harga (opsional, aman diulang).
-- Melengkapi 9 vendor bawaan (03_data_contoh.sql) menjadi 27 vendor = 3 per kategori,
-- masing-masing satu untuk tingkat Hemat, Menengah, dan Premium.
-- Jalankan SAAT SERVER MATI. Id 10-27 sengaja dipakai (INSERT IGNORE: baris yang sudah ada dilewati).
-- Lokasi memakai kota/kabupaten yang sudah ada; boleh dilengkapi lewat Admin -> Ubah.

USE wedora_db;
SET NAMES utf8mb4;

SET @samarinda = (SELECT id FROM wilayah_kota WHERE nama = 'Samarinda' AND tipe = 'Kota');
SET @balikpapan = (SELECT id FROM wilayah_kota WHERE nama = 'Balikpapan' AND tipe = 'Kota');
SET @jaksel = (SELECT id FROM wilayah_kota WHERE nama = 'Jakarta Selatan' AND tipe = 'Kota');
SET @kaltim = (SELECT id FROM wilayah_provinsi WHERE nama = 'Kalimantan Timur');
SET @dki = (SELECT id FROM wilayah_provinsi WHERE nama = 'DKI Jakarta');

INSERT IGNORE INTO vendors (id, nama, kategori, harga, deskripsi, telepon, provinsi_id, kota_id, alamat) VALUES
  -- WO: Hemat (id 10) & Menengah (id 11); Premium sudah ada (id 5)
  (10, 'WO Sederhana Bahagia', 'WO', 4000000, 'Paket koordinasi hari H yang ringkas dan hemat.', '081234567810', @kaltim, @samarinda, ''),
  (11, 'Harmoni Wedding Organizer', 'WO', 12000000, 'Paket dekorasi + koordinasi vendor lengkap.', '081234567811', @kaltim, @balikpapan, ''),
  -- Venue: Menengah (id 12) & Premium (id 13); Hemat sudah ada (id 1)
  (12, 'Pendopo Asri Venue', 'Venue', 22000000, 'Pendopo luas dengan taman, kapasitas 800 tamu.', '081234567812', @kaltim, @samarinda, ''),
  (13, 'Royal Palace Ballroom', 'Venue', 45000000, 'Ballroom mewah dengan lampu kristal.', '081234567813', @dki, @jaksel, ''),
  -- Catering: Menengah (id 14) & Premium (id 15); Hemat sudah ada (id 2)
  (14, 'Cita Rasa Catering', 'Catering', 30000000, 'Buffet nusantara dan internasional 500-800 pax.', '081234567814', @kaltim, @samarinda, ''),
  (15, 'Grand Feast Catering', 'Catering', 60000000, 'Fine dining dan prasmanan premium, 1000 pax.', '081234567815', @dki, @jaksel, ''),
  -- Decoration: Hemat (id 16) & Premium (id 17); Menengah sudah ada (id 3)
  (16, 'Dekor Sederhana Asri', 'Decoration', 6000000, 'Dekorasi pelaminan minimalis dan rapi.', '081234567816', @kaltim, @samarinda, ''),
  (17, 'Imperial Decoration', 'Decoration', 35000000, 'Dekorasi premium bertema megah dan eksklusif.', '081234567817', @dki, @jaksel, ''),
  -- MUA: Hemat (id 18) & Premium (id 19); Menengah sudah ada (id 4)
  (18, 'Cantik Alami MUA', 'MUA', 2500000, 'Riasan natural untuk akad, tanpa keluarga inti.', '081234567818', @kaltim, @samarinda, ''),
  (19, 'Luxe Bridal Makeup', 'MUA', 12000000, 'Riasan pengantin dan keluarga, termasuk trial.', '081234567819', @dki, @jaksel, ''),
  -- Bridal Attire: Hemat (id 20) & Menengah (id 21); Premium sudah ada (id 6)
  (20, 'Sewa Busana Kasih', 'Bridal Attire', 3000000, 'Sewa gaun pengantin klasik dan jas.', '081234567820', @kaltim, @samarinda, ''),
  (21, 'Butik Anggun', 'Bridal Attire', 9000000, 'Custom gaun dan jas dengan fitting 2x.', '081234567821', @kaltim, @balikpapan, ''),
  -- Documentation: Hemat (id 22) & Premium (id 23); Menengah sudah ada (id 7)
  (22, 'Foto Kenangan', 'Documentation', 4000000, 'Foto pernikahan, album cetak, tanpa video.', '081234567822', @kaltim, @samarinda, ''),
  (23, 'Cinema Wedding Film', 'Documentation', 28000000, 'Foto + video sinematik + prewedding + drone.', '081234567823', @dki, @jaksel, ''),
  -- Entertainment: Hemat (id 24) & Premium (id 25); Menengah sudah ada (id 8)
  (24, 'Akustik Santai', 'Entertainment', 2500000, 'Solo akustik + sound system sederhana.', '081234567824', @kaltim, @samarinda, ''),
  (25, 'Orkestra Megah', 'Entertainment', 18000000, 'Live band, MC, dan string quartet.', '081234567825', @dki, @jaksel, ''),
  -- Invitation: Hemat (id 26) & Premium (id 27); Menengah sudah ada (id 9)
  (26, 'Cetak Undangan Hemat', 'Invitation', 1000000, 'Undangan cetak standar 200 lembar.', '081234567826', @kaltim, @samarinda, ''),
  (27, 'Undangan Eksklusif Emas', 'Invitation', 8000000, 'Undangan custom dengan emboss dan laser cut.', '081234567827', @dki, @jaksel, '');
