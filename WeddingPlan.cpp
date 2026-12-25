#include "WeddingPlan.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <set>

WeddingPlan::WeddingPlan()
    : jumlahTamu(0), budget(0), idVendor(1), idTask(1), idEvent(1) {}

Vendor* WeddingPlan::cariVendor(int id) {
    for (auto& v : daftarVendor) if (v.getId() == id) return &v;
    return nullptr;
}

ChecklistTask* WeddingPlan::cariTask(int id) {
    for (auto& t : daftarTask) if (t.getId() == id) return &t;
    return nullptr;
}

void WeddingPlan::setInfo(const std::string& pasangan, const std::string& tgl,
                          const std::string& lok, int tamu, const std::string& kons) {
    namaPasangan = pasangan; tanggal = tgl; lokasi = lok;
    jumlahTamu = tamu; konsep = kons;
}

// ---------- Pemulihan dari database ----------
void WeddingPlan::muatVendor(int id, const std::string& nama, Kategori kategori,
                             long long harga, bool dipilih, const std::string& foto,
                             const DetailVendor& detail, std::optional<Tingkat> tingkatManual) {
    daftarVendor.emplace_back(id, nama, kategori, harga, foto);
    daftarVendor.back().setDetail(detail);
    daftarVendor.back().setTingkatManual(tingkatManual);
    if (dipilih) daftarVendor.back().pilih();
    if (id >= idVendor) idVendor = id + 1;
}

void WeddingPlan::muatTask(int id, const std::string& judul, Kategori kategori,
                           const std::string& tenggat, bool selesai) {
    daftarTask.emplace_back(id, judul, kategori, tenggat, selesai);
    if (id >= idTask) idTask = id + 1;
}

void WeddingPlan::muatEvent(int id, const std::string& judul, const std::string& tanggal,
                            const std::string& label) {
    daftarEvent.emplace_back(id, judul, tanggal, label);
    if (id >= idEvent) idEvent = id + 1;
}

void WeddingPlan::tandaiVendorDipilih(int id, const std::string& waktuPilih) {
    if (Vendor* v = cariVendor(id)) { v->pilih(); v->setWaktuPilih(waktuPilih); }
}

// ---------- Vendor ----------
int WeddingPlan::tambahVendor(const std::string& nama, Kategori kategori, long long harga,
                             std::optional<Tingkat> tingkatManual) {
    daftarVendor.emplace_back(idVendor, nama, kategori, harga);
    daftarVendor.back().setTingkatManual(tingkatManual);
    return idVendor++;
}

// Memilih vendor otomatis mencatat pengeluaran di Budget.
WeddingPlan::HasilPilih WeddingPlan::pilihVendor(int id) {
    Vendor* v = cariVendor(id);
    if (!v) return HasilPilih::TidakDitemukan;
    if (v->isDipilih()) return HasilPilih::SudahDipilih;
    if (!budget.tambahPengeluaran(v->getNama(), v->getKategori(), v->getHarga(), v->getId()))
        return HasilPilih::BudgetKurang;
    v->pilih();
    v->setWaktuPilih(waktuSekarang());
    return HasilPilih::Berhasil;
}

WeddingPlan::HasilPilih WeddingPlan::pilihBanyakVendor(const std::vector<int>& daftarId) {
    if (daftarId.empty()) return HasilPilih::TidakDitemukan;
    // Periksa semuanya dulu, baru pilih (supaya tidak ada yang terpilih separuh)
    std::set<int> sudahDicek;
    long long total = 0;
    for (int id : daftarId) {
        const Vendor* v = getVendorById(id);
        if (!v) return HasilPilih::TidakDitemukan;
        if (v->isDipilih() || !sudahDicek.insert(id).second) return HasilPilih::SudahDipilih;
        total += v->getHarga();
    }
    if (total > budget.sisa()) return HasilPilih::BudgetKurang;
    for (int id : daftarId) pilihVendor(id);   // pasti berhasil: sudah dicek di atas
    return HasilPilih::Berhasil;
}

// Membatalkan vendor otomatis menghapus pengeluarannya dari Budget.
bool WeddingPlan::batalPilihVendor(int id) {
    Vendor* v = cariVendor(id);
    if (!v || !v->isDipilih()) return false;
    v->batalPilih();
    v->setWaktuPilih("");
    budget.hapusPengeluaranVendor(id);
    return true;
}

