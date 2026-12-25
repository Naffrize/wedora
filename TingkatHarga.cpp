#include "TingkatHarga.h"

namespace {
const long long BATAS_MAKS = 1000000000000LL;   // Rp1 triliun
}

std::string tingkatKeString(Tingkat tingkat) {
    switch (tingkat) {
        case Tingkat::Hemat:    return "hemat";
        case Tingkat::Menengah: return "menengah";
        case Tingkat::Premium:  return "premium";
    }
    return "menengah";
}

std::string tingkatKeLabel(Tingkat tingkat, bool denganInggris) {
    switch (tingkat) {
        case Tingkat::Hemat:    return denganInggris ? "Hemat (Low)" : "Hemat";
        case Tingkat::Menengah: return denganInggris ? "Menengah (Medium)" : "Menengah";
        case Tingkat::Premium:  return denganInggris ? "Premium (High)" : "Premium";
    }
    return "Menengah";
}

bool tingkatDariString(const std::string& teks, Tingkat& hasil) {
    if (teks == "hemat")    { hasil = Tingkat::Hemat;    return true; }
    if (teks == "menengah") { hasil = Tingkat::Menengah; return true; }
    if (teks == "premium")  { hasil = Tingkat::Premium;  return true; }
    return false;
}

KebijakanTingkat::KebijakanTingkat() {
    // Angka bawaan (rupiah), urutan sama dengan enum Kategori
    const BatasHarga bawaan[JUMLAH_KATEGORI] = {
        { 5000000, 15000000},   // WO
        {10000000, 30000000},   // Venue
        {15000000, 40000000},   // Catering
        { 8000000, 25000000},   // Decoration
        { 3000000,  8000000},   // MUA
        { 4000000, 12000000},   // Bridal Attire
        { 5000000, 15000000},   // Documentation
        { 3000000, 10000000},   // Entertainment
        { 1500000,  5000000},   // Invitation
    };
    for (int i = 0; i < JUMLAH_KATEGORI; ++i) batas[i] = bawaan[i];
}

Tingkat KebijakanTingkat::tentukan(Kategori kategori, long long harga) const {
    const BatasHarga& b = getBatas(kategori);
    if (harga <= b.hemat) return Tingkat::Hemat;
    if (harga <= b.menengah) return Tingkat::Menengah;
    return Tingkat::Premium;
}

const BatasHarga& KebijakanTingkat::getBatas(Kategori kategori) const {
    return batas.at(static_cast<int>(kategori));
}

bool KebijakanTingkat::setBatas(Kategori kategori, long long hemat, long long menengah) {
    if (hemat <= 0 || menengah <= hemat || menengah > BATAS_MAKS) return false;
    batas[static_cast<int>(kategori)] = {hemat, menengah};
    return true;
}

long long KebijakanTingkat::batasAnggaranHemat() const {
    long long total = 0;
    for (const auto& b : batas) total += b.second.hemat;
    return total;
}

long long KebijakanTingkat::batasAnggaranMenengah() const {
    long long total = 0;
    for (const auto& b : batas) total += b.second.menengah;
    return total;
}

Tingkat KebijakanTingkat::tingkatAnggaran(long long totalBudget) const {
    if (totalBudget <= batasAnggaranHemat()) return Tingkat::Hemat;
    if (totalBudget <= batasAnggaranMenengah()) return Tingkat::Menengah;
    return Tingkat::Premium;
}
