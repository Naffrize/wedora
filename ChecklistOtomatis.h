#pragma once
#include <string>
#include <vector>
#include "WeddingPlan.h"

// Satu tugas checklist yang dibuat otomatis dari alur perencanaan.
struct TugasOtomatis {
    std::string kode;      // "detail", "anggaran", "vendor-Venue", ...
    std::string judul;
    std::string label;     // "Wedding Plan", "Perencanaan", atau nama kategori vendor
    std::string halaman;   // halaman yang menyelesaikannya: "plan", "budget", atau "vendors"
    Kategori kategori;
    int hariSebelum;       // tenggat = hari H dikurangi sekian hari; < 0 = tanpa tenggat
    std::string tenggat;   // "YYYY-MM-DD"; kosong jika tanggal pernikahan belum diisi / tanpa tenggat
    bool selesai;
};

// Checklist otomatis: langkah alur (detail pernikahan, anggaran, vendor tiap kategori) yang
// TERCENTANG SENDIRI saat datanya sudah ada. Tidak disimpan di database; selalu dihitung ulang
// dari wedding plan terbaru, sama seperti timeline. Tugas manual pengguna tetap terpisah.
class ChecklistOtomatis {
public:
    static std::vector<TugasOtomatis> bangun(const WeddingPlan& plan);

    // Gabungan tugas otomatis + tugas manual (dipakai dashboard, laporan, dan halaman Checklist)
    static int jumlahTotal(const WeddingPlan& plan);
    static int jumlahSelesai(const WeddingPlan& plan);
    static double persenProgress(const WeddingPlan& plan);
};
