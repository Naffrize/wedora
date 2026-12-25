#pragma once
#include <string>

// Kategori vendor / tugas (sesuai filter di halaman Vendors pada desain Figma)
enum class Kategori {
    WO, Venue, Catering, Decoration, MUA,
    BridalAttire, Documentation, Entertainment, Invitation
};

const int JUMLAH_KATEGORI = 9;

std::string kategoriKeString(Kategori k);
Kategori kategoriDariIndeks(int indeks);   // 0..8
bool kategoriDariString(const std::string& teks, Kategori& hasil); // untuk JSON/API
std::string formatRupiah(long long jumlah); // contoh: Rp10.000.000
bool tanggalValid(const std::string& teks);  // format YYYY-MM-DD, tanggal nyata
long long hariDariTanggal(const std::string& tanggal);  // jumlah hari sejak 1970-01-01
std::string tanggalDariHari(long long hari);            // kebalikan fungsi di atas
std::string tambahHari(const std::string& tanggal, int selisih);  // selisih boleh negatif
std::string tanggalHariIni();                           // tanggal komputer, YYYY-MM-DD
std::string waktuSekarang();                            // tanggal dan jam komputer, "YYYY-MM-DD HH:MM:SS"

// ---- Validasi input ----
std::string rapikan(const std::string& teks);   // buang spasi/tab/enter di awal dan akhir
// Satu '@', bagian sebelum '@' tidak kosong, domain berisi '.' (tidak di awal/akhir), tanpa spasi
bool emailValid(const std::string& email);
// Jumlah karakter UTF-8 (bukan byte), supaya teks multibyte dihitung per karakter
size_t panjangKarakter(const std::string& teks);
// Password minimal 8 karakter dan harus mengandung huruf dan angka
bool passwordValid(const std::string& password);
