#include "PaketVendor.h"
#include <cstdlib>

namespace {
int urutan(Tingkat t) { return static_cast<int>(t); }   // Hemat 0, Menengah 1, Premium 2
}

PaketVendor::PaketVendor(Tingkat t) : tingkat(t), totalBaru(0), totalSudah(0), jumlahBaru(0) {}

PaketVendor PaketVendor::susun(const WeddingPlan& plan, const WeddingPlan& katalog, Tingkat tingkat) {
    PaketVendor paket(tingkat);
    for (int i = 0; i < JUMLAH_KATEGORI; ++i) {
        ItemPaket it;
        it.kategori = kategoriDariIndeks(i);

        // Kategori yang sudah punya vendor pilihan pengguna tidak diubah oleh paket
        const Vendor* dipilih = nullptr;
        for (const auto& v : plan.getVendor())
            if (v.getKategori() == it.kategori && v.isDipilih()) { dipilih = &v; break; }
        if (dipilih) {
            it.vendorId = dipilih->getId();
            it.tingkatVendor = katalog.tingkatVendor(*dipilih);
            it.sudahDipilih = true;
            paket.totalSudah += dipilih->getHarga();
            paket.item.push_back(it);
            continue;
        }

        // Cari vendor terbaik: selisih tingkat terkecil, lalu tingkat lebih murah, lalu harga termurah
        const Vendor* terbaik = nullptr;
        int selisihTerbaik = 0;
        for (const auto& v : plan.getVendor()) {
            if (v.getKategori() != it.kategori) continue;
            Tingkat tv = katalog.tingkatVendor(v);
            int selisih = std::abs(urutan(tv) - urutan(tingkat));
            bool lebihBaik = false;
            if (!terbaik) lebihBaik = true;
            else if (selisih != selisihTerbaik) lebihBaik = selisih < selisihTerbaik;
            else {
                Tingkat tt = katalog.tingkatVendor(*terbaik);
                if (tv != tt) lebihBaik = urutan(tv) < urutan(tt);
                else lebihBaik = v.getHarga() < terbaik->getHarga();
            }
            if (lebihBaik) { terbaik = &v; selisihTerbaik = selisih; }
        }
        if (terbaik) {
            it.vendorId = terbaik->getId();
            it.tingkatVendor = katalog.tingkatVendor(*terbaik);
            it.pengganti = it.tingkatVendor != tingkat;
            paket.totalBaru += terbaik->getHarga();
            ++paket.jumlahBaru;
        }
        paket.item.push_back(it);
    }
    return paket;
}

std::vector<int> PaketVendor::idVendorBaru() const {
    std::vector<int> hasil;
    for (const auto& it : item)
        if (it.vendorId > 0 && !it.sudahDipilih) hasil.push_back(it.vendorId);
    return hasil;
}
