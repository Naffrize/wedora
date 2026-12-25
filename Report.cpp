#include "Report.h"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>
#include "TimelineGenerator.h"
#include "TingkatHarga.h"
#include "ChecklistOtomatis.h"

void Report::tulis(std::ostream& keluar) const {
    const Budget& b = plan.getBudget();
    // Checklist = tugas otomatis dari alur + tugas manual
    const int tugasSelesai = ChecklistOtomatis::jumlahSelesai(plan);
    const int tugasTotal = ChecklistOtomatis::jumlahTotal(plan);
    const double progres = ChecklistOtomatis::persenProgress(plan);
    keluar << "BUDGET TERPAKAI : " << formatRupiah(b.totalTerpakai()) << "\n"
           << "VENDOR DIPILIH  : " << plan.jumlahVendorDipilih() << " / " << plan.jumlahVendor() << "\n"
           << "TASK SELESAI    : " << tugasSelesai << " / " << tugasTotal << "\n\n"
           << "Budget Summary\n"
           << "  Total Budget   : " << formatRupiah(b.getTotal()) << "\n"
           << "  Total Terpakai : " << formatRupiah(b.totalTerpakai()) << "\n"
           << "  Sisa Budget    : " << formatRupiah(b.sisa()) << "\n"
           << "  Penggunaan     : " << std::fixed << std::setprecision(0)
           << b.persenTerpakai() << "% digunakan\n\n"
           << "Wedding Progress\n"
           << "  Vendor              : " << plan.jumlahVendorDipilih() << " / " << plan.jumlahVendor() << "\n"
           << "  Checklist           : " << tugasSelesai << " / " << tugasTotal << "\n"
           << "  Overall Preparation : " << progres << "%\n\n"
           << "Wedding Plan Status\n  "
           << (progres >= 50 ? "Persiapan berjalan dengan baik" : "Persiapan masih perlu dipercepat")
           << "\n  " << tugasSelesai << " dari " << tugasTotal
           << " tugas telah selesai. Tetap pantau vendor dan anggaranmu\n";
}

void Report::tampilkan() const { tulis(std::cout); }

bool Report::simpanKeFile(const std::string& path) const {
    std::ofstream file(path);
    if (!file) return false;
    file << "LAPORAN WEDORA\n"
         << "Pasangan : " << (plan.getNamaPasangan().empty() ? "-" : plan.getNamaPasangan()) << "\n"
         << "Tanggal  : " << (plan.getTanggal().empty() ? "-" : plan.getTanggal()) << "\n"
         << "Dibuat   : " << tanggalHariIni() << "\n\n";
    tulis(file);
    file << "\nVendor Dipilih\n";
    for (const auto& v : plan.getVendor())
        if (v.isDipilih())
            file << "  - " << v.getNama() << " (" << kategoriKeString(v.getKategori()) << ") "
                 << formatRupiah(v.getHarga()) << "\n";
    return static_cast<bool>(file);
}

bool Report::bacaDariFile(const std::string& path, std::string& isi) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    std::ostringstream buffer;
    buffer << file.rdbuf();
    isi = buffer.str();
    return true;
}

void Report::tampilkanSemuaEntitas() const {
    std::vector<const BaseEntity*> semua;
    for (const auto& v : plan.getVendor()) semua.push_back(&v);
    for (const auto& t : plan.getTask()) semua.push_back(&t);
    for (const auto& e : plan.getBudget().getPengeluaran()) semua.push_back(&e);
    for (const auto& e : plan.getEvent()) semua.push_back(&e);

    if (semua.empty()) { std::cout << "(belum ada data)\n"; return; }
    for (const BaseEntity* entitas : semua) entitas->tampilkan();
}