WeddingPlan::HasilKelolaVendor WeddingPlan::ubahVendor(int id, const std::string& nama,
                                                       Kategori kategori, long long harga,
                                                       std::optional<Tingkat> tingkatManual) {
    Vendor* v = cariVendor(id);
    if (!v) return HasilKelolaVendor::TidakDitemukan;
    if (v->isDipilih()) return HasilKelolaVendor::SedangDipilih;   // pengeluarannya sudah tercatat
    v->ubahData(nama, kategori, harga);
    v->setTingkatManual(tingkatManual);
    return HasilKelolaVendor::Berhasil;
}

WeddingPlan::HasilKelolaVendor WeddingPlan::hapusVendor(int id) {
    for (auto it = daftarVendor.begin(); it != daftarVendor.end(); ++it) {
        if (it->getId() != id) continue;
        if (it->isDipilih()) return HasilKelolaVendor::SedangDipilih;
        daftarVendor.erase(it);
        return HasilKelolaVendor::Berhasil;
    }
    return HasilKelolaVendor::TidakDitemukan;
}

bool WeddingPlan::ubahFotoVendor(int id, const std::string& foto) {
    Vendor* v = cariVendor(id);
    if (!v) return false;
    v->setFoto(foto);
    return true;
}

bool WeddingPlan::ubahDetailVendor(int id, const DetailVendor& detail) {
    Vendor* v = cariVendor(id);
    if (!v) return false;
    v->setDetail(detail);
    return true;
}

bool WeddingPlan::ubahTingkatManual(int id, std::optional<Tingkat> tingkat) {
    Vendor* v = cariVendor(id);
    if (!v) return false;
    v->setTingkatManual(tingkat);
    return true;
}

const Vendor* WeddingPlan::getVendorById(int id) const {
    for (const auto& v : daftarVendor) if (v.getId() == id) return &v;
    return nullptr;
}

void WeddingPlan::sinkronVendor(const Vendor& katalog) {
    if (Vendor* v = cariVendor(katalog.getId())) {
        v->ubahData(katalog.getNama(), katalog.getKategori(), katalog.getHarga());
        v->setFoto(katalog.getFoto());
        v->setDetail(katalog.getDetail());
        v->setTingkatManual(katalog.getTingkatManual());
        return;
    }
    muatVendor(katalog.getId(), katalog.getNama(), katalog.getKategori(), katalog.getHarga(),
               false, katalog.getFoto(), katalog.getDetail(), katalog.getTingkatManual());
}

Tingkat WeddingPlan::tingkatVendor(const Vendor& vendor) const {
    if (vendor.getTingkatManual()) return *vendor.getTingkatManual();
    return kebijakan.tentukan(vendor.getKategori(), vendor.getHarga());
}

bool WeddingPlan::adaVendorDipilih(Kategori kategori) const {
    for (const auto& v : daftarVendor)
        if (v.isDipilih() && v.getKategori() == kategori) return true;
    return false;
}

int WeddingPlan::jumlahVendorDipilih() const {
    int n = 0;
    for (const auto& v : daftarVendor) if (v.isDipilih()) ++n;
    return n;
}

long long WeddingPlan::totalHargaVendorDipilih() const {
    long long total = 0;
    for (const auto& v : daftarVendor) if (v.isDipilih()) total += v.getHarga();
    return total;
}

// ---------- Checklist ----------
int WeddingPlan::tambahTask(const std::string& judul, Kategori kategori,
                            const std::string& tenggat, bool selesai) {
    daftarTask.emplace_back(idTask, judul, kategori, tenggat, selesai);
    return idTask++;
}

bool WeddingPlan::selesaikanTask(int id) {
    ChecklistTask* t = cariTask(id);
    if (!t || t->isSelesai()) return false;
    t->tandaiSelesai();
    return true;
}

bool WeddingPlan::batalSelesaiTask(int id) {
    ChecklistTask* t = cariTask(id);
    if (!t || !t->isSelesai()) return false;
    t->tandaiBelum();
    return true;
}

bool WeddingPlan::hapusTask(int id) {
    for (auto it = daftarTask.begin(); it != daftarTask.end(); ++it) {
        if (it->getId() != id) continue;
        daftarTask.erase(it);
        return true;
    }
    return false;
}

int WeddingPlan::jumlahTaskSelesai() const {
    int n = 0;
    for (const auto& t : daftarTask) if (t.isSelesai()) ++n;
    return n;
}

