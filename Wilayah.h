#pragma once
#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

// Wilayah bertingkat: Provinsi -> Kota/Kabupaten -> Kecamatan.
// Lokasi vendor disimpan sebagai id wilayah (bukan teks alamat bebas), sehingga filter akurat.
struct Provinsi  { int id; std::string nama; };
struct Kota      { int id; int provinsiId; std::string nama; std::string tipe; };  // tipe: "Kota" / "Kabupaten"
struct Kecamatan { int id; int kotaId; std::string nama; };

class DaftarWilayah {
private:
    std::vector<Provinsi> provinsi;
    std::vector<Kota> kota;
    std::vector<Kecamatan> kecamatan;
    int idKotaBerikut = 1, idKecamatanBerikut = 1;

    static bool samaTanpaKapital(const std::string& a, const std::string& b) {
        if (a.size() != b.size()) return false;
        for (size_t i = 0; i < a.size(); ++i)
            if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
                return false;
        return true;
    }

public:
    // --- Memulihkan dari database (id asli dipertahankan) ---
    void muatProvinsi(int id, const std::string& nama) { provinsi.push_back({id, nama}); }
    void muatKota(int id, int provinsiId, const std::string& nama, const std::string& tipe) {
        kota.push_back({id, provinsiId, nama, tipe});
        if (id >= idKotaBerikut) idKotaBerikut = id + 1;
    }
    void muatKecamatan(int id, int kotaId, const std::string& nama) {
        kecamatan.push_back({id, kotaId, nama});
        if (id >= idKecamatanBerikut) idKecamatanBerikut = id + 1;
    }

    // --- Pencarian ---
    const Provinsi* cariProvinsi(int id) const {
        for (const auto& p : provinsi) if (p.id == id) return &p;
        return nullptr;
    }
    const Kota* cariKota(int id) const {
        for (const auto& k : kota) if (k.id == id) return &k;
        return nullptr;
    }
    const Kecamatan* cariKecamatan(int id) const {
        for (const auto& c : kecamatan) if (c.id == id) return &c;
        return nullptr;
    }
    const std::vector<Provinsi>& semuaProvinsi() const { return provinsi; }
    const std::vector<Kota>& semuaKota() const { return kota; }
    const std::vector<Kecamatan>& semuaKecamatan() const { return kecamatan; }

    // Id kota/kecamatan yang akan dipakai jika data baru ditambahkan (database memakai AUTO_INCREMENT)
    bool adaKota(int provinsiId, const std::string& nama, const std::string& tipe) const {
        for (const auto& k : kota)
            if (k.provinsiId == provinsiId && k.tipe == tipe && samaTanpaKapital(k.nama, nama)) return true;
        return false;
    }
    bool adaKecamatan(int kotaId, const std::string& nama) const {
        for (const auto& c : kecamatan)
            if (c.kotaId == kotaId && samaTanpaKapital(c.nama, nama)) return true;
        return false;
    }
    int tambahKota(int provinsiId, const std::string& nama, const std::string& tipe) {
        kota.push_back({idKotaBerikut, provinsiId, nama, tipe});
        return idKotaBerikut++;
    }
    int tambahKecamatan(int kotaId, const std::string& nama) {
        kecamatan.push_back({idKecamatanBerikut, kotaId, nama});
        return idKecamatanBerikut++;
    }
    void hapusKotaTerakhir() { if (!kota.empty()) { kota.pop_back(); --idKotaBerikut; } }
    void hapusKecamatanTerakhir() { if (!kecamatan.empty()) { kecamatan.pop_back(); --idKecamatanBerikut; } }

    // "Kota Samarinda" / "Kab. Kutai Kartanegara"
    static std::string labelKota(const Kota& k) {
        return (k.tipe == "Kabupaten" ? "Kab. " : "Kota ") + k.nama;
    }
};
