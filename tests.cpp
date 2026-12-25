// Pengujian sederhana (tanpa library) untuk class inti WEDORA.
// Build & jalankan: make test
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include "User.h"
#include "WeddingPlan.h"
#include "Report.h"
#include "TimelineGenerator.h"
#include "TingkatHarga.h"
#include "PaketVendor.h"
#include "ChecklistOtomatis.h"
#include "Excel.h"
#include "Wilayah.h"

namespace {

int lulus = 0, gagal = 0;

void cek(bool kondisi, const std::string& skenario) {
    std::cout << (kondisi ? "[LULUS] " : "[GAGAL] ") << skenario << "\n";
    (kondisi ? lulus : gagal)++;
}

const TimelineEvent* cariJudul(const std::vector<TimelineEvent>& daftar, const std::string& judul) {
    for (const auto& e : daftar) if (e.getJudul() == judul) return &e;
    return nullptr;
}

void ujiRegister() {
    using H = AuthManager::HasilRegister;
    cek(AuthManager::validasi("", "a@b.id", "rahasia1", "rahasia1") == H::DataKosong,
        "Register dengan nama kosong ditolak");
    cek(AuthManager::validasi("Ani", "bukan-email", "rahasia1", "rahasia1") == H::EmailTidakValid,
        "Register dengan email tidak valid ditolak");
    cek(AuthManager::validasi("Ani", "ani.wedora@id", "rahasia1", "rahasia1") == H::EmailTidakValid &&
        AuthManager::validasi("Ani", "ani@@wedora.id", "rahasia1", "rahasia1") == H::EmailTidakValid,
        "Register dengan email tanpa domain yang benar ditolak");
    cek(AuthManager::validasi("   ", "ani@wedora.id", "rahasia1", "rahasia1") == H::DataKosong,
        "Register dengan nama berisi spasi saja ditolak");
    cek(AuthManager::validasi("Ani", "ani@wedora.id", "rahasia1", "beda") == H::PasswordTidakSama,
        "Register dengan konfirmasi password berbeda ditolak");

    AuthManager auth;
    cek(auth.daftar("Ani", "ani@wedora.id", "rahasia1", "rahasia1") == H::Berhasil,
        "Register dengan data valid berhasil");
    cek(auth.daftar("Ani 2", "ani@wedora.id", "rahasia1", "rahasia1") == H::EmailSudahTerdaftar,
        "Register dengan email yang sama ditolak");
    cek(auth.masuk("ani@wedora.id", "rahasia1") != nullptr, "Login dengan password benar berhasil");
    cek(auth.masuk("ani@wedora.id", "salah") == nullptr, "Login dengan password salah ditolak");
    cek(AuthManager::validasi("Ani", "ani@wedora.id", "123", "123") == H::PasswordTerlaluPendek,
        "Register dengan password terlalu pendek / tanpa huruf+angka ditolak");
    cek(AuthManager::validasi("Ani", "ani@wedora.id", "tanpaangka", "tanpaangka") == H::PasswordTerlaluPendek,
        "Register dengan password tanpa angka ditolak");

    using P = AuthManager::HasilUbahPassword;
    int idAni = auth.masuk("ani@wedora.id", "rahasia1")->getId();
    cek(auth.ubahPassword(idAni, "salah", "barubaru1") == P::PasswordLamaSalah,
        "Ubah password dengan password lama salah ditolak");
    cek(auth.ubahPassword(idAni, "rahasia1", "barubaru1") == P::Berhasil &&
        auth.masuk("ani@wedora.id", "barubaru1") != nullptr, "Ubah password lalu login dengan password baru");
    cek(auth.ubahNama(idAni, "Ani Lestari") && !auth.ubahNama(idAni, ""), "Ubah nama (nama kosong ditolak)");
}

void ujiDataPerPengguna() {
    WeddingPlan katalog;
    int venue = katalog.tambahVendor("Elegant Garden Venue", Kategori::Venue, 10000000);

    WeddingPlan milikAni, milikBudi;
    for (const auto& v : katalog.getVendor()) { milikAni.sinkronVendor(v); milikBudi.sinkronVendor(v); }
    milikAni.getBudget().setTotal(50000000);
    milikAni.pilihVendor(venue);
    milikAni.tambahTask("Fitting baju", Kategori::BridalAttire, "");
    cek(milikAni.jumlahVendorDipilih() == 1 && milikBudi.jumlahVendorDipilih() == 0 &&
        milikBudi.jumlahTask() == 0, "Pilihan vendor & checklist satu pengguna tidak tampil di pengguna lain");

    katalog.ubahFotoVendor(venue, "uploads/vendor-1.png");
    milikAni.sinkronVendor(*katalog.getVendorById(venue));
    const Vendor* v = milikAni.getVendorById(venue);
    cek(v->getFoto() == "uploads/vendor-1.png" && v->isDipilih(),
        "Perubahan katalog oleh admin tersalin tanpa menghapus status dipilih");
}

void ujiVendorDanBudget() {
    WeddingPlan plan;
    plan.getBudget().setTotal(20000000);
    int venue = plan.tambahVendor("Elegant Garden Venue", Kategori::Venue, 10000000);
    int mahal = plan.tambahVendor("Grand Ballroom", Kategori::Venue, 50000000);
    cek(plan.jumlahVendor() == 2, "Tambah vendor valid tersimpan");

    cek(plan.pilihVendor(venue) == WeddingPlan::HasilPilih::Berhasil, "Pilih vendor dalam budget berhasil");
    cek(plan.getBudget().totalTerpakai() == 10000000, "Memilih vendor mencatat pengeluaran di budget");
    cek(plan.pilihVendor(mahal) == WeddingPlan::HasilPilih::BudgetKurang,
        "Pilih vendor melebihi sisa budget ditolak");
    cek(plan.pilihVendor(999) == WeddingPlan::HasilPilih::TidakDitemukan, "Pilih vendor yang tidak ada ditolak");
    cek(plan.hapusVendor(venue) == WeddingPlan::HasilKelolaVendor::SedangDipilih,
        "Vendor yang sedang dipilih tidak boleh dihapus");

    cek(plan.batalPilihVendor(venue) && plan.getBudget().totalTerpakai() == 0,
        "Batal pilih vendor menghapus pengeluarannya");
    cek(!plan.getBudget().setTotal(-1), "Total budget negatif tidak diterima");

    cek(plan.ubahFotoVendor(venue, "uploads/vendor-1.jpg") &&
        plan.getVendorById(venue)->getFoto() == "uploads/vendor-1.jpg",
        "Admin mengubah foto vendor");
    cek(!plan.ubahFotoVendor(999, "x.jpg"), "Ubah foto vendor yang tidak ada ditolak");
}

void ujiChecklist() {
    WeddingPlan plan;
    int id = plan.tambahTask("Confirm MUA", Kategori::MUA, "2027-01-10");
    cek(plan.selesaikanTask(id) && plan.jumlahTaskSelesai() == 1, "Tandai tugas selesai");
    cek(!plan.selesaikanTask(id), "Tugas yang sudah selesai tidak bisa diselesaikan lagi");
    cek(plan.batalSelesaiTask(id) && plan.jumlahTaskSelesai() == 0, "Uncheck tugas (batal selesai)");
    cek(plan.persenProgress() == 0.0, "Progress kembali 0% setelah uncheck");
    cek(plan.hapusTask(id) && plan.jumlahTask() == 0 && !plan.hapusTask(id), "Hapus tugas checklist");

    plan.tambahTask("Kirim undangan", Kategori::Invitation, "2027-05-05");
    plan.tambahTask("Tanpa tenggat", Kategori::WO, "");
    int sudah = plan.tambahTask("Sudah beres", Kategori::MUA, "2026-12-01");
    plan.selesaikanTask(sudah);
    plan.tambahTask("Survey lokasi", Kategori::Venue, "2027-01-10");
    auto mendatang = plan.tugasMendatang(3);
    cek(mendatang.size() == 3 && mendatang[0].getJudul() == "Survey lokasi" &&
        mendatang[1].getJudul() == "Kirim undangan" && mendatang[2].getJudul() == "Tanpa tenggat",
        "Upcoming tasks urut tenggat terdekat, tugas selesai tidak ikut");
}

void ujiPengeluaranManual() {
    WeddingPlan plan;
    Budget& b = plan.getBudget();
    b.setTotal(10000000);
    int id = b.tambahPengeluaran("DP souvenir", Kategori::WO, 2000000);
    cek(id > 0 && b.sisa() == 8000000, "Tambah pengeluaran manual mengurangi sisa budget");
    cek(b.tambahPengeluaran("Terlalu mahal", Kategori::WO, 9000000) == 0, "Pengeluaran melebihi sisa budget ditolak");
    cek(b.tambahPengeluaran("Nol", Kategori::WO, 0) == 0, "Pengeluaran Rp0 ditolak");

    int venue = plan.tambahVendor("Venue", Kategori::Venue, 3000000);
    plan.pilihVendor(venue);
    int idVendor = b.getPengeluaran().back().getId();
    cek(b.hapusPengeluaran(idVendor) == Budget::HasilHapus::DariVendor,
        "Pengeluaran dari vendor tidak bisa dihapus langsung");
    cek(b.hapusPengeluaran(id) == Budget::HasilHapus::Berhasil && b.totalTerpakai() == 3000000,
        "Hapus pengeluaran manual");
}

void ujiTimeline() {
    WeddingPlan plan;
    const std::string hariIni = "2026-11-12";
    plan.tambahVendor("Elegant Garden Venue", Kategori::Venue, 10000000);
    plan.getBudget().setTotal(50000000);

    cek(TimelineGenerator::bangun(plan, hariIni).empty(), "Timeline kosong jika tanggal & tugas belum ada");

    plan.setInfo("Sarira & Leya", "2027-06-20", "Samarinda", 300, "Elegant");
    auto timeline = TimelineGenerator::bangun(plan, hariIni);
    cek(cariJudul(timeline, "Hari pernikahan") != nullptr, "Isi tanggal pernikahan -> jadwal otomatis muncul");
    cek(cariJudul(timeline, "Pilih wedding organizer") != nullptr, "Jadwal otomatis memuat langkah memilih WO");

    const TimelineEvent* venue = cariJudul(timeline, "Pesan venue");
    cek(venue && venue->getStatus() == StatusEvent::Mendatang, "Jadwal 'Pesan venue' awalnya mendatang");
    plan.pilihVendor(1);
    venue = cariJudul(TimelineGenerator::bangun(plan, hariIni), "Pesan venue");
    cek(venue && venue->getStatus() == StatusEvent::Selesai, "Pilih vendor venue -> jadwal otomatis selesai");

    int idTugas = plan.tambahTask("Book photographer", Kategori::Documentation, "2027-01-05");
    plan.selesaikanTask(idTugas);
    const TimelineEvent* tugas = cariJudul(TimelineGenerator::bangun(plan, hariIni), "Book photographer");
    cek(tugas && tugas->getStatus() == StatusEvent::Selesai, "Centang tugas checklist -> timeline ikut selesai");

    int idEvent = plan.tambahEvent("Lamaran", "2027-01-15", "Keluarga");
    const TimelineEvent* manual = cariJudul(TimelineGenerator::bangun(plan, hariIni), "Lamaran");
    cek(manual && manual->getId() == idEvent, "Tambah event manual muncul dengan id aslinya");
    cek(plan.hapusEvent(idEvent) && !cariJudul(TimelineGenerator::bangun(plan, hariIni), "Lamaran"),
        "Hapus event manual");
}

void ujiFile() {
    std::string isi;
    cek(!Report::bacaDariFile("file_yang_tidak_ada.txt", isi), "Baca file yang tidak ada -> false, tidak crash");

    const char* kosong = "uji_file_kosong.txt";
    { std::ofstream f(kosong); }
    cek(Report::bacaDariFile(kosong, isi) && isi.empty(), "Baca file kosong -> program tidak crash");
    std::remove(kosong);

    WeddingPlan plan;
    plan.getBudget().setTotal(50000000);
    const char* laporan = "uji_laporan.txt";
    cek(Report(plan).simpanKeFile(laporan), "Simpan laporan ke file");
    cek(Report::bacaDariFile(laporan, isi) && isi.find("LAPORAN WEDORA") != std::string::npos,
        "Baca kembali laporan dari file");
    std::remove(laporan);
}

void ujiLokasiVendor() {
    DaftarWilayah w;
    w.muatProvinsi(1, "Kalimantan Timur");
    w.muatProvinsi(2, "DKI Jakarta");
    w.muatKota(10, 1, "Samarinda", "Kota");
    w.muatKota(11, 1, "Kutai Kartanegara", "Kabupaten");
    w.muatKecamatan(100, 10, "Samarinda Ulu");
    cek(w.cariKota(10) && w.cariKota(10)->provinsiId == 1 && !w.cariKota(999), "Cari kota berdasarkan id");
    cek(DaftarWilayah::labelKota(*w.cariKota(10)) == "Kota Samarinda" &&
        DaftarWilayah::labelKota(*w.cariKota(11)) == "Kab. Kutai Kartanegara",
        "Label kota dan kabupaten");
    cek(w.adaKota(1, "samarinda", "Kota") && !w.adaKota(1, "Samarinda", "Kabupaten") && !w.adaKota(2, "Samarinda", "Kota"),
        "Kota duplikat dikenali (tanpa beda huruf besar), tapi beda tipe/provinsi boleh");
    cek(w.adaKecamatan(10, "SAMARINDA ULU") && !w.adaKecamatan(11, "Samarinda Ulu"),
        "Kecamatan duplikat hanya dalam satu kota");
    int idBaru = w.tambahKota(1, "Bontang", "Kota");
    cek(idBaru == 12 && w.cariKota(12)->nama == "Bontang", "Kota baru mendapat id berikutnya");

    WeddingPlan katalog;
    int venue = katalog.tambahVendor("Elegant Garden Venue", Kategori::Venue, 10000000);
    DetailVendor d;
    d.provinsiId = 1; d.kotaId = 10; d.kecamatanId = 100;
    d.telepon = "081234567890"; d.alamat = "Jl. Juanda 12"; d.hargaMaks = 20000000;
    cek(katalog.ubahDetailVendor(venue, d) && !katalog.ubahDetailVendor(999, d),
        "Admin mengatur lokasi vendor (id tidak ada ditolak)");

    WeddingPlan milikAni;
    milikAni.getBudget().setTotal(50000000);
    milikAni.sinkronVendor(*katalog.getVendorById(venue));
    cek(milikAni.getVendorById(venue)->getDetail().kotaId == 10 &&
        milikAni.getVendorById(venue)->getDetail().hargaMaks == 20000000,
        "Lokasi vendor tersalin ke wedding plan pengguna");

    milikAni.pilihVendor(venue);
    d.kotaId = 11; d.kecamatanId = 0; d.alamat = "Tenggarong";
    katalog.ubahDetailVendor(venue, d);
    milikAni.sinkronVendor(*katalog.getVendorById(venue));
    const Vendor* v = milikAni.getVendorById(venue);
    cek(v->isDipilih() && v->getDetail().kotaId == 11 && v->getDetail().kecamatanId == 0 &&
        milikAni.getBudget().totalTerpakai() == 10000000,
        "Lokasi vendor yang sedang dipilih bisa berubah tanpa memengaruhi budget");
}

void ujiTingkatHarga() {
    // Tingkat otomatis dari batas bawaan
    KebijakanTingkat k;
    cek(k.tentukan(Kategori::WO, 4000000) == Tingkat::Hemat,
        "WO 4 juta = Hemat (batas bawaan)");
    cek(k.tentukan(Kategori::WO, 15000000) == Tingkat::Menengah,
        "WO 15 juta = Menengah (batas bawaan)");
    cek(k.tentukan(Kategori::WO, 20000000) == Tingkat::Premium,
        "WO 20 juta = Premium (batas bawaan)");
    cek(k.tentukan(Kategori::Venue, 10000000) == Tingkat::Hemat &&
        k.tentukan(Kategori::Venue, 30000000) == Tingkat::Menengah &&
        k.tentukan(Kategori::Venue, 31000000) == Tingkat::Premium,
        "Venue: 10jt Hemat, 30jt Menengah, 31jt Premium");

    // setBatas menolak nilai tidak valid
    cek(!k.setBatas(Kategori::MUA, 0, 8000000), "Batas hemat <= 0 ditolak");
    cek(!k.setBatas(Kategori::MUA, 5000000, 5000000), "Batas menengah == hemat ditolak");
    cek(!k.setBatas(Kategori::MUA, 5000000, 3000000), "Batas menengah < hemat ditolak");
    cek(!k.setBatas(Kategori::MUA, 1000000000000LL, 1000000000001LL), "Batas > Rp1 triliun ditolak");
    cek(k.setBatas(Kategori::MUA, 4000000, 9000000), "Batas valid diterima");
    cek(k.tentukan(Kategori::MUA, 4500000) == Tingkat::Menengah,
        "Setelah setBatas, 4.5jt MUA = Menengah");

    // Konversi string
    Tingkat t = Tingkat::Premium;
    cek(tingkatDariString("hemat", t) && t == Tingkat::Hemat, "tingkatDariString hemat");
    cek(!tingkatDariString("mewah", t), "tingkatDariString nilai asing ditolak");
    cek(tingkatKeString(Tingkat::Premium) == "premium", "tingkatKeString premium");

    // Penimpaan manual di WeddingPlan
    WeddingPlan p;
    p.getBudget().setTotal(100000000);
    int id = p.tambahVendor("WO Hemat", Kategori::WO, 4000000);
    cek(p.tingkatVendor(*p.getVendorById(id)) == Tingkat::Hemat,
        "tingkatVendor otomatis = Hemat");
    p.ubahTingkatManual(id, Tingkat::Premium);
    cek(p.tingkatVendor(*p.getVendorById(id)) == Tingkat::Premium,
        "tingkatVendor memakai penimpaan manual");
    p.ubahTingkatManual(id, std::nullopt);
    cek(p.tingkatVendor(*p.getVendorById(id)) == Tingkat::Hemat,
        "tingkatVendor kembali otomatis setelah manual dihapus");
}

void ujiValidasiPanjang() {
    cek(panjangKarakter("abc") == 3, "panjangKarakter ASCII = jumlah huruf");
    cek(panjangKarakter("pengantin") == 9, "panjangKarakter kata Indonesia");
    cek(panjangKarakter("a\303\251b") == 3, "panjangKarakter huruf beraksen (2 byte) = 1 karakter");
    cek(panjangKarakter("ab\360\237\231\202") == 3, "panjangKarakter emoji (4 byte) = 1 karakter");
}

void ujiWaktuPilih() {
    WeddingPlan p;
    p.getBudget().setTotal(100000000);
    int id = p.tambahVendor("Venue A", Kategori::Venue, 10000000);
    cek(p.pilihVendor(id) == WeddingPlan::HasilPilih::Berhasil, "Pilih vendor berhasil");
    cek(!p.getVendorById(id)->getWaktuPilih().empty(), "Waktu pilih tercatat saat vendor dipilih");
    cek(p.batalPilihVendor(id), "Batal pilih berhasil");
    cek(p.getVendorById(id)->getWaktuPilih().empty(), "Waktu pilih dikosongkan saat batal pilih");
}

void ujiTingkatAnggaran() {
    KebijakanTingkat k;
    cek(k.batasAnggaranHemat() == 54500000 && k.batasAnggaranMenengah() == 160000000,
        "Batas anggaran = jumlah batas semua kategori (54,5 jt / 160 jt)");
    cek(k.tingkatAnggaran(50000000) == Tingkat::Hemat && k.tingkatAnggaran(54500000) == Tingkat::Hemat,
        "Anggaran 50 jt dan 54,5 jt = Hemat (Low)");
    cek(k.tingkatAnggaran(150000000) == Tingkat::Menengah, "Anggaran 150 jt = Menengah (Medium)");
    cek(k.tingkatAnggaran(200000000) == Tingkat::Premium, "Anggaran 200 jt = Premium (High)");
    k.setBatas(Kategori::Venue, 20000000, 50000000);
    cek(k.batasAnggaranHemat() == 64500000, "Batas anggaran ikut berubah saat admin mengubah batas kategori");
    cek(tingkatKeLabel(Tingkat::Menengah, true) == "Menengah (Medium)", "Label tingkat dengan padanan Inggris");
}

void ujiPaketVendor() {
    WeddingPlan p;
    p.getBudget().setTotal(30000000);
    int woHemat = p.tambahVendor("WO Hemat", Kategori::WO, 4000000);
    int woPremium = p.tambahVendor("WO Premium", Kategori::WO, 20000000);
    int venueMenengah = p.tambahVendor("Venue Menengah", Kategori::Venue, 22000000);
    int venueHemat = p.tambahVendor("Venue Hemat", Kategori::Venue, 8000000);
    int venueHemat2 = p.tambahVendor("Venue Hemat Murah", Kategori::Venue, 6000000);
    int cateringPremium = p.tambahVendor("Catering Premium", Kategori::Catering, 60000000);

    auto cariItem = [](const PaketVendor& pk, Kategori k) -> const ItemPaket* {
        for (const auto& it : pk.getItem()) if (it.kategori == k) return &it;
        return nullptr;
    };
    PaketVendor hemat = PaketVendor::susun(p, p, Tingkat::Hemat);
    cek(hemat.getItem().size() == static_cast<size_t>(JUMLAH_KATEGORI), "Paket berisi satu baris untuk tiap kategori");
    cek(cariItem(hemat, Kategori::WO)->vendorId == woHemat && !cariItem(hemat, Kategori::WO)->pengganti,
        "Paket Hemat: WO memakai vendor Hemat");
    cek(cariItem(hemat, Kategori::Venue)->vendorId == venueHemat2,
        "Paket Hemat: dari dua vendor Hemat dipilih yang termurah");
    cek(cariItem(hemat, Kategori::Catering)->vendorId == cateringPremium && cariItem(hemat, Kategori::Catering)->pengganti,
        "Paket Hemat: kategori tanpa vendor Hemat diisi vendor tingkat terdekat (ditandai pengganti)");
    cek(cariItem(hemat, Kategori::MUA)->vendorId == 0, "Kategori tanpa vendor sama sekali dibiarkan kosong");
    cek(hemat.getTotalBaru() == 4000000 + 6000000 + 60000000 && hemat.getJumlahBaru() == 3,
        "Total paket = jumlah harga vendor yang disarankan");
    cek(!hemat.cukup(p.getBudget().sisa()), "Paket yang melebihi sisa budget ditandai tidak cukup");

    PaketVendor menengah = PaketVendor::susun(p, p, Tingkat::Menengah);
    cek(cariItem(menengah, Kategori::Venue)->vendorId == venueMenengah, "Paket Menengah: Venue memakai vendor Menengah");
    cek(cariItem(menengah, Kategori::WO)->vendorId == woHemat && cariItem(menengah, Kategori::WO)->pengganti,
        "Paket Menengah: tanpa WO Menengah, dipilih tingkat terdekat yang lebih murah");
    PaketVendor premium = PaketVendor::susun(p, p, Tingkat::Premium);
    cek(cariItem(premium, Kategori::WO)->vendorId == woPremium, "Paket Premium: WO memakai vendor Premium");

    // Kategori yang sudah dipilih pengguna tidak diubah paket
    p.pilihVendor(venueHemat);
    PaketVendor setelah = PaketVendor::susun(p, p, Tingkat::Menengah);
    const ItemPaket* venue = cariItem(setelah, Kategori::Venue);
    cek(venue->sudahDipilih && venue->vendorId == venueHemat, "Vendor yang sudah dipilih tetap dipakai di paket");
    cek(setelah.getTotalSemua() - setelah.getTotalBaru() == 8000000, "Harga vendor yang sudah dipilih tidak dihitung ulang");
    p.batalPilihVendor(venueHemat);

    // Pilih banyak vendor: semua atau tidak sama sekali
    using H = WeddingPlan::HasilPilih;
    cek(p.pilihBanyakVendor({woHemat, venueMenengah, cateringPremium}) == H::BudgetKurang &&
        p.jumlahVendorDipilih() == 0, "Pilih paket melebihi sisa budget ditolak, tidak ada vendor terpilih");
    cek(p.pilihBanyakVendor({woHemat, woHemat}) == H::SudahDipilih && p.jumlahVendorDipilih() == 0,
        "Id vendor ganda ditolak, tidak ada vendor terpilih");
    cek(p.pilihBanyakVendor({woHemat, 999}) == H::TidakDitemukan && p.jumlahVendorDipilih() == 0,
        "Vendor tidak dikenal ditolak, tidak ada vendor terpilih");
    cek(p.pilihBanyakVendor({woHemat, venueMenengah}) == H::Berhasil && p.jumlahVendorDipilih() == 2 &&
        p.getBudget().sisa() == 4000000, "Pilih paket sesuai budget: semua vendor terpilih dan tercatat di budget");
    cek(p.pilihBanyakVendor({woPremium, venueHemat}) == H::BudgetKurang, "Sisa budget dihitung setelah pilihan sebelumnya");
}

void ujiChecklistOtomatis() {
    WeddingPlan p;
    int venue = p.tambahVendor("Venue A", Kategori::Venue, 10000000);
    auto cari = [](const std::vector<TugasOtomatis>& daftar, const std::string& kode) -> const TugasOtomatis* {
        for (const auto& t : daftar) if (t.kode == kode) return &t;
        return nullptr;
    };
    auto awal = ChecklistOtomatis::bangun(p);
    bool semuaBelum = true;
    for (const auto& t : awal) if (t.selesai || !t.tenggat.empty()) semuaBelum = false;
    cek(awal.size() == 11 && semuaBelum,
        "Checklist otomatis: 11 tugas alur, awalnya belum selesai dan tanpa tenggat");

    p.setInfo("Sarira & Leya", "2027-06-20", "Samarinda", 300, "");
    auto t1 = ChecklistOtomatis::bangun(p);
    cek(cari(t1, "detail")->selesai, "Isi nama pasangan & tanggal -> 'Isi detail pernikahan' tercentang sendiri");
    cek(cari(t1, "vendor-Venue")->tenggat == "2027-01-21",
        "Tenggat tugas otomatis dihitung mundur dari hari H (venue H-150)");
    cek(!cari(t1, "anggaran")->selesai, "Konsep & anggaran belum diisi -> tugas anggaran belum tercentang");

    p.setInfo("Sarira & Leya", "2027-06-20", "Samarinda", 300, "Elegant");
    p.getBudget().setTotal(50000000);
    cek(cari(ChecklistOtomatis::bangun(p), "anggaran")->selesai, "Isi konsep & total budget -> tugas anggaran tercentang");

    p.pilihVendor(venue);
    cek(cari(ChecklistOtomatis::bangun(p), "vendor-Venue")->selesai, "Pilih vendor Venue -> 'Pesan venue' tercentang");
    p.batalPilihVendor(venue);
    cek(!cari(ChecklistOtomatis::bangun(p), "vendor-Venue")->selesai, "Batal pilih vendor -> centang hilang lagi");

    int tugas = p.tambahTask("Fitting", Kategori::BridalAttire, "");
    p.selesaikanTask(tugas);
    cek(ChecklistOtomatis::jumlahTotal(p) == 12 && ChecklistOtomatis::jumlahSelesai(p) == 3,
        "Jumlah checklist = 11 otomatis + tugas manual (selesai: detail, anggaran, 1 manual)");

    const TimelineEvent* venueTimeline = cariJudul(TimelineGenerator::bangun(p, "2026-11-12"), "Pesan venue");
    cek(venueTimeline && venueTimeline->getTanggal() == "2027-01-21",
        "Timeline memakai jadwal yang sama dengan checklist otomatis");
}

void ujiExcel() {
    cek(namaKolomExcel(0) == "A" && namaKolomExcel(25) == "Z" && namaKolomExcel(26) == "AA" &&
        namaKolomExcel(27) == "AB", "Nama kolom Excel A, Z, AA, AB");
    cek(crc32Excel("123456789") == 0xCBF43926UL, "CRC-32 sesuai nilai standar");

    BukuExcel buku;
    LembarExcel& l = buku.tambahLembar("Uji/Nama:Lembar*");
    l.tambahBaris({SelExcel::teksSel("A & B <C>"), SelExcel::angkaSel(1500000, GayaSel::Rupiah)});
    std::string isi = buku.keBytes();
    cek(isi.compare(0, 4, std::string("PK\x03\x04", 4)) == 0, "File .xlsx diawali tanda arsip ZIP (PK)");
    cek(isi.find("A &amp; B &lt;C&gt;") != std::string::npos, "Teks di sel di-escape untuk XML");
    cek(isi.find("Uji-Nama-Lembar-") != std::string::npos, "Karakter terlarang di nama lembar diganti");

    WeddingPlan plan;
    plan.setInfo("Sarira & Leya", "2027-06-20", "Samarinda", 300, "Elegant");
    plan.getBudget().setTotal(50000000);
    int id = plan.tambahVendor("Venue A", Kategori::Venue, 10000000);
    plan.pilihVendor(id);
    plan.tambahTask("Fitting", Kategori::BridalAttire, "2027-05-01");
    BukuExcel laporan = Report(plan).bukuExcel(plan, nullptr, "2026-12-07");
    cek(laporan.jumlahLembar() == 5, "Laporan Excel berisi 5 lembar (Ringkasan..Timeline)");
    const char* path = "uji_laporan.xlsx";
    std::string dibaca;
    cek(Report(plan).simpanKeExcel(path, plan, nullptr, "2026-12-07") && Report::bacaDariFile(path, dibaca),
        "Simpan laporan Excel ke file lalu baca kembali");
    cek(dibaca.size() > 1000 && dibaca.compare(0, 2, "PK") == 0 && dibaca.find("Venue A") != std::string::npos && dibaca.size() == laporan.keBytes().size(),
        "Isi file .xlsx utuh (mode biner) dan memuat vendor dipilih");
    std::remove(path);
    cek(tanggalIndonesia("2027-06-20") == "20 Juni 2027" && tanggalIndonesia("") == "-",
        "Tanggal ditulis dalam format Indonesia");
}

}  // namespace

int main() {
    ujiRegister();
    ujiVendorDanBudget();
    ujiDataPerPengguna();
    ujiLokasiVendor();
    ujiTingkatHarga();
    ujiValidasiPanjang();
    ujiWaktuPilih();
    ujiTingkatAnggaran();
    ujiPaketVendor();
    ujiChecklistOtomatis();
    ujiExcel();
    ujiChecklist();
    ujiPengeluaranManual();
    ujiTimeline();
    ujiFile();
    std::cout << "\nHasil: " << lulus << " lulus, " << gagal << " gagal\n";
    return gagal == 0 ? 0 : 1;
}
