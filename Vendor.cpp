#include "Vendor.h"
#include <iostream>

Vendor::Vendor(int id, const std::string& nama, Kategori kategori, long long harga,
               const std::string& foto)
    : BaseEntity(id), nama(nama), kategori(kategori), harga(harga), dipilih(false), foto(foto) {}

void Vendor::tampilkan() const {
    std::cout << "[" << id << "] " << nama
              << " (" << kategoriKeString(kategori) << ") - "
              << formatRupiah(harga)
              << (dipilih ? "  [v Dipilih]" : "  [Pilih]") << "\n";
}
