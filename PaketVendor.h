#pragma once
#include <vector>
#include "WeddingPlan.h"
#include "TingkatHarga.h"

// Satu baris paket: vendor yang disarankan untuk satu kategori.
struct ItemPaket {
    Kategori kategori = Kategori::WO;
    int vendorId = 0;                          // 0 = katalog tidak punya vendor di kategori ini
    Tingkat tingkatVendor = Tingkat::Menengah;
    bool pengganti = false;      // tidak ada vendor setingkat, diganti vendor dari tingkat terdekat
    bool sudahDipilih = false;   // pengguna sudah memilih vendor di kategori ini; paket tidak mengubahnya
};

// Paket vendor: satu vendor per kategori sesuai tingkat harga (Hemat / Menengah / Premium),
// supaya pengguna bisa memilih semua vendor sekaligus sesuai anggaran.
// Paket hanya saran: pengguna tetap bisa mengganti atau membuang vendor sebelum memilihnya.
class PaketVendor {
private:
    Tingkat tingkat;
    std::vector<ItemPaket> item;
    long long totalBaru;     // harga vendor paket yang belum dipilih
    long long totalSudah;    // harga vendor yang sudah dipilih sebelumnya (kategori yang sama)
    int jumlahBaru;

    explicit PaketVendor(Tingkat tingkat);

public:
    // Menyusun paket dari daftar vendor milik 'plan'. Tingkat tiap vendor dihitung dengan 'katalog'
    // (batas harga global + penimpaan admin). Di tiap kategori dipilih vendor setingkat yang paling
    // murah; jika tidak ada, vendor dari tingkat terdekat (yang lebih murah didahulukan).
    static PaketVendor susun(const WeddingPlan& plan, const WeddingPlan& katalog, Tingkat tingkat);

    Tingkat getTingkat() const { return tingkat; }
    const std::vector<ItemPaket>& getItem() const { return item; }
    long long getTotalBaru() const { return totalBaru; }
    long long getTotalSemua() const { return totalBaru + totalSudah; }
    int getJumlahBaru() const { return jumlahBaru; }
    std::vector<int> idVendorBaru() const;              // vendor paket yang belum dipilih
    bool cukup(long long sisaBudget) const { return totalBaru <= sisaBudget; }
};