// ====================================================================== Laporan Excel
namespace {

std::string atauStrip(const std::string& teks) { return teks.empty() ? "-" : teks; }

double rasio(long long bagian, long long total) {
    return total > 0 ? static_cast<double>(bagian) / static_cast<double>(total) : 0.0;
}

std::string labelStatus(StatusEvent s) {
    switch (s) {
        case StatusEvent::Selesai:   return "Selesai";
        case StatusEvent::Terlambat: return "Terlambat";
        case StatusEvent::Segera:    return "Segera";
        case StatusEvent::Mendatang: return "Mendatang";
        case StatusEvent::Terlewat:  return "Terlewat";
    }
    return "";
}

std::string labelSumber(const std::string& sumber) {
    if (sumber == "jadwal") return "Jadwal otomatis";
    if (sumber == "checklist") return "Checklist";
    if (sumber == "manual") return "Event manual";
    return sumber;
}

std::string lokasiVendor(const Vendor& v, const DaftarWilayah* wilayah) {
    if (!wilayah) return "-";
    const DetailVendor& d = v.getDetail();
    std::vector<std::string> bagian;
    if (const Kecamatan* c = wilayah->cariKecamatan(d.kecamatanId)) bagian.push_back("Kec. " + c->nama);
    if (const Kota* k = wilayah->cariKota(d.kotaId)) bagian.push_back(DaftarWilayah::labelKota(*k));
    if (const Provinsi* p = wilayah->cariProvinsi(d.provinsiId)) bagian.push_back(p->nama);
    std::string hasil;
    for (const auto& b : bagian) hasil += (hasil.empty() ? "" : ", ") + b;
    return atauStrip(hasil);
}

SelExcel teks(const std::string& isi, GayaSel gaya = GayaSel::Teks) { return SelExcel::teksSel(isi, gaya); }
SelExcel angka(double nilai, GayaSel gaya = GayaSel::Angka) { return SelExcel::angkaSel(nilai, gaya); }

// Baris "TOTAL" di bawah tabel: label digabung dari kolom 0 sampai 'kolomNilai - 1'
void barisTotal(LembarExcel& lembar, const std::string& label, int kolomNilai, SelExcel nilai,
                int jumlahKolom) {
    std::vector<SelExcel> isi = {teks(label, GayaSel::TotalLabel)};
    for (int i = 1; i < kolomNilai; ++i) isi.push_back(SelExcel::kosong(GayaSel::TotalLabel));
    isi.push_back(nilai);
    for (int i = kolomNilai + 1; i < jumlahKolom; ++i) isi.push_back(SelExcel::kosong(GayaSel::TotalLabel));
    lembar.tambahBaris(isi);
    lembar.gabungKolom(0, kolomNilai - 1);
}

// Satu baris keterangan (mis. "Belum ada data") yang membentang selebar tabel
void barisKeterangan(LembarExcel& lembar, const std::string& isi, int jumlahKolom) {
    std::vector<SelExcel> baris = {teks(isi)};
    for (int i = 1; i < jumlahKolom; ++i) baris.push_back(SelExcel::kosong(GayaSel::Teks));
    lembar.tambahBaris(baris);
    lembar.gabungKolom(0, jumlahKolom - 1);
}

}  // namespace

std::string tanggalIndonesia(const std::string& tanggal) {
    if (tanggal.empty()) return "-";
    if (!tanggalValid(tanggal)) return tanggal;
    static const char* bulan[] = {"Januari", "Februari", "Maret", "April", "Mei", "Juni", "Juli",
                                  "Agustus", "September", "Oktober", "November", "Desember"};
    int tahun = std::stoi(tanggal.substr(0, 4)), nomorBulan = std::stoi(tanggal.substr(5, 2)),
        hari = std::stoi(tanggal.substr(8, 2));
    return std::to_string(hari) + " " + bulan[nomorBulan - 1] + " " + std::to_string(tahun);
}

