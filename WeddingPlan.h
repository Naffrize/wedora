#pragma once
#include <optional>
#include <string>
#include <vector>
#include "Vendor.h"
#include "ChecklistTask.h"
#include "TimelineEvent.h"
#include "Budget.h"
#include "TingkatHarga.h"

// Kelas inti: menyatukan info pernikahan, vendor, checklist, timeline, dan budget.
class WeddingPlan {
public:
    enum class HasilPilih { Berhasil, TidakDitemukan, SudahDipilih, BudgetKurang };
    enum class FilterTask { Semua, Selesai, Pending };
    enum class HasilKelolaVendor { Berhasil, TidakDitemukan, SedangDipilih };

private:
    std::string namaPasangan, tanggal, lokasi, konsep;
    int jumlahTamu;
    Budget budget;
    KebijakanTingkat kebijakan;   // batas tingkat harga (dipakai bersama lewat katalog)
    std::vector<Vendor> daftarVendor;
    std::vector<ChecklistTask> daftarTask;
    std::vector<TimelineEvent> daftarEvent;
    int idVendor, idTask, idEvent;

    Vendor* cariVendor(int id);
    ChecklistTask* cariTask(int id);

public:
    WeddingPlan();

    // --- Informasi pernikahan ---
    void setInfo(const std::string& pasangan, const std::string& tanggal,
                 const std::string& lokasi, int jumlahTamu, const std::string& konsep);
    const std::string& getNamaPasangan() const { return namaPasangan; }
    const std::string& getTanggal() const { return tanggal; }
    const std::string& getLokasi() const { return lokasi; }
    const std::string& getKonsep() const { return konsep; }
    int getJumlahTamu() const { return jumlahTamu; }

    // --- Memulihkan data dari database (id asli dipertahankan) ---
    void muatVendor(int id, const std::string& nama, Kategori kategori,
                    long long harga, bool dipilih, const std::string& foto = "",
                    const DetailVendor& detail = DetailVendor(),
                    std::optional<Tingkat> tingkatManual = std::nullopt);
    void muatTask(int id, const std::string& judul, Kategori kategori,
                  const std::string& tenggat, bool selesai);
    void muatEvent(int id, const std::string& judul, const std::string& tanggal,
                   const std::string& label);
    void tandaiVendorDipilih(int id, const std::string& waktuPilih = "");   // pengeluarannya dimuat terpisah lewat Budget

    // --- Vendor ---
    int tambahVendor(const std::string& nama, Kategori kategori, long long harga,
                     std::optional<Tingkat> tingkatManual = std::nullopt);
    HasilKelolaVendor ubahVendor(int id, const std::string& nama, Kategori kategori, long long harga,
                                 std::optional<Tingkat> tingkatManual = std::nullopt);
    HasilKelolaVendor hapusVendor(int id);   // ditolak jika vendor sedang dipilih
    // Foto boleh diganti kapan saja (tidak memengaruhi budget). Mengembalikan false jika id tidak ada.
    bool ubahFotoVendor(int id, const std::string& foto);
    // Lokasi, kontak, deskripsi, dan kisaran harga: tidak memengaruhi budget, boleh diubah kapan saja.
    bool ubahDetailVendor(int id, const DetailVendor& detail);
    // Penimpaan tingkat oleh admin: tidak memengaruhi budget, boleh diubah kapan saja.
    bool ubahTingkatManual(int id, std::optional<Tingkat> tingkat);
    const Vendor* getVendorById(int id) const;
    // Menyalin perubahan katalog dari admin: tambah jika belum ada, perbarui jika sudah ada
    // (status dipilih milik pengguna tetap dipertahankan).
    void sinkronVendor(const Vendor& katalog);
    bool adaVendorDipilih(Kategori kategori) const;
    HasilPilih pilihVendor(int id);
    // Memilih beberapa vendor sekaligus (dipakai Paket Vendor). Semua atau tidak sama sekali:
    // jika satu vendor tidak ditemukan/sudah dipilih, atau totalnya melebihi sisa budget,
    // tidak ada vendor yang dipilih.
    HasilPilih pilihBanyakVendor(const std::vector<int>& daftarId);
    bool batalPilihVendor(int id);
    int jumlahVendorDipilih() const;
    int jumlahVendor() const { return static_cast<int>(daftarVendor.size()); }
    long long totalHargaVendorDipilih() const;
    const std::vector<Vendor>& getVendor() const { return daftarVendor; }

    // --- Checklist ---
    int tambahTask(const std::string& judul, Kategori kategori,
                   const std::string& tenggat, bool selesai = false);
    bool selesaikanTask(int id);
    bool batalSelesaiTask(int id);
    bool hapusTask(int id);
    int jumlahTask() const { return static_cast<int>(daftarTask.size()); }
    int jumlahTaskSelesai() const;
    int jumlahTaskPending() const { return jumlahTask() - jumlahTaskSelesai(); }
    double persenProgress() const;   // task selesai / total task
    // Tugas belum selesai dengan tenggat paling dekat lebih dulu (tanpa tenggat di akhir)
    std::vector<ChecklistTask> tugasMendatang(size_t maks) const;
    const std::vector<ChecklistTask>& getTask() const { return daftarTask; }

    // --- Timeline ---
    int tambahEvent(const std::string& judul, const std::string& tanggal,
                    const std::string& label);
    bool hapusEvent(int id);
    const std::vector<TimelineEvent>& getEvent() const { return daftarEvent; }

    // --- Tingkat harga vendor ---
    KebijakanTingkat& getKebijakan() { return kebijakan; }
    const KebijakanTingkat& getKebijakan() const { return kebijakan; }
    Tingkat tingkatVendor(const Vendor& vendor) const;   // penimpaan admin jika ada, jika tidak otomatis

    // --- Budget ---
    Budget& getBudget() { return budget; }
    const Budget& getBudget() const { return budget; }

    // --- Tampilan konsol (setara halaman di desain) ---
    void tampilkanInfo() const;
    void tampilkanVendor(int filterKategori = -1) const;   // -1 = semua
    void tampilkanChecklist(FilterTask filter = FilterTask::Semua) const;
    void tampilkanTimeline() const;
    void tampilkanDashboard() const;
};
