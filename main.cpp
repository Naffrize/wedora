#include <iostream>
#include <string>
#include "User.h"
#include "WeddingPlan.h"
#include "Report.h"
#include "SeedData.h"
#include "TimelineGenerator.h"
#include "PaketVendor.h"

using namespace std;

string bacaBaris(const string& prompt) {
    cout << prompt;
    string s;
    getline(cin, s);
    return s;
}

// Membaca bilangan bulat utuh (contoh "12abc" ditolak) dalam rentang [minimal, maksimal].
// Mengembalikan -1 jika input berakhir (EOF), supaya program tidak berputar tanpa henti.
long long bacaBilangan(const string& prompt, long long minimal, long long maksimal) {
    while (true) {
        string s = rapikan(bacaBaris(prompt));
        if (!cin) return -1;
        try {
            size_t dipakai = 0;
            long long n = stoll(s, &dipakai);
            if (dipakai == s.size() && n >= minimal && n <= maksimal) return n;
        } catch (...) {}
        cout << "Input harus angka " << minimal << " sampai " << maksimal << ".\n";
    }
}

int bacaAngka(const string& prompt) {
    return static_cast<int>(bacaBilangan(prompt, -1, 1000000000));
}

// Teks wajib diisi (tidak boleh kosong / hanya spasi). "" hanya jika input berakhir (EOF).
string bacaTeksWajib(const string& prompt) {
    while (true) {
        string s = rapikan(bacaBaris(prompt));
        if (!s.empty() || !cin) return s;
        cout << "Tidak boleh kosong.\n";
    }
}

// Tanggal YYYY-MM-DD yang benar-benar ada; boleh kosong jika 'bolehKosong'
string bacaTanggal(const string& prompt, bool bolehKosong) {
    while (true) {
        string s = rapikan(bacaBaris(prompt));
        if (!cin || (s.empty() && bolehKosong) || tanggalValid(s)) return s;
        cout << "Format tanggal YYYY-MM-DD (contoh 2027-06-20)"
             << (bolehKosong ? ", atau kosongkan.\n" : ".\n");
    }
}

bool halamanAuth(AuthManager& auth) {
    while (true) {
        cout << "\n=== WEDORA ===\n1. Masuk\n2. Daftar\n0. Keluar\n";
        int m = bacaAngka("Pilih: ");
        if (m == 0 || m == -1) return false;
        if (m == 1) {
            string e = bacaBaris("Email    : "), pw = bacaBaris("Password : ");
            const User* u = auth.masuk(e, pw);
            if (u) { cout << "Selamat datang, " << u->getNama() << "!\n"; return true; }
            cout << "Email atau password salah.\n";
        } else if (m == 2) {
            string n = bacaBaris("Nama lengkap       : "), e = bacaBaris("Email              : "),
                   pw = bacaBaris("Password           : "), kf = bacaBaris("Konfirmasi password : ");
            switch (auth.daftar(n, e, pw, kf)) {
                case AuthManager::HasilRegister::Berhasil: cout << "Pendaftaran berhasil. Silakan masuk.\n"; break;
                case AuthManager::HasilRegister::DataKosong: cout << "Semua data wajib diisi.\n"; break;
                case AuthManager::HasilRegister::EmailTidakValid: cout << "Format email tidak valid.\n"; break;
                case AuthManager::HasilRegister::PasswordTidakSama: cout << "Konfirmasi password tidak sama.\n"; break;
                case AuthManager::HasilRegister::PasswordTerlaluPendek: cout << "Password minimal 8 karakter dan harus mengandung huruf dan angka.\n"; break;
                case AuthManager::HasilRegister::EmailSudahTerdaftar: cout << "Email sudah terdaftar.\n"; break;
            }
        }
    }
}