BukuExcel Report::bukuExcel(const WeddingPlan& katalog, const DaftarWilayah* wilayah,
                            const std::string& hariIni) const {
    using G = GayaSel;
    const Budget& b = plan.getBudget();
    const std::string pasangan = plan.getNamaPasangan().empty() ? "" : " - " + plan.getNamaPasangan();
    const std::string catatan = "Dibuat " + tanggalIndonesia(hariIni) + " dari aplikasi WEDORA (Wedding Organizer)";
    int kategoriTerisi = 0;
    for (int i = 0; i < JUMLAH_KATEGORI; ++i)
        if (plan.adaVendorDipilih(kategoriDariIndeks(i))) ++kategoriTerisi;
    BukuExcel buku;

    // ---------------------------------------------------------------- 1. Ringkasan
    LembarExcel& r = buku.tambahLembar("Ringkasan");
    r.setLebarKolom({30, 36, 14, 14});
    r.tambahJudul("LAPORAN PERSIAPAN PERNIKAHAN" + pasangan, 4);
    r.tambahJudul(catatan, 4, G::Catatan);
    r.barisKosong();
    r.tambahJudul("Informasi Pernikahan", 4, G::Seksi);
    r.tambahHeader({"Data", "Keterangan"});
    r.tambahBaris({teks("Nama Pasangan"), teks(atauStrip(plan.getNamaPasangan()))});
    r.tambahBaris({teks("Tanggal Pernikahan"), teks(tanggalIndonesia(plan.getTanggal()))});
    r.tambahBaris({teks("Lokasi"), teks(atauStrip(plan.getLokasi()))});
    r.tambahBaris({teks("Jumlah Tamu"), teks(std::to_string(plan.getJumlahTamu()) + " orang")});
    r.tambahBaris({teks("Konsep"), teks(atauStrip(plan.getKonsep()))});
    r.barisKosong();
    r.tambahJudul("Ringkasan Anggaran", 4, G::Seksi);
    r.tambahHeader({"Komponen", "Nilai"});
    r.tambahBaris({teks("Total Budget"), angka(static_cast<double>(b.getTotal()), G::Rupiah)});
    r.tambahBaris({teks("Total Terpakai"), angka(static_cast<double>(b.totalTerpakai()), G::Rupiah)});
    r.tambahBaris({teks("Sisa Budget"), angka(static_cast<double>(b.sisa()), G::Rupiah)});
    r.tambahBaris({teks("Penggunaan Budget"), angka(rasio(b.totalTerpakai(), b.getTotal()), G::Persen)});
    r.tambahBaris({teks("Tingkat Anggaran"),
                   teks(b.getTotal() > 0 ? tingkatKeLabel(katalog.getKebijakan().tingkatAnggaran(b.getTotal()), true)
                                         : "Belum diatur")});
    r.barisKosong();
    r.tambahJudul("Progres Persiapan", 4, G::Seksi);
    r.tambahHeader({"Komponen", "Selesai", "Total", "Persentase"});
    r.tambahBaris({teks("Kategori vendor terisi"), angka(kategoriTerisi), angka(JUMLAH_KATEGORI),
                   angka(rasio(kategoriTerisi, JUMLAH_KATEGORI), G::Persen)});
    const int tugasSelesai = ChecklistOtomatis::jumlahSelesai(plan);
    const int tugasTotal = ChecklistOtomatis::jumlahTotal(plan);
    r.tambahBaris({teks("Tugas checklist selesai"), angka(tugasSelesai), angka(tugasTotal),
                   angka(rasio(tugasSelesai, tugasTotal), G::Persen)});
    r.barisKosong();
    r.tambahBaris({teks("Status", G::Label),
                   teks(ChecklistOtomatis::persenProgress(plan) >= 50 ? "Persiapan berjalan dengan baik"
                                                                     : "Persiapan masih perlu dipercepat",
                        G::Biasa)});

    // ---------------------------------------------------------------- 2. Vendor Dipilih
    LembarExcel& v = buku.tambahLembar("Vendor Dipilih");
    v.setLebarKolom({6, 16, 32, 12, 56, 17, 21, 18});
    v.tambahJudul("VENDOR DIPILIH" + pasangan, 8);
    v.tambahJudul(catatan, 8, G::Catatan);
    v.barisKosong();
    v.tambahHeader({"No", "Kategori", "Nama Vendor", "Tingkat", "Lokasi", "Telepon", "Waktu Dipilih", "Harga"});
    std::vector<const Vendor*> dipilih;
    for (const auto& x : plan.getVendor()) if (x.isDipilih()) dipilih.push_back(&x);
    std::stable_sort(dipilih.begin(), dipilih.end(), [](const Vendor* a, const Vendor* c) {
        return static_cast<int>(a->getKategori()) < static_cast<int>(c->getKategori());
    });
    int no = 0;
    for (const Vendor* x : dipilih)
        v.tambahBaris({angka(++no, G::TeksTengah), teks(kategoriKeString(x->getKategori())), teks(x->getNama()),
                       teks(tingkatKeLabel(katalog.tingkatVendor(*x)), G::TeksTengah),
                       teks(lokasiVendor(*x, wilayah)), teks(atauStrip(x->getDetail().telepon)),
                       teks(atauStrip(x->getWaktuPilih()), G::TeksTengah),
                       angka(static_cast<double>(x->getHarga()), G::Rupiah)});
    if (dipilih.empty()) barisKeterangan(v, "Belum ada vendor yang dipilih.", 8);
    barisTotal(v, "TOTAL HARGA VENDOR", 7, angka(static_cast<double>(plan.totalHargaVendorDipilih()), G::TotalRupiah), 8);

    // ---------------------------------------------------------------- 3. Anggaran
    LembarExcel& a = buku.tambahLembar("Anggaran");
    a.setLebarKolom({6, 34, 18, 18, 18});
    a.tambahJudul("RINCIAN ANGGARAN" + pasangan, 5);
    a.tambahJudul(catatan, 5, G::Catatan);
    a.barisKosong();
    a.tambahJudul("Pengeluaran per Kategori", 5, G::Seksi);
    a.tambahHeader({"No", "Kategori", "Terpakai", "% dari Budget"});
    no = 0;
    for (int i = 0; i < JUMLAH_KATEGORI; ++i) {
        Kategori k = kategoriDariIndeks(i);
        long long jumlah = b.totalPerKategori(k);
        if (jumlah <= 0) continue;
        a.tambahBaris({angka(++no, G::TeksTengah), teks(kategoriKeString(k)),
                       angka(static_cast<double>(jumlah), G::Rupiah), angka(rasio(jumlah, b.getTotal()), G::Persen)});
    }
    if (no == 0) barisKeterangan(a, "Belum ada pengeluaran tercatat.", 4);
    a.tambahBaris({teks("TOTAL TERPAKAI", G::TotalLabel), SelExcel::kosong(G::TotalLabel),
                   angka(static_cast<double>(b.totalTerpakai()), G::TotalRupiah),
                   angka(rasio(b.totalTerpakai(), b.getTotal()), G::TotalPersen)});
    a.gabungKolom(0, 1);
    a.barisKosong();
    a.tambahJudul("Daftar Pengeluaran", 5, G::Seksi);
    a.tambahHeader({"No", "Keterangan", "Kategori", "Sumber", "Jumlah"});
    no = 0;
    for (const auto& e : b.getPengeluaran())
        a.tambahBaris({angka(++no, G::TeksTengah), teks(e.getDeskripsi()), teks(kategoriKeString(e.getKategori())),
                       teks(e.getVendorId() > 0 ? "Vendor dipilih" : "Manual", G::TeksTengah),
                       angka(static_cast<double>(e.getJumlah()), G::Rupiah)});
    if (no == 0) barisKeterangan(a, "Belum ada pengeluaran.", 5);
    barisTotal(a, "TOTAL TERPAKAI", 4, angka(static_cast<double>(b.totalTerpakai()), G::TotalRupiah), 5);
    barisTotal(a, "TOTAL BUDGET", 4, angka(static_cast<double>(b.getTotal()), G::TotalRupiah), 5);
    barisTotal(a, "SISA BUDGET", 4, angka(static_cast<double>(b.sisa()), G::TotalRupiah), 5);

    // ---------------------------------------------------------------- 4. Checklist
    LembarExcel& c = buku.tambahLembar("Checklist");
    c.setLebarKolom({6, 46, 16, 20, 18, 14});
    c.tambahJudul("CHECKLIST PERSIAPAN" + pasangan, 6);
    c.tambahJudul(catatan, 6, G::Catatan);
    c.barisKosong();
    c.tambahHeader({"No", "Tugas", "Kategori", "Tenggat", "Sumber", "Status"});
    no = 0;
    for (const auto& t : ChecklistOtomatis::bangun(plan))
        c.tambahBaris({angka(++no, G::TeksTengah), teks(t.judul), teks(t.label),
                       teks(tanggalIndonesia(t.tenggat), G::TeksTengah), teks("Otomatis (alur)", G::TeksTengah),
                       teks(t.selesai ? "Selesai" : "Belum", G::TeksTengah)});
    for (const auto& t : plan.getTask())
        c.tambahBaris({angka(++no, G::TeksTengah), teks(t.getJudul()), teks(kategoriKeString(t.getKategori())),
                       teks(tanggalIndonesia(t.getTenggat()), G::TeksTengah), teks("Tugas tambahan", G::TeksTengah),
                       teks(t.isSelesai() ? "Selesai" : "Belum", G::TeksTengah)});
    barisTotal(c, "TUGAS SELESAI", 5,
               teks(std::to_string(tugasSelesai) + " dari " + std::to_string(tugasTotal), G::TotalLabel), 6);

    // ---------------------------------------------------------------- 5. Timeline
    LembarExcel& t = buku.tambahLembar("Timeline");
    t.setLebarKolom({6, 20, 42, 16, 18, 14});
    t.tambahJudul("TIMELINE PERSIAPAN" + pasangan, 6);
    t.tambahJudul(catatan, 6, G::Catatan);
    t.barisKosong();
    t.tambahHeader({"No", "Tanggal", "Kegiatan", "Label", "Sumber", "Status"});
    no = 0;
    for (const auto& e : TimelineGenerator::bangun(plan, hariIni))
        t.tambahBaris({angka(++no, G::TeksTengah), teks(tanggalIndonesia(e.getTanggal()), G::TeksTengah),
                       teks(e.getJudul()), teks(atauStrip(e.getLabel())), teks(labelSumber(e.getSumber())),
                       teks(labelStatus(e.getStatus()), G::TeksTengah)});
    if (no == 0) barisKeterangan(t, "Belum ada item. Isi tanggal pernikahan di Wedding Plan.", 6);
    return buku;
}

bool Report::simpanKeExcel(const std::string& path, const WeddingPlan& katalog,
                           const DaftarWilayah* wilayah, const std::string& hariIni) const {
    return bukuExcel(katalog, wilayah, hariIni).simpanKeFile(path);
}
