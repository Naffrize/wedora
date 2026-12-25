#include "SeedData.h"
#include <string>

void isiDataContoh(WeddingPlan& p) {
    p.setInfo("Sarira & Leya", "2027-06-20", "Samarinda", 500, "Elegant");
    p.getBudget().setTotal(150000000);
    p.tambahVendor("Elegant Garden Venue", Kategori::Venue, 10000000);
    p.tambahVendor("Royal Catering", Kategori::Catering, 15000000);
    p.tambahVendor("Royal Decoration", Kategori::Decoration, 12000000);
    p.tambahVendor("Beauty MUA", Kategori::MUA, 5000000);
    p.tambahVendor("Elegance Wedding Organizer", Kategori::WO, 25000000);
    p.tambahVendor("Aurelia Bridal House", Kategori::BridalAttire, 18000000);
    p.tambahVendor("Moment Capture Photography", Kategori::Documentation, 12000000);
    p.tambahVendor("Harmoni Entertainment", Kategori::Entertainment, 10000000);
    p.tambahVendor("Pesona Invitation Studio", Kategori::Invitation, 5000000);
    p.tambahTask("Finalize catering menu", Kategori::Catering, "2027-02-15", true);
    p.tambahTask("Confirm MUA", Kategori::MUA, "2027-03-18", true);
    p.tambahTask("Finalize decoration concept", Kategori::Decoration, "2027-03-20");
    p.tambahTask("Send wedding invitations", Kategori::Invitation, "2027-05-05");
    p.tambahTask("Book wedding photographer", Kategori::Documentation, "2027-04-06");
}

void isiWilayahContoh(DaftarWilayah& w) {
    w.muatProvinsi(1, "DKI Jakarta");
    w.muatProvinsi(2, "Jawa Barat");
    w.muatProvinsi(3, "Kalimantan Timur");
    w.muatKota(1, 1, "Jakarta Selatan", "Kota");
    w.muatKota(2, 2, "Bandung", "Kota");
    w.muatKota(3, 3, "Balikpapan", "Kota");
    w.muatKota(4, 3, "Samarinda", "Kota");
    w.muatKota(5, 3, "Kutai Kartanegara", "Kabupaten");
    const char* samarinda[] = {"Palaran", "Samarinda Seberang", "Samarinda Ulu", "Samarinda Ilir",
                               "Loa Janan Ilir", "Sungai Kunjang", "Sambutan", "Sungai Pinang",
                               "Samarinda Utara", "Loa Bakung"};
    int id = 1;
    for (const char* nama : samarinda) w.muatKecamatan(id++, 4, nama);
    const char* balikpapan[] = {"Balikpapan Kota", "Balikpapan Barat", "Balikpapan Selatan",
                                "Balikpapan Tengah", "Balikpapan Timur", "Balikpapan Utara"};
    for (const char* nama : balikpapan) w.muatKecamatan(id++, 3, nama);
    w.muatKecamatan(id++, 1, "Kebayoran Baru");
}

void isiLokasiVendorContoh(WeddingPlan& katalog, const DaftarWilayah& w) {
    auto kotaId = [&](const char* nama) {
        for (const auto& k : w.semuaKota()) if (k.nama == nama) return k.id;
        return 0;
    };
    auto kecId = [&](int kota, const char* nama) {
        for (const auto& c : w.semuaKecamatan()) if (c.kotaId == kota && c.nama == nama) return c.id;
        return 0;
    };
    struct Isi { int idVendor; const char* kota; const char* kecamatan; long long hargaMaks; };
    const Isi daftar[] = {
        {1, "Samarinda", "Samarinda Ulu", 20000000},   {2, "Samarinda", "Sungai Pinang", 0},
        {3, "Balikpapan", "Balikpapan Selatan", 25000000}, {4, "Samarinda", "", 0},
        {5, "Balikpapan", "", 60000000},               {6, "Jakarta Selatan", "Kebayoran Baru", 0},
        {7, "Samarinda", "Samarinda Ilir", 0},         {8, "Balikpapan", "", 15000000},
        {9, "Samarinda", "", 0}};
    for (const auto& i : daftar) {
        const Vendor* v = katalog.getVendorById(i.idVendor);
        int kota = kotaId(i.kota);
        const Kota* k = w.cariKota(kota);
        if (!v || !k) continue;
        DetailVendor d = v->getDetail();
        d.provinsiId = k->provinsiId;
        d.kotaId = kota;
        d.kecamatanId = i.kecamatan[0] ? kecId(kota, i.kecamatan) : 0;
        d.hargaMaks = i.hargaMaks;
        d.telepon = "08123456780" + std::to_string(i.idVendor);
        katalog.ubahDetailVendor(i.idVendor, d);
    }
}
