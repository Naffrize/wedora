#include "Budget.h"
#include <iostream>
#include <iomanip>
#include <algorithm>

Budget::Budget(long long total) : total(total), idBerikutnya(1) {}

bool Budget::setTotal(long long totalBaru) {
    if (totalBaru < 0 || totalBaru < totalTerpakai()) return false;
    total = totalBaru;
    return true;
}

int Budget::tambahPengeluaran(const std::string& deskripsi, Kategori kategori,
                              long long jumlah, int vendorId) {
    if (jumlah <= 0 || jumlah > sisa()) return 0;
    daftarPengeluaran.emplace_back(idBerikutnya, deskripsi, kategori, jumlah, vendorId);
    return idBerikutnya++;
}

void Budget::muatPengeluaran(int id, const std::string& deskripsi, Kategori kategori,
                             long long jumlah, int vendorId) {
    daftarPengeluaran.emplace_back(id, deskripsi, kategori, jumlah, vendorId);
    if (id >= idBerikutnya) idBerikutnya = id + 1;
}

bool Budget::hapusPengeluaranVendor(int vendorId) {
    auto awalHapus = std::remove_if(daftarPengeluaran.begin(), daftarPengeluaran.end(),
        [vendorId](const Expense& e) { return e.getVendorId() == vendorId; });
    bool adaYangDihapus = awalHapus != daftarPengeluaran.end();
    daftarPengeluaran.erase(awalHapus, daftarPengeluaran.end());
    return adaYangDihapus;
}

Budget::HasilHapus Budget::hapusPengeluaran(int id) {
    for (auto it = daftarPengeluaran.begin(); it != daftarPengeluaran.end(); ++it) {
        if (it->getId() != id) continue;
        if (it->getVendorId() > 0) return HasilHapus::DariVendor;
        daftarPengeluaran.erase(it);
        return HasilHapus::Berhasil;
    }
    return HasilHapus::TidakDitemukan;
}

long long Budget::totalTerpakai() const {
    long long hasil = 0;
    for (const auto& e : daftarPengeluaran) hasil += e.getJumlah();
    return hasil;
}

double Budget::persenTerpakai() const {
    return total == 0 ? 0.0 : totalTerpakai() * 100.0 / total;
}

long long Budget::totalPerKategori(Kategori k) const {
    long long hasil = 0;
    for (const auto& e : daftarPengeluaran)
        if (e.getKategori() == k) hasil += e.getJumlah();
    return hasil;
}

void Budget::tampilkanRingkasan() const {
    std::cout << "Total Budget   : " << formatRupiah(total) << "\n"
              << "Total Terpakai : " << formatRupiah(totalTerpakai()) << "\n"
              << "Sisa Budget    : " << formatRupiah(sisa()) << "\n"
              << "Penggunaan     : " << std::fixed << std::setprecision(0)
              << persenTerpakai() << "%\n";
    std::cout << "\nBudget Breakdown (per kategori):\n";
    for (int i = 0; i < JUMLAH_KATEGORI; ++i) {
        Kategori k = kategoriDariIndeks(i);
        long long jml = totalPerKategori(k);
        if (jml > 0)
            std::cout << "  " << std::left << std::setw(15) << kategoriKeString(k)
                      << formatRupiah(jml) << "\n";
    }
    std::cout << "\nVendor Expenses:\n";
    for (const auto& e : daftarPengeluaran) { std::cout << "  "; e.tampilkan(); }
}
