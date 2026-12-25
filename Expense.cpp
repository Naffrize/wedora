#include "Expense.h"
#include <iostream>

Expense::Expense(int id, const std::string& deskripsi, Kategori kategori,
                 long long jumlah, int vendorId)
    : BaseEntity(id), deskripsi(deskripsi), kategori(kategori),
      jumlah(jumlah), vendorId(vendorId) {}

void Expense::tampilkan() const {
    std::cout << "[" << id << "] " << deskripsi << " ("
              << kategoriKeString(kategori) << ") - "
              << formatRupiah(jumlah) << "\n";
}
