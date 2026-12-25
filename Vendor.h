#pragma once
#include <optional>
#include <string>
#include "BaseEntity.h"
#include "Utils.h"
#include "TingkatHarga.h"

// Keterangan tambahan vendor yang diisi admin. Tidak memengaruhi perhitungan budget,
// jadi tetap boleh diubah walau vendor sedang dipilih pengguna.
struct DetailVendor {
    std::string deskripsi;
    std::string telepon;          // nomor telepon / WhatsApp
    std::string alamat;           // alamat lengkap
    int provinsiId = 0;           // 0 = belum diatur
    int kotaId = 0;
    int kecamatanId = 0;          // opsional
    long long hargaMaks = 0;      // 0 = harga tunggal; > 0 = kisaran harga (harga .. hargaMaks)
};

class Vendor : public BaseEntity {
private:
    std::string nama;
    Kategori kategori;
    long long harga;
    bool dipilih;
    std::string waktuPilih;   // "YYYY-MM-DD HH:MM:SS" saat dipilih pengguna; kosong = belum dipilih
    DetailVendor detail;
    std::optional<Tingkat> tingkatManual;   // kosong = tingkat dihitung otomatis dari harga
    std::string foto;   // path relatif di folder public, mis. "uploads/vendor-3.jpg"; kosong = gambar bawaan kategori
public:
    Vendor(int id, const std::string& nama, Kategori kategori, long long harga,
           const std::string& foto = "");

    const std::string& getNama() const { return nama; }
    Kategori getKategori() const { return kategori; }
    long long getHarga() const { return harga; }
    bool isDipilih() const { return dipilih; }
    const std::string& getWaktuPilih() const { return waktuPilih; }
    void setWaktuPilih(const std::string& waktu) { waktuPilih = waktu; }
    const std::string& getFoto() const { return foto; }
    void setFoto(const std::string& fotoBaru) { foto = fotoBaru; }
    const DetailVendor& getDetail() const { return detail; }
    void setDetail(const DetailVendor& baru) { detail = baru; }
    std::optional<Tingkat> getTingkatManual() const { return tingkatManual; }
    void setTingkatManual(std::optional<Tingkat> tingkat) { tingkatManual = tingkat; }

    // Dipakai admin untuk mengubah data katalog (hanya boleh jika vendor belum dipilih)
    void ubahData(const std::string& namaBaru, Kategori kategoriBaru, long long hargaBaru) {
        nama = namaBaru; kategori = kategoriBaru; harga = hargaBaru;
    }

    void pilih()      { dipilih = true; }
    void batalPilih() { dipilih = false; }

    void tampilkan() const override;
};
