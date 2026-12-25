#pragma once
#include <ostream>
#include <string>
#include "WeddingPlan.h"
#include "Excel.h"
#include "Wilayah.h"

// Menyusun ringkasan seperti halaman Reports di desain.
class Report {
private:
    const WeddingPlan& plan;
public:
    explicit Report(const WeddingPlan& plan) : plan(plan) {}

    void tulis(std::ostream& keluar) const;   // isi laporan ke stream apa pun (layar atau file)
    void tampilkan() const;                   // tulis(std::cout)

    // File I/O: menyimpan laporan ke file teks (ofstream). false jika file tidak bisa dibuat.
    bool simpanKeFile(const std::string& path) const;
    // Membaca isi file laporan (ifstream, mode biner agar file .xlsx tidak rusak).
    // false jika file tidak ada; file kosong tetap true.
    static bool bacaDariFile(const std::string& path, std::string& isi);

    // Laporan Excel (.xlsx) bertabel: lembar Ringkasan, Vendor Dipilih, Anggaran, Checklist, Timeline.
    // 'katalog' dipakai untuk tingkat harga (batas global); 'wilayah' boleh nullptr (lokasi dikosongkan).
    BukuExcel bukuExcel(const WeddingPlan& katalog, const DaftarWilayah* wilayah,
                        const std::string& hariIni) const;
    bool simpanKeExcel(const std::string& path, const WeddingPlan& katalog,
                       const DaftarWilayah* wilayah, const std::string& hariIni) const;

    // Polymorphism: semua data disimpan sebagai BaseEntity*, lalu tampilkan() yang
    // terpanggil sesuai kelas aslinya (Vendor, ChecklistTask, Expense, TimelineEvent).
    void tampilkanSemuaEntitas() const;
};

// "2027-06-20" -> "20 Juni 2027" (teks lain dikembalikan apa adanya, kosong -> "-")
std::string tanggalIndonesia(const std::string& tanggal);
