#pragma once
#include <vector>
#include "Expense.h"

class Budget {
private:
    long long total;
    std::vector<Expense> daftarPengeluaran;
    int idBerikutnya;
public:
    explicit Budget(long long total = 0);

    long long getTotal() const { return total; }
    bool setTotal(long long totalBaru);          // gagal jika negatif atau < total terpakai

    enum class HasilHapus { Berhasil, TidakDitemukan, DariVendor };

    // Mengembalikan id pengeluaran baru, atau 0 jika jumlah <= 0 / melebihi sisa budget
    int tambahPengeluaran(const std::string& deskripsi, Kategori kategori,
                          long long jumlah, int vendorId = 0);
    bool hapusPengeluaranVendor(int vendorId);
    // Hanya pengeluaran manual; pengeluaran vendor dihapus dengan membatalkan pilihan vendornya
    HasilHapus hapusPengeluaran(int id);
    // Memulihkan pengeluaran dari database (id asli dipertahankan, tanpa cek sisa budget)
    void muatPengeluaran(int id, const std::string& deskripsi, Kategori kategori,
                         long long jumlah, int vendorId);

    long long totalTerpakai() const;
    long long sisa() const { return total - totalTerpakai(); }
    double persenTerpakai() const;
    long long totalPerKategori(Kategori k) const;
    const std::vector<Expense>& getPengeluaran() const { return daftarPengeluaran; }

    void tampilkanRingkasan() const;
};
