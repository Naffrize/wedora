#pragma once
#include <map>
#include <string>
#include "Utils.h"

// Tingkat harga vendor untuk pengelompokan di halaman Vendors
enum class Tingkat { Hemat, Menengah, Premium };
std::string tingkatKeString(Tingkat tingkat);                        // "hemat", "menengah", "premium"
// Untuk ditampilkan: "Hemat"; dengan padanan Inggris: "Hemat (Low)", "Menengah (Medium)", "Premium (High)"
std::string tingkatKeLabel(Tingkat tingkat, bool denganInggris = false);
bool tingkatDariString(const std::string& teks, Tingkat& hasil);     // false jika bukan salah satunya

struct BatasHarga {
    long long hemat;      // harga sampai nilai ini dianggap Hemat
    long long menengah;   // harga di atas 'hemat' sampai nilai ini dianggap Menengah; selebihnya Premium
};

// Menentukan tingkat dari harga memakai batas per kategori. Batas bisa diubah admin.
class KebijakanTingkat {
private:
    std::map<int, BatasHarga> batas;   // kunci: nomor urut Kategori
public:
    KebijakanTingkat();                // memasang angka bawaan untuk sembilan kategori

    Tingkat tentukan(Kategori kategori, long long harga) const;
    const BatasHarga& getBatas(Kategori kategori) const;
    // Mengembalikan false (tanpa mengubah apa pun) jika hemat <= 0, menengah <= hemat, atau terlalu besar
    bool setBatas(Kategori kategori, long long hemat, long long menengah);

    // ---- Pengelompokan anggaran pengguna (Low / Medium / High) ----
    // Batas anggaran = jumlah batas semua kategori. Contoh bawaan: Hemat sampai Rp54,5 juta,
    // Menengah sampai Rp160 juta, di atasnya Premium. Ikut berubah jika admin mengubah batas.
    long long batasAnggaranHemat() const;
    long long batasAnggaranMenengah() const;
    Tingkat tingkatAnggaran(long long totalBudget) const;   // pemanggil memastikan totalBudget > 0
};
