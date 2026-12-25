#pragma once
#include <string>
#include "BaseEntity.h"
#include "Utils.h"

// Satu baris pengeluaran. vendorId > 0 jika berasal dari vendor yang dipilih.
class Expense : public BaseEntity {
private:
    std::string deskripsi;
    Kategori kategori;
    long long jumlah;
    int vendorId;
public:
    Expense(int id, const std::string& deskripsi, Kategori kategori,
            long long jumlah, int vendorId = 0);

    const std::string& getDeskripsi() const { return deskripsi; }
    Kategori getKategori() const { return kategori; }
    long long getJumlah() const { return jumlah; }
    int getVendorId() const { return vendorId; }

    void tampilkan() const override;
};
