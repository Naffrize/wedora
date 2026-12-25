#include "ChecklistOtomatis.h"

namespace {

enum class Jenis { DetailPernikahan, Anggaran, Vendor };

struct Langkah {
    Jenis jenis;
    Kategori kategori;   // dipakai jika jenis == Vendor
    int hariSebelum;     // < 0 = tanpa tenggat
    const char* judul;
};

// Urutan mengikuti alur: Wedding Plan -> Budget -> Vendor (jadwal mundur dari hari H)
const Langkah DAFTAR[] = {
    {Jenis::DetailPernikahan, Kategori::WO, -1, "Isi detail pernikahan (nama pasangan & tanggal)"},
    {Jenis::Anggaran, Kategori::WO, 180, "Tentukan konsep dan anggaran pernikahan"},
    {Jenis::Vendor, Kategori::WO, 165, "Pilih wedding organizer"},
    {Jenis::Vendor, Kategori::Venue, 150, "Pesan venue"},
    {Jenis::Vendor, Kategori::Catering, 120, "Pilih katering"},
    {Jenis::Vendor, Kategori::Decoration, 90, "Pesan dekorasi"},
    {Jenis::Vendor, Kategori::MUA, 90, "Pilih MUA"},
    {Jenis::Vendor, Kategori::BridalAttire, 90, "Pilih busana pengantin"},
    {Jenis::Vendor, Kategori::Documentation, 75, "Pesan dokumentasi"},
    {Jenis::Vendor, Kategori::Entertainment, 60, "Pilih hiburan"},
    {Jenis::Vendor, Kategori::Invitation, 45, "Pesan undangan"},
};

}  // namespace

std::vector<TugasOtomatis> ChecklistOtomatis::bangun(const WeddingPlan& plan) {
    std::vector<TugasOtomatis> hasil;
    const bool adaTanggal = !plan.getTanggal().empty() && tanggalValid(plan.getTanggal());
    for (const Langkah& l : DAFTAR) {
        TugasOtomatis t;
        t.judul = l.judul;
        t.kategori = l.kategori;
        t.hariSebelum = l.hariSebelum;
        t.tenggat = (adaTanggal && l.hariSebelum >= 0) ? tambahHari(plan.getTanggal(), -l.hariSebelum) : "";
        switch (l.jenis) {
            case Jenis::DetailPernikahan:
                t.kode = "detail";
                t.label = "Wedding Plan";
                t.halaman = "plan";
                t.selesai = !plan.getNamaPasangan().empty() && adaTanggal;
                break;
            case Jenis::Anggaran:
                t.kode = "anggaran";
                t.label = "Perencanaan";
                t.halaman = "budget";
                t.selesai = !plan.getKonsep().empty() && plan.getBudget().getTotal() > 0;
                break;
            case Jenis::Vendor:
                t.kode = "vendor-" + kategoriKeString(l.kategori);
                t.label = kategoriKeString(l.kategori);
                t.halaman = "vendors";
                t.selesai = plan.adaVendorDipilih(l.kategori);
                break;
        }
        hasil.push_back(t);
    }
    return hasil;
}

int ChecklistOtomatis::jumlahTotal(const WeddingPlan& plan) {
    return static_cast<int>(sizeof(DAFTAR) / sizeof(DAFTAR[0])) + plan.jumlahTask();
}

int ChecklistOtomatis::jumlahSelesai(const WeddingPlan& plan) {
    int n = plan.jumlahTaskSelesai();
    for (const auto& t : bangun(plan)) if (t.selesai) ++n;
    return n;
}

double ChecklistOtomatis::persenProgress(const WeddingPlan& plan) {
    int total = jumlahTotal(plan);
    return total == 0 ? 0.0 : jumlahSelesai(plan) * 100.0 / total;
}