void menuVendor(WeddingPlan& p) {
    cout << "\nKategori: ";
    for (int i = 0; i < JUMLAH_KATEGORI; ++i) cout << i << "=" << kategoriKeString(kategoriDariIndeks(i)) << " ";
    int k = static_cast<int>(bacaBilangan("\nFilter kategori (-1 = semua): ", -1, JUMLAH_KATEGORI - 1));
    p.tampilkanVendor(k);
    cout << "1. Pilih vendor  2. Batal pilih  0. Kembali\n";
    int m = bacaAngka("Pilih: ");
    if (m == 1 || m == 2) {
        int id = bacaAngka("ID vendor: ");
        if (m == 1) {
            switch (p.pilihVendor(id)) {
                case WeddingPlan::HasilPilih::Berhasil: cout << "Vendor dipilih.\n"; break;
                case WeddingPlan::HasilPilih::TidakDitemukan: cout << "Vendor tidak ditemukan.\n"; break;
                case WeddingPlan::HasilPilih::SudahDipilih: cout << "Vendor sudah dipilih.\n"; break;
                case WeddingPlan::HasilPilih::BudgetKurang: cout << "Sisa budget tidak cukup.\n"; break;
            }
        } else cout << (p.batalPilihVendor(id) ? "Pilihan dibatalkan.\n" : "Gagal membatalkan.\n");
    }
}

void menuChecklist(WeddingPlan& p) {
    p.tampilkanChecklist();
    cout << "1. Tambah tugas  2. Tandai selesai  3. Lihat selesai  4. Lihat pending  0. Kembali\n";
    int m = bacaAngka("Pilih: ");
    if (m == 1) {
        string j = bacaTeksWajib("Judul tugas  : ");
        long long k = bacaBilangan("Kategori (0-8): ", 0, JUMLAH_KATEGORI - 1);
        string t = bacaTanggal("Tenggat (YYYY-MM-DD, boleh kosong): ", true);
        if (!cin) return;
        p.tambahTask(j, kategoriDariIndeks(static_cast<int>(k)), t);
        cout << "Tugas ditambahkan.\n";
    } else if (m == 2) {
        cout << (p.selesaikanTask(bacaAngka("ID tugas: ")) ? "Tugas selesai.\n" : "Gagal (ID salah / sudah selesai).\n");
    } else if (m == 3) p.tampilkanChecklist(WeddingPlan::FilterTask::Selesai);
    else if (m == 4) p.tampilkanChecklist(WeddingPlan::FilterTask::Pending);
}

void menuWeddingPlan(WeddingPlan& p) {
    p.tampilkanInfo();
    if (bacaBaris("Ubah informasi? (y/n): ") == "y") {
        string pas = rapikan(bacaBaris("Nama pasangan : "));
        string tgl = bacaTanggal("Tanggal (YYYY-MM-DD, boleh kosong): ", true);
        string lok = rapikan(bacaBaris("Lokasi        : "));
        long long tamu = bacaBilangan("Jumlah tamu (0-100000): ", 0, 100000);
        string kon = rapikan(bacaBaris("Konsep        : "));
        if (!cin) return;
        p.setInfo(pas, tgl, lok, static_cast<int>(tamu), kon);
        cout << "Informasi disimpan.\n";
    }
}

// Paket vendor sesuai tingkat anggaran (Hemat/Menengah/Premium), lalu bisa dipilih sekaligus
void menuPaket(WeddingPlan& p) {
    const Budget& b = p.getBudget();
    if (b.getTotal() <= 0) { cout << "Atur total budget dulu di menu Budget.\n"; return; }
    Tingkat saran = p.getKebijakan().tingkatAnggaran(b.getTotal());
    cout << "Budget " << formatRupiah(b.getTotal()) << " tergolong " << tingkatKeLabel(saran, true)
         << ", sisa " << formatRupiah(b.sisa()) << "\n";
    const Tingkat semua[] = {Tingkat::Hemat, Tingkat::Menengah, Tingkat::Premium};
    for (int i = 0; i < 3; ++i) {
        PaketVendor paket = PaketVendor::susun(p, p, semua[i]);
        cout << "\n" << (i + 1) << ". Paket " << tingkatKeLabel(semua[i], true) << " - "
             << formatRupiah(paket.getTotalBaru())
             << (paket.cukup(b.sisa()) ? " (muat)" : " (melebihi sisa budget)") << "\n";
        for (const auto& it : paket.getItem()) {
            const Vendor* v = p.getVendorById(it.vendorId);
            cout << "   - " << kategoriKeString(it.kategori) << ": "
                 << (v ? v->getNama() + " " + formatRupiah(v->getHarga()) : string("(belum ada vendor)"))
                 << (it.sudahDipilih ? " [sudah dipilih]" : it.pengganti ? " [tingkat terdekat]" : "") << "\n";
        }
    }
    int pilih = static_cast<int>(bacaBilangan("\nPilih paket (1-3, 0 = kembali): ", 0, 3));
    if (pilih <= 0) return;
    PaketVendor paket = PaketVendor::susun(p, p, semua[pilih - 1]);
    switch (p.pilihBanyakVendor(paket.idVendorBaru())) {
        case WeddingPlan::HasilPilih::Berhasil: cout << "Semua vendor paket dipilih.\n"; break;
        case WeddingPlan::HasilPilih::BudgetKurang:
            cout << "Total paket melebihi sisa budget. Tidak ada vendor yang dipilih.\n"; break;
        default: cout << "Tidak ada vendor baru di paket ini.\n";
    }
}

