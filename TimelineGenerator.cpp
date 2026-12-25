#include "TimelineGenerator.h"
#include <algorithm>
#include "ChecklistOtomatis.h"

namespace {

const int BATAS_SEGERA = 7;   // hari

// Tonggak jadwal yang TIDAK bisa dicek otomatis (kecuali hari H yang selesai setelah lewat).
// Tonggak yang bisa dicek (anggaran & vendor tiap kategori) diambil dari ChecklistOtomatis,
// sehingga checklist dan timeline selalu sama.
struct Tonggak {
    int hariSebelum;
    const char* judul;
    const char* label;
    bool hariPernikahan;
};

const Tonggak JADWAL[] = {
    {30, "Fitting busana akhir",                 "Busana",    false},
    {14, "Konfirmasi akhir dengan semua vendor", "Vendor",    false},
    { 7, "Gladi resik",                          "Persiapan", false},
    { 1, "Persiapan terakhir",                   "Persiapan", false},
    { 0, "Hari pernikahan",                      "Hari H",    true},
};

struct Item {
    std::string tanggal, judul, label, sumber;
    StatusEvent status;
    int prioritas;   // 0 = jadwal, 1 = checklist, supaya urutan pada tanggal yang sama stabil
    int idEvent;     // id asli event manual (agar bisa dihapus); 0 untuk item yang dihitung
    int idTerkait = 0; // id tugas checklist untuk item sumber "checklist"; 0 = tidak ada
};

StatusEvent statusDariTanggal(const std::string& tanggal, const std::string& hariIni,
                              bool selesai, bool bisaDicek) {
    if (selesai) return StatusEvent::Selesai;
    long long selisih = hariDariTanggal(tanggal) - hariDariTanggal(hariIni);
    if (selisih < 0) return bisaDicek ? StatusEvent::Terlambat : StatusEvent::Terlewat;
    if (selisih <= BATAS_SEGERA) return StatusEvent::Segera;
    return StatusEvent::Mendatang;
}

}  // namespace

std::vector<TimelineEvent> TimelineGenerator::bangun(const WeddingPlan& plan,
                                                     const std::string& hariIni) {
    std::vector<Item> item;

    // 1. Jadwal panduan dari tanggal pernikahan (hanya jika tanggalnya sudah diisi)
    if (!plan.getTanggal().empty() && tanggalValid(plan.getTanggal())) {
        // 1a. Langkah alur yang dicek otomatis (sama dengan checklist otomatis)
        for (const auto& t : ChecklistOtomatis::bangun(plan)) {
            if (t.tenggat.empty()) continue;   // mis. "isi detail pernikahan" tidak bertanggal
            item.push_back({t.tenggat, t.judul, t.label, "jadwal",
                            statusDariTanggal(t.tenggat, hariIni, t.selesai, true), 0, 0});
        }
        // 1b. Tonggak lain menjelang hari H
        for (const auto& t : JADWAL) {
            std::string tanggal = tambahHari(plan.getTanggal(), -t.hariSebelum);
            bool selesai = t.hariPernikahan && hariDariTanggal(tanggal) < hariDariTanggal(hariIni);
            item.push_back({tanggal, t.judul, t.label, "jadwal",
                            statusDariTanggal(tanggal, hariIni, selesai, false), 0, 0});
        }
    }

    // 2. Tugas checklist yang punya tenggat
    for (const auto& tugas : plan.getTask()) {
        if (tugas.getTenggat().empty() || !tanggalValid(tugas.getTenggat())) continue;
        item.push_back({tugas.getTenggat(), tugas.getJudul(), kategoriKeString(tugas.getKategori()),
                        "checklist",
                        statusDariTanggal(tugas.getTenggat(), hariIni, tugas.isSelesai(), true), 1, 0,
                        tugas.getId()});
    }

    // 3. Event manual yang tersimpan (jika ada) ikut digabung
    for (const auto& e : plan.getEvent()) {
        if (e.getTanggal().empty() || !tanggalValid(e.getTanggal())) continue;
        item.push_back({e.getTanggal(), e.getJudul(), e.getLabel(), "manual",
                        statusDariTanggal(e.getTanggal(), hariIni, false, false), 2, e.getId()});
    }

    std::stable_sort(item.begin(), item.end(), [](const Item& a, const Item& b) {
        if (a.tanggal != b.tanggal) return a.tanggal < b.tanggal;   // YYYY-MM-DD urut sebagai teks
        return a.prioritas < b.prioritas;
    });

    std::vector<TimelineEvent> hasil;
    int nomor = 1;
    for (const auto& i : item) {
        int id = i.idEvent > 0 ? i.idEvent : nomor;
        ++nomor;
        hasil.emplace_back(id, i.judul, i.tanggal, i.label, i.sumber, i.status, i.idTerkait);
    }
    return hasil;
}