double WeddingPlan::persenProgress() const {
    return daftarTask.empty() ? 0.0 : jumlahTaskSelesai() * 100.0 / daftarTask.size();
}

std::vector<ChecklistTask> WeddingPlan::tugasMendatang(size_t maks) const {
    std::vector<ChecklistTask> hasil;
    for (const auto& t : daftarTask) if (!t.isSelesai()) hasil.push_back(t);
    // Tenggat berformat YYYY-MM-DD sehingga bisa dibandingkan sebagai teks
    std::stable_sort(hasil.begin(), hasil.end(), [](const ChecklistTask& a, const ChecklistTask& b) {
        if (a.getTenggat().empty() != b.getTenggat().empty()) return b.getTenggat().empty();
        return a.getTenggat() < b.getTenggat();
    });
    if (hasil.size() > maks) hasil.erase(hasil.begin() + static_cast<long>(maks), hasil.end());
    return hasil;
}

// ---------- Timeline ----------
int WeddingPlan::tambahEvent(const std::string& judul, const std::string& tgl,
                             const std::string& label) {
    daftarEvent.emplace_back(idEvent, judul, tgl, label);
    return idEvent++;
}

bool WeddingPlan::hapusEvent(int id) {
    for (auto it = daftarEvent.begin(); it != daftarEvent.end(); ++it) {
        if (it->getId() != id) continue;
        daftarEvent.erase(it);
        return true;
    }
    return false;
}

// ---------- Tampilan ----------
void WeddingPlan::tampilkanInfo() const {
    std::cout << "Nama Pasangan    : " << (namaPasangan.empty() ? "-" : namaPasangan) << "\n"
              << "Tanggal          : " << (tanggal.empty() ? "-" : tanggal) << "\n"
              << "Lokasi           : " << (lokasi.empty() ? "-" : lokasi) << "\n"
              << "Jumlah Tamu      : " << jumlahTamu << " orang\n"
              << "Konsep           : " << (konsep.empty() ? "-" : konsep) << "\n\n"
              << "Selected Vendors:\n";
    for (const auto& v : daftarVendor) if (v.isDipilih()) { std::cout << "  "; v.tampilkan(); }
    std::cout << "Total Selected Vendors: " << formatRupiah(totalHargaVendorDipilih()) << "\n";
}

void WeddingPlan::tampilkanVendor(int filterKategori) const {
    bool ada = false;
    for (const auto& v : daftarVendor) {
        if (filterKategori >= 0 && v.getKategori() != kategoriDariIndeks(filterKategori)) continue;
        v.tampilkan(); ada = true;
    }
    if (!ada) std::cout << "(belum ada vendor)\n";
}

void WeddingPlan::tampilkanChecklist(FilterTask filter) const {
    std::cout << "Total: " << jumlahTask() << " | Selesai: " << jumlahTaskSelesai()
              << " | Sisa: " << jumlahTaskPending() << "\n";
    bool ada = false;
    for (const auto& t : daftarTask) {
        if (filter == FilterTask::Selesai && !t.isSelesai()) continue;
        if (filter == FilterTask::Pending && t.isSelesai()) continue;
        t.tampilkan(); ada = true;
    }
    if (!ada) std::cout << "(tidak ada tugas)\n";
}

void WeddingPlan::tampilkanTimeline() const {
    if (daftarEvent.empty()) { std::cout << "(belum ada event)\n"; return; }
    for (const auto& e : daftarEvent) e.tampilkan();
}

void WeddingPlan::tampilkanDashboard() const {
    std::cout << "TOTAL BUDGET : " << formatRupiah(budget.getTotal()) << "\n"
              << "VENDOR       : " << jumlahVendorDipilih() << "/" << jumlahVendor() << "\n"
              << "CHECKLIST    : " << jumlahTaskSelesai() << "/" << jumlahTask() << "\n"
              << "PROGRESS     : " << std::fixed << std::setprecision(0)
              << persenProgress() << "%\n\nUpcoming Tasks:\n";
    auto mendatang = tugasMendatang(3);
    for (const auto& t : mendatang)
        std::cout << "  - " << t.getJudul() << " ("
                  << (t.getTenggat().empty() ? "tanpa tenggat" : t.getTenggat()) << ")\n";
    if (mendatang.empty()) std::cout << "  (semua tugas selesai)\n";
}