void menuBudget(WeddingPlan& p) {
    p.getBudget().tampilkanRingkasan();
    if (bacaBaris("Ubah total budget? (y/n): ") == "y") {
        long long t = bacaBilangan("Total baru (Rp): ", 0, 1000000000000000LL);
        if (!cin) return;
        cout << (p.getBudget().setTotal(t) ? "Total budget diubah.\n" : "Gagal: lebih kecil dari yang terpakai.\n");
    }
}

int main() {
    AuthManager auth;
    WeddingPlan plan;
    isiDataContoh(plan);

    if (!halamanAuth(auth)) return 0;

    while (true) {
        cout << "\n--- MENU ---\n1. Dashboard\n2. Wedding Plan\n3. Vendors\n4. Checklist\n"
                "5. Timeline\n6. Budget\n7. Reports\n8. Semua Data (polymorphism)\n"
                "9. Simpan Laporan ke File\n10. Baca Laporan dari File\n"
                "11. Paket Vendor (sesuai budget)\n12. Simpan Laporan Excel (.xlsx)\n0. Keluar\n";
        switch (bacaAngka("Pilih: ")) {
            case 1: plan.tampilkanDashboard(); break;
            case 2: menuWeddingPlan(plan); break;
            case 3: menuVendor(plan); break;
            case 4: menuChecklist(plan); break;
            case 5: {
                auto timeline = TimelineGenerator::bangun(plan, tanggalHariIni());
                if (timeline.empty()) cout << "(belum ada jadwal; isi tanggal pernikahan di Wedding Plan)\n";
                for (const auto& e : timeline) e.tampilkan();
                break;
            }
            case 6: menuBudget(plan); break;
            case 7: Report(plan).tampilkan(); break;
            case 8: Report(plan).tampilkanSemuaEntitas(); break;
            case 9: {
                string path = bacaBaris("Nama file (contoh: laporan.txt): ");
                if (path.empty()) { cout << "Nama file tidak boleh kosong.\n"; break; }
                cout << (Report(plan).simpanKeFile(path) ? "Laporan disimpan ke " + path + "\n"
                                                         : "Gagal membuat file " + path + "\n");
                break;
            }
            case 10: {
                string path = bacaBaris("Nama file: "), isi;
                if (!Report::bacaDariFile(path, isi)) cout << "File tidak ditemukan.\n";
                else if (isi.empty()) cout << "(file kosong)\n";
                else cout << isi;
                break;
            }
            case 11: menuPaket(plan); break;
            case 12: {
                string path = bacaBaris("Nama file (contoh: laporan.xlsx): ");
                if (path.empty()) { cout << "Nama file tidak boleh kosong.\n"; break; }
                cout << (Report(plan).simpanKeExcel(path, plan, nullptr, tanggalHariIni())
                             ? "Laporan Excel disimpan ke " + path + "\n"
                             : "Gagal membuat file " + path + "\n");
                break;
            }
            case 0: case -1: cout << "Sampai jumpa!\n"; return 0;
            default: cout << "Menu tidak tersedia.\n";
        }
    }
}
