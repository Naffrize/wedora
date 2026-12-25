// Server HTTP + JSON untuk WEDORA.
// Setiap pengguna punya WeddingPlan sendiri; katalog vendor dipakai bersama dan dikelola admin.
#include <iostream>
#include <map>
#include <mutex>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <algorithm>
#include <fstream>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <unordered_map>
#include "lib/httplib.h"
#include "lib/json.hpp"
#include "User.h"
#include "WeddingPlan.h"
#include "Report.h"
#include "SeedData.h"
#include "Database.h"
#include "TimelineGenerator.h"
#include "TingkatHarga.h"
#include "PaketVendor.h"
#include "ChecklistOtomatis.h"
#include "Excel.h"
#include "Wilayah.h"

using json = nlohmann::json;

namespace {

int persen(double nilai) { return static_cast<int>(std::lround(nilai)); }

// Tingkat anggaran pengguna ("hemat"/"menengah"/"premium"), null jika total budget belum diisi
json tingkatAnggaranJson(const WeddingPlan& katalog, long long totalBudget) {
    if (totalBudget <= 0) return nullptr;
    return tingkatKeString(katalog.getKebijakan().tingkatAnggaran(totalBudget));
}

int jumlahKategoriTerisi(const WeddingPlan& p) {
    int n = 0;
    for (int i = 0; i < JUMLAH_KATEGORI; ++i)
        if (p.adaVendorDipilih(kategoriDariIndeks(i))) ++n;
    return n;
}

json vendorKeJson(const Vendor& v, const DaftarWilayah& w, const WeddingPlan& tingkatDari) {
    const DetailVendor& d = v.getDetail();
    auto manual = v.getTingkatManual();
    json j = {{"id", v.getId()}, {"nama", v.getNama()},
              {"kategori", kategoriKeString(v.getKategori())},
              {"harga", v.getHarga()}, {"hargaMaks", d.hargaMaks},
              {"dipilih", v.isDipilih()}, {"foto", v.getFoto()},
              {"deskripsi", d.deskripsi}, {"telepon", d.telepon}, {"alamat", d.alamat},
              {"provinsiId", d.provinsiId}, {"kotaId", d.kotaId}, {"kecamatanId", d.kecamatanId},
              {"provinsiNama", ""}, {"kotaNama", ""}, {"kotaLabel", ""}, {"kecamatanNama", ""},
              {"tingkat", tingkatKeString(tingkatDari.tingkatVendor(v))},
              {"tingkatManual", manual ? json(tingkatKeString(*manual)) : json(nullptr)}};
    if (const Provinsi* p = w.cariProvinsi(d.provinsiId)) j["provinsiNama"] = p->nama;
    if (const Kota* k = w.cariKota(d.kotaId)) {
        j["kotaNama"] = k->nama;
        j["kotaLabel"] = DaftarWilayah::labelKota(*k);
    }
    if (const Kecamatan* c = w.cariKecamatan(d.kecamatanId)) j["kecamatanNama"] = c->nama;
    return j;
}

json taskKeJson(const ChecklistTask& t) {
    return {{"id", t.getId()}, {"judul", t.getJudul()},
            {"kategori", kategoriKeString(t.getKategori())},
            {"tenggat", t.getTenggat()}, {"selesai", t.isSelesai()}, {"otomatis", false}};
}

json tugasOtomatisKeJson(const TugasOtomatis& t) {
    return {{"kode", t.kode}, {"judul", t.judul}, {"kategori", kategoriKeString(t.kategori)},
            {"label", t.label}, {"halaman", t.halaman}, {"tenggat", t.tenggat},
            {"selesai", t.selesai}, {"otomatis", true}};
}

// Tugas belum selesai (otomatis + manual) dengan tenggat terdekat lebih dulu; tanpa tenggat di akhir
json tugasMendatangJson(const WeddingPlan& p, size_t maks) {
    std::vector<std::pair<std::string, json>> semua;
    for (const auto& t : ChecklistOtomatis::bangun(p))
        if (!t.selesai) semua.push_back({t.tenggat, tugasOtomatisKeJson(t)});
    for (const auto& t : p.getTask())
        if (!t.isSelesai()) semua.push_back({t.getTenggat(), taskKeJson(t)});
    std::stable_sort(semua.begin(), semua.end(), [](const auto& a, const auto& b) {
        if (a.first.empty() != b.first.empty()) return b.first.empty();
        return a.first < b.first;
    });
    json hasil = json::array();
    for (size_t i = 0; i < semua.size() && i < maks; ++i) hasil.push_back(semua[i].second);
    return hasil;
}

json eventKeJson(const TimelineEvent& e) {
    return {{"id", e.getId()}, {"judul", e.getJudul()},
            {"tanggal", e.getTanggal()}, {"label", e.getLabel()},
            {"sumber", e.getSumber()}, {"status", statusKeString(e.getStatus())},
            {"idTerkait", e.getIdTerkait()}};
}

json userKeJson(const User& u) {
    return {{"id", u.getId()}, {"nama", u.getNama()}, {"email", u.getEmail()},
            {"role", peranKeString(u.getPeran())}};
}

json expenseKeJson(const Expense& e) {
    return {{"id", e.getId()}, {"deskripsi", e.getDeskripsi()},
            {"kategori", kategoriKeString(e.getKategori())},
            {"jumlah", e.getJumlah()}, {"vendorId", e.getVendorId()}};
}

const char* FOLDER_PUBLIC = "public";
const char* FOLDER_UPLOAD = "uploads";   // di dalam folder public
const char* FOLDER_LAPORAN = "laporan";
const size_t MAKS_UKURAN_FOTO = 2 * 1024 * 1024;

// Menentukan ekstensi dari isi file (bukan dari nama file kiriman). "" jika bukan gambar yang didukung.
std::string ekstensiGambar(const std::string& isi) {
    auto awal = [&](const char* tanda, size_t n, size_t posisi = 0) {
        return isi.size() >= posisi + n && isi.compare(posisi, n, tanda, n) == 0;
    };
    if (awal("\xFF\xD8\xFF", 3)) return "jpg";
    if (awal("\x89PNG\r\n\x1A\n", 8)) return "png";
    if (awal("GIF8", 4)) return "gif";
    if (awal("RIFF", 4) && awal("WEBP", 4, 8)) return "webp";
    return "";
}

// Hanya file hasil upload yang boleh dihapus (bukan path lain di disk)
void hapusFotoUpload(const std::string& foto) {
    std::string awalan = std::string(FOLDER_UPLOAD) + "/vendor-";
    if (foto.compare(0, awalan.size(), awalan) != 0 || foto.find("..") != std::string::npos) return;
    std::error_code ec;
    std::filesystem::remove(std::filesystem::path(FOLDER_PUBLIC) / foto, ec);
}

// Token login acak 64 karakter heksadesimal
std::string buatToken() {
    static std::random_device acak;
    const char* heks = "0123456789abcdef";
    std::string hasil;
    for (int i = 0; i < 32; ++i) {
        unsigned char b = static_cast<unsigned char>(acak() & 0xFF);
        hasil += heks[b >> 4];
        hasil += heks[b & 15];
    }
    return hasil;
}

void kirim(httplib::Response& res, int kode, const json& isi) {
    res.status = kode;
    res.set_content(isi.dump(), "application/json; charset=utf-8");
}

void gagal(httplib::Response& res, int kode, const std::string& kodeGagal,
           const std::string& pesan) {
    kirim(res, kode, {{"status", "gagal"}, {"kode", kodeGagal}, {"pesan", pesan}});
}

// Membaca body JSON; mengirim error 400 dan mengembalikan false jika tidak valid
bool bacaJson(const httplib::Request& req, httplib::Response& res, json& hasil) {
    hasil = json::parse(req.body, nullptr, false);
    if (hasil.is_discarded() || !hasil.is_object()) {
        gagal(res, 400, "json_tidak_valid", "Body harus berupa JSON object.");
        return false;
    }
    return true;
}

std::string teks(const json& j, const char* kunci) {
    return (j.contains(kunci) && j[kunci].is_string()) ? j[kunci].get<std::string>() : "";
}

// Sama seperti teks(), tetapi spasi di awal/akhir dibuang (untuk nama, judul, dsb. - bukan password)
std::string teksRapi(const json& j, const char* kunci) { return rapikan(teks(j, kunci)); }

// Id dari URL (pola \d+). Angka yang terlalu besar dianggap -1 sehingga hasilnya "tidak ditemukan".
int idDariUrl(const httplib::Request& req) {
    try { return std::stoi(req.matches[1]); }
    catch (...) { return -1; }
}

// Batas panjang dihitung per karakter UTF-8 (bukan byte), mengikuti ukuran kolom VARCHAR di database
bool panjangOk(httplib::Response& res, const std::string& isi, size_t maks, const std::string& nama) {
    if (panjangKarakter(isi) <= maks) return true;
    gagal(res, 400, "input_terlalu_panjang", nama + " maksimal " + std::to_string(maks) + " karakter.");
    return false;
}

// Id wilayah dari query string (?provinsi=3). Tidak ada/kosong -> 0. Mengirim 400 jika bukan angka.
bool idQuery(const httplib::Request& req, httplib::Response& res, const char* nama, int& hasil) {
    hasil = 0;
    if (!req.has_param(nama)) return true;
    std::string nilai = req.get_param_value(nama);
    if (nilai.empty()) return true;
    if (nilai.size() > 9 || nilai.find_first_not_of("0123456789") != std::string::npos) {
        gagal(res, 400, "id_tidak_valid", std::string("Parameter ") + nama + " harus berupa angka.");
        return false;
    }
    hasil = std::stoi(nilai);
    return true;
}

// Id wilayah dari body JSON. Tidak ada/null -> 0. Selain bilangan bulat >= 0 -> false.
bool idJson(const json& j, const char* kunci, int& hasil) {
    hasil = 0;
    if (!j.contains(kunci) || j[kunci].is_null()) return true;
    if (!j[kunci].is_number_integer()) return false;
    long long v = j[kunci].get<long long>();
    if (v < 0 || v > 999999999) return false;
    hasil = static_cast<int>(v);
    return true;
}

std::string hurufKecil(std::string t) {
    for (char& c : t) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return t;
}

// Nomor telepon / WhatsApp: angka, spasi, tanda + - ( ), dengan 8 - 15 digit
bool teleponValid(const std::string& t) {
    int digit = 0;
    for (char c : t) {
        if (std::isdigit(static_cast<unsigned char>(c))) ++digit;
        else if (c != '+' && c != ' ' && c != '-' && c != '(' && c != ')') return false;
    }
    return digit >= 8 && digit <= 15;
}

// "Kota Samarinda" / "Kab. Kutai" yang diketik admin -> "Samarinda" / "Kutai" (tipe sudah dipilih terpisah)
std::string buangAwalanKota(const std::string& nama) {
    const char* awalan[] = {"kabupaten ", "kab. ", "kab ", "kota "};
    std::string kecil = hurufKecil(nama);
    for (const char* a : awalan) {
        std::string aw = a;
        if (kecil.compare(0, aw.size(), aw) == 0 && nama.size() > aw.size()) return rapikan(nama.substr(aw.size()));
    }
    return nama;
}

std::string ambilEnv(const char* nama, const std::string& bawaan) {
    const char* nilai = std::getenv(nama);
    return (nilai && *nilai) ? std::string(nilai) : bawaan;
}

}  // namespace

int main(int argc, char* argv[]) {
    int port = std::stoi(ambilEnv("WEDORA_PORT", "8080"));
    bool modeMemori = false;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--memori") modeMemori = true;
        else port = std::stoi(arg);
    }

    WeddingPlan katalog;                  // hanya daftar vendornya yang dipakai (katalog bersama)
    DaftarWilayah wilayah;                // Provinsi -> Kota/Kabupaten -> Kecamatan
    std::map<int, WeddingPlan> rencana;   // wedding plan tiap pengguna, key = id pengguna
    AuthManager auth;                     // dipakai hanya pada mode --memori
    std::unique_ptr<Database> db;         // kosong pada mode --memori

    auto salinKatalog = [&]() {
        WeddingPlan baru;
        for (const auto& v : katalog.getVendor()) baru.sinkronVendor(v);
        return baru;
    };

    if (modeMemori) {
        WeddingPlan contoh;
        isiDataContoh(contoh);
        for (const auto& v : contoh.getVendor()) katalog.sinkronVendor(v);
        isiWilayahContoh(wilayah);
        isiLokasiVendorContoh(katalog, wilayah);
        for (const auto& v : katalog.getVendor()) contoh.sinkronVendor(v);   // salin lokasi ke plan admin
        rencana.emplace(1, contoh);   // akun admin bawaan (id 1) mendapat data contoh
        std::cout << "Mode memori: data contoh dipakai dan hilang saat server dimatikan.\n";
    } else {
        Database::Konfigurasi k;
        k.host = ambilEnv("WEDORA_DB_HOST", k.host);
        k.user = ambilEnv("WEDORA_DB_USER", k.user);
        k.password = ambilEnv("WEDORA_DB_PASS", k.password);
        k.nama = ambilEnv("WEDORA_DB_NAME", k.nama);
        k.port = static_cast<unsigned int>(std::stoi(ambilEnv("WEDORA_DB_PORT", "3306")));
        db.reset(new Database(k));
        if (!db->sambung()) {
            std::cerr << "Gagal terhubung ke MySQL (" << k.user << "@" << k.host << ":" << k.port
                      << "/" << k.nama << "): " << db->pesanError() << "\n"
                      << "Pastikan MySQL berjalan dan skrip database/01 dan 02 sudah dijalankan.\n"
                      << "Atau jalankan tanpa database: wedora_server --memori\n";
            return 1;
        }
        std::vector<User> pengguna;
        bool ok = db->muatKatalog(katalog) && db->muatBatasHarga(katalog) &&
                  db->muatWilayah(wilayah) && db->semuaUser(pengguna);
        for (size_t i = 0; ok && i < pengguna.size(); ++i) {
            WeddingPlan plan = salinKatalog();
            ok = db->muatRencana(pengguna[i].getId(), plan);
            rencana.emplace(pengguna[i].getId(), std::move(plan));
        }
        if (!ok) {
            std::cerr << "Gagal memuat data dari database: " << db->pesanError() << "\n"
                      << "Database versi lama? Jalankan migrasi yang belum pernah dijalankan dari folder\n"
                      << "database/migrasi_db_lama/ (mis. 05_migrasi_multi_user.sql dan\n"
                      << "06_migrasi_lokasi_vendor.sql), sekali saja, saat server mati. Lihat README.\n";
            return 1;
        }
        std::cout << "Terhubung ke MySQL (" << k.nama << "). Vendor: " << katalog.jumlahVendor()
                  << ", kota/kabupaten: " << wilayah.semuaKota().size()
                  << ", pengguna: " << pengguna.size() << "\n";
        if (katalog.jumlahVendor() == 0)
            std::cout << "Katalog vendor kosong. Jalankan database/03_data_contoh.sql untuk data contoh.\n";
    }
    std::mutex kunci;   // server memakai banyak thread; lindungi data bersama

    // ---------- Sesi login ----------
    // Token disimpan di memori server, jadi semua pengguna harus login ulang saat server dimulai ulang.
    struct Sesi { int idUser; std::string nama, email; Peran peran; std::time_t kedaluwarsa; };
    std::unordered_map<std::string, Sesi> daftarSesi;
    const std::time_t DURASI_SESI = 12 * 60 * 60;   // 12 jam

    // Penguncian login: 5 kali gagal -> terkunci 5 menit (per email, di memori)
    struct PercobaanLogin { int gagal = 0; std::time_t terkunciSampai = 0; };
    std::map<std::string, PercobaanLogin> loginGagal;
    const int BATAS_GAGAL_LOGIN = 5;
    const std::time_t DURASI_KUNCI_LOGIN = 5 * 60;

    auto bacaToken = [](const httplib::Request& req) -> std::string {
        std::string h = req.get_header_value("Authorization");
        const std::string awalan = "Bearer ";
        return h.compare(0, awalan.size(), awalan) == 0 ? h.substr(awalan.size()) : "";
    };
    // Semua lambda di bawah ini: pemanggil harus sudah memegang 'kunci'
    auto cariSesi = [&](const httplib::Request& req) -> Sesi* {
        auto it = daftarSesi.find(bacaToken(req));
        if (it == daftarSesi.end()) return nullptr;
        if (it->second.kedaluwarsa < std::time(nullptr)) { daftarSesi.erase(it); return nullptr; }
        return &it->second;
    };
    auto wajibAdmin = [&](const httplib::Request& req, httplib::Response& res) {
        Sesi* sesi = cariSesi(req);
        if (sesi && sesi->peran == Peran::Admin) return true;
        gagal(res, 403, "bukan_admin", "Fitur ini hanya untuk admin.");
        return false;
    };
    // Wedding plan milik pengguna yang sedang login (dibuat dari katalog jika belum ada).
    // Mengirim 401 dan mengembalikan nullptr jika sesi sudah habis.
    auto planSaya = [&](const httplib::Request& req, httplib::Response& res, int& idUser) -> WeddingPlan* {
        Sesi* sesi = cariSesi(req);
        if (!sesi) { gagal(res, 401, "belum_login", "Silakan login terlebih dahulu."); return nullptr; }
        idUser = sesi->idUser;
        auto it = rencana.find(idUser);
        if (it == rencana.end()) it = rencana.emplace(idUser, salinKatalog()).first;
        return &it->second;
    };
    // Jika penyimpanan gagal, data di memori dimuat ulang dari database agar keduanya tetap sama.
    auto simpanOk = [&](bool berhasil, int idUser, httplib::Response& res) {
        if (berhasil) return true;
        std::string pesan = db->pesanError();
        WeddingPlan ulang = salinKatalog();
        if (db->muatRencana(idUser, ulang)) rencana[idUser] = std::move(ulang);
        gagal(res, 500, "gagal_simpan", "Data gagal disimpan ke database: " + pesan);
        return false;
    };
    auto adaYangMemilih = [&](int idVendor) {
        for (const auto& p : rencana) {
            const Vendor* v = p.second.getVendorById(idVendor);
            if (v && v->isDipilih()) return true;
        }
        return false;
    };
    // Menyimpan satu vendor katalog lalu menyalinnya ke semua wedding plan
    auto terapkanKatalog = [&](int idVendor, httplib::Response& res) {
        const Vendor* v = katalog.getVendorById(idVendor);
        if (db && !db->simpanVendorKatalog(*v)) {
            gagal(res, 500, "gagal_simpan", "Vendor gagal disimpan ke database: " + db->pesanError());
            return false;
        }
        for (auto& p : rencana) p.second.sinkronVendor(*v);
        return true;
    };

    httplib::Server svr;
    svr.set_payload_max_length(5 * 1024 * 1024);   // cukup untuk foto 2 MB + overhead multipart

    svr.set_default_headers({{"Access-Control-Allow-Origin", ambilEnv("WEDORA_CORS_ORIGIN", "*")},
                             {"Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS"},
                             {"Access-Control-Allow-Headers", "Content-Type, Authorization"},
                             {"X-Content-Type-Options", "nosniff"}});
    svr.Options(R"(/api/.*)", [](const httplib::Request&, httplib::Response& res) {
        res.status = 204;
    });

    // Semua /api/... wajib login (token), kecuali register dan login
    svr.set_pre_routing_handler([&](const httplib::Request& req, httplib::Response& res) {
        if (req.method == "OPTIONS" || req.path.rfind("/api/", 0) != 0 ||
            req.path == "/api/login" || req.path == "/api/register")
            return httplib::Server::HandlerResponse::Unhandled;
        std::lock_guard<std::mutex> g(kunci);
        if (!cariSesi(req)) {
            gagal(res, 401, "belum_login", "Silakan login terlebih dahulu.");
            return httplib::Server::HandlerResponse::Handled;
        }
        return httplib::Server::HandlerResponse::Unhandled;
    });

    // Folder "public" disajikan sebagai halaman web statis
    svr.set_mount_point("/", std::string("./") + FOLDER_PUBLIC);
    // Browser wajib mengecek ulang ke server (ETag) sebelum memakai salinan cache,
    // supaya perubahan index.html/script.js/style.css langsung terlihat tanpa Ctrl+F5.
    svr.set_file_request_handler([](const httplib::Request&, httplib::Response& res) {
        res.set_header("Cache-Control", "no-cache");
    });

    // ================================================================ Autentikasi
    svr.Post("/api/register", [&](const httplib::Request& req, httplib::Response& res) {
        json b; if (!bacaJson(req, res, b)) return;
        std::string nama = teksRapi(b, "nama"), email = teksRapi(b, "email");
        if (!panjangOk(res, nama, 100, "Nama") || !panjangOk(res, email, 150, "Email") ||
            !panjangOk(res, teks(b, "password"), 128, "Password") ||
            !panjangOk(res, teks(b, "konfirmasi"), 128, "Konfirmasi password")) return;
        std::lock_guard<std::mutex> g(kunci);
        using H = AuthManager::HasilRegister;
        H hasil = AuthManager::validasi(nama, email, teks(b, "password"), teks(b, "konfirmasi"));
        if (hasil == H::Berhasil) {
            if (db) {
                auto d = db->daftarUser(nama, email, teks(b, "password"));
                if (d == Database::HasilDaftar::EmailSudahTerdaftar) hasil = H::EmailSudahTerdaftar;
                else if (d == Database::HasilDaftar::Gagal) {
                    gagal(res, 500, "gagal_simpan", "Pendaftaran gagal disimpan: " + db->pesanError());
                    return;
                }
            } else {
                hasil = auth.daftar(nama, email, teks(b, "password"), teks(b, "konfirmasi"));
            }
        }
        switch (hasil) {
            case H::Berhasil: kirim(res, 201, {{"status", "berhasil"}}); break;
            case H::DataKosong: gagal(res, 400, "data_kosong", "Semua data wajib diisi."); break;
            case H::EmailTidakValid: gagal(res, 400, "email_tidak_valid", "Format email tidak valid."); break;
            case H::PasswordTidakSama: gagal(res, 400, "password_tidak_sama", "Konfirmasi password tidak sama."); break;
            case H::PasswordTerlaluPendek: gagal(res, 400, "password_pendek", "Password minimal 8 karakter dan harus mengandung huruf dan angka."); break;
            case H::EmailSudahTerdaftar: gagal(res, 400, "email_terdaftar", "Email sudah terdaftar."); break;
        }
    });

    svr.Post("/api/login", [&](const httplib::Request& req, httplib::Response& res) {
        json b; if (!bacaJson(req, res, b)) return;
        std::lock_guard<std::mutex> g(kunci);
        std::string email = teksRapi(b, "email"), password = teks(b, "password");
        PercobaanLogin& percobaan = loginGagal[hurufKecil(email)];
        std::time_t sekarang = std::time(nullptr);
        if (percobaan.terkunciSampai > sekarang) {
            long long menit = (percobaan.terkunciSampai - sekarang + 59) / 60;
            gagal(res, 429, "terkunci_sementara",
                  "Terlalu banyak percobaan gagal. Coba lagi dalam " + std::to_string(menit) + " menit.");
            return;
        }
        User ditemukan(0, "", "", "");
        bool berhasil = false;
        if (db) {
            berhasil = db->masukUser(email, password, ditemukan);
        } else if (const User* u = auth.masuk(email, password)) {
            ditemukan = *u;
            berhasil = true;
        }
        if (!berhasil && db && db->perluDaftarUlang(email)) {
            // Tidak dihitung sebagai percobaan gagal: akun ini memang belum punya password
            gagal(res, 401, "perlu_daftar_ulang",
                  "Akun ini di-reset saat pembaruan keamanan. Silakan daftar ulang lewat halaman "
                  "Register dengan email yang sama; data wedding plan lama tetap tersimpan.");
            return;
        }
        if (!berhasil) {
            ++percobaan.gagal;
            if (percobaan.gagal >= BATAS_GAGAL_LOGIN) {
                percobaan.terkunciSampai = sekarang + DURASI_KUNCI_LOGIN;
                percobaan.gagal = 0;
                gagal(res, 429, "terkunci_sementara",
                      "Terlalu banyak percobaan gagal. Login dikunci selama 5 menit.");
                return;
            }
            gagal(res, 401, "login_salah", "Email atau password salah.");
            return;
        }
        percobaan.gagal = 0;
        percobaan.terkunciSampai = 0;

        // Bersihkan sesi kedaluwarsa, lalu buat sesi baru
        for (auto it = daftarSesi.begin(); it != daftarSesi.end();)
            it = (it->second.kedaluwarsa < std::time(nullptr)) ? daftarSesi.erase(it) : std::next(it);
        std::string token = buatToken();
        daftarSesi[token] = Sesi{ditemukan.getId(), ditemukan.getNama(), ditemukan.getEmail(),
                                 ditemukan.getPeran(), std::time(nullptr) + DURASI_SESI};
        kirim(res, 200, {{"status", "berhasil"}, {"token", token}, {"user", userKeJson(ditemukan)}});
    });

    svr.Post("/api/logout", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> g(kunci);
        daftarSesi.erase(bacaToken(req));
        kirim(res, 200, {{"status", "berhasil"}});
    });

    // Data pengguna yang sedang login (dipakai frontend untuk memulihkan sesi setelah reload)
    svr.Get("/api/me", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> g(kunci);
        Sesi* sesi = cariSesi(req);
        if (!sesi) { gagal(res, 401, "belum_login", "Silakan login terlebih dahulu."); return; }
        kirim(res, 200, {{"id", sesi->idUser}, {"nama", sesi->nama}, {"email", sesi->email},
                         {"role", peranKeString(sesi->peran)}});
    });

    // Settings: ubah nama
    svr.Put("/api/me", [&](const httplib::Request& req, httplib::Response& res) {
        json b; if (!bacaJson(req, res, b)) return;
        std::string nama = teksRapi(b, "nama");
        if (nama.empty()) { gagal(res, 400, "data_kosong", "Nama wajib diisi."); return; }
        if (!panjangOk(res, nama, 100, "Nama")) return;
        std::lock_guard<std::mutex> g(kunci);
        Sesi* sesi = cariSesi(req);
        if (!sesi) { gagal(res, 401, "belum_login", "Silakan login terlebih dahulu."); return; }
        bool ok = db ? db->ubahNama(sesi->idUser, nama) : auth.ubahNama(sesi->idUser, nama);
        if (!ok) { gagal(res, 500, "gagal_simpan", "Nama gagal disimpan."); return; }
        for (auto& pasangan : daftarSesi)
            if (pasangan.second.idUser == sesi->idUser) pasangan.second.nama = nama;
        kirim(res, 200, {{"status", "berhasil"}, {"nama", nama}});
    });

    // Settings: ubah password (wajib menyertakan password lama)
    svr.Put("/api/me/password", [&](const httplib::Request& req, httplib::Response& res) {
        json b; if (!bacaJson(req, res, b)) return;
        std::string lama = teks(b, "passwordLama"), baru = teks(b, "passwordBaru");
        if (lama.empty() || baru.empty()) { gagal(res, 400, "data_kosong", "Semua kolom password wajib diisi."); return; }
        if (!panjangOk(res, baru, 128, "Password baru")) return;
        if (baru != teks(b, "konfirmasi")) {
            gagal(res, 400, "password_tidak_sama", "Konfirmasi password baru tidak sama.");
            return;
        }
        std::lock_guard<std::mutex> g(kunci);
        Sesi* sesi = cariSesi(req);
        if (!sesi) { gagal(res, 401, "belum_login", "Silakan login terlebih dahulu."); return; }
        using H = AuthManager::HasilUbahPassword;
        H hasil = db ? db->ubahPassword(sesi->idUser, lama, baru) : auth.ubahPassword(sesi->idUser, lama, baru);
        switch (hasil) {
            case H::Berhasil: kirim(res, 200, {{"status", "berhasil"}}); break;
            case H::PasswordLamaSalah: gagal(res, 400, "password_lama_salah", "Password lama salah."); break;
            case H::PasswordTerlaluPendek: gagal(res, 400, "password_pendek", "Password baru minimal 8 karakter dan harus mengandung huruf dan angka."); break;
            case H::TidakDitemukan: gagal(res, 404, "pengguna_tidak_ditemukan", "Pengguna tidak ditemukan."); break;
            case H::GagalSimpan: gagal(res, 500, "gagal_simpan", "Password gagal disimpan."); break;
        }
    });

    // ================================================================ Admin: pengguna
    svr.Get("/api/admin/users", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> g(kunci);
        if (!wajibAdmin(req, res)) return;
        std::vector<User> semua;
        if (db) {
            if (!db->semuaUser(semua)) { gagal(res, 500, "gagal_baca", db->pesanError()); return; }
        } else {
            semua = auth.semuaUser();
        }
        json daftar = json::array();
        for (const auto& u : semua) daftar.push_back(userKeJson(u));
        kirim(res, 200, daftar);
    });

    svr.Put(R"(/api/admin/users/(\d+)/role)", [&](const httplib::Request& req, httplib::Response& res) {
        int id = idDariUrl(req);
        std::lock_guard<std::mutex> g(kunci);
        if (!wajibAdmin(req, res)) return;
        json b; if (!bacaJson(req, res, b)) return;
        Peran baru = Peran::Pengguna;
        if (!peranDariString(teks(b, "role"), baru)) {
            gagal(res, 400, "role_tidak_valid", "Role harus \"admin\" atau \"user\".");
            return;
        }
        using H = AuthManager::HasilUbahPeran;
        H hasil = db ? db->ubahPeran(id, baru) : auth.ubahPeran(id, baru);
        switch (hasil) {
            case H::Berhasil:
                for (auto& pasangan : daftarSesi)           // sesi yang sedang aktif ikut berubah
                    if (pasangan.second.idUser == id) pasangan.second.peran = baru;
                kirim(res, 200, {{"status", "berhasil"}, {"id", id}, {"role", peranKeString(baru)}});
                break;
            case H::TidakDitemukan: gagal(res, 404, "pengguna_tidak_ditemukan", "Pengguna tidak ditemukan."); break;
            case H::AdminTerakhir: gagal(res, 400, "admin_terakhir", "Admin terakhir tidak boleh diturunkan."); break;
            case H::GagalSimpan: gagal(res, 500, "gagal_simpan", "Role gagal disimpan: " + (db ? db->pesanError() : std::string())); break;
        }
    });

    // ================================================================ Admin: rekap vendor dipilih
    // Data rekap dikumpulkan sekali, lalu dipakai tampilan (JSON) dan unduhan Excel.
    struct BarisRekap {
        std::string pemilih, email, vendor, kategori, tingkat, waktuPilih;
        long long harga;
    };
    struct RingkasPengguna {
        int id = 0;
        std::string nama, email, tingkatAnggaran;   // tingkatAnggaran kosong = budget belum diisi
        long long totalBudget = 0, terpakai = 0, hargaVendor = 0;
        int jumlahVendor = 0;
    };
    struct Rekap {
        std::vector<BarisRekap> baris;
        std::vector<RingkasPengguna> pengguna;
        long long jmlKategori[JUMLAH_KATEGORI] = {}, hargaKategori[JUMLAH_KATEGORI] = {};
        long long jmlTingkat[3] = {}, hargaTingkat[3] = {};   // urutan Hemat, Menengah, Premium
    };
    const Tingkat SEMUA_TINGKAT[3] = {Tingkat::Hemat, Tingkat::Menengah, Tingkat::Premium};
    // Pemanggil harus memegang 'kunci'. false jika daftar pengguna gagal dibaca.
    auto kumpulkanRekap = [&](Rekap& r, std::string& error) {
        std::vector<User> semua;
        if (db) {
            if (!db->semuaUser(semua)) { error = db->pesanError(); return false; }
        } else {
            semua = auth.semuaUser();
        }
        for (const auto& u : semua) {
            RingkasPengguna ringkas;
            ringkas.id = u.getId();
            ringkas.nama = u.getNama();
            ringkas.email = u.getEmail();
            auto it = rencana.find(u.getId());
            if (it != rencana.end()) {
                const WeddingPlan& p = it->second;
                ringkas.totalBudget = p.getBudget().getTotal();
                ringkas.terpakai = p.getBudget().totalTerpakai();
                if (ringkas.totalBudget > 0)
                    ringkas.tingkatAnggaran = tingkatKeString(katalog.getKebijakan().tingkatAnggaran(ringkas.totalBudget));
                std::vector<const Vendor*> dipilih;
                for (const auto& v : p.getVendor()) if (v.isDipilih()) dipilih.push_back(&v);
                std::stable_sort(dipilih.begin(), dipilih.end(), [](const Vendor* a, const Vendor* b) {
                    return static_cast<int>(a->getKategori()) < static_cast<int>(b->getKategori());
                });
                for (const Vendor* v : dipilih) {
                    int k = static_cast<int>(v->getKategori());
                    int t = static_cast<int>(katalog.tingkatVendor(*v));
                    r.baris.push_back({u.getNama(), u.getEmail(), v->getNama(), kategoriKeString(v->getKategori()),
                                       tingkatKeString(SEMUA_TINGKAT[t]), v->getWaktuPilih(), v->getHarga()});
                    ++r.jmlKategori[k];
                    r.hargaKategori[k] += v->getHarga();
                    ++r.jmlTingkat[t];
                    r.hargaTingkat[t] += v->getHarga();
                    ++ringkas.jumlahVendor;
                    ringkas.hargaVendor += v->getHarga();
                }
            }
            r.pengguna.push_back(ringkas);
        }
        return true;
    };

    svr.Get("/api/admin/rekap", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> g(kunci);
        if (!wajibAdmin(req, res)) return;
        Rekap r; std::string error;
        if (!kumpulkanRekap(r, error)) { gagal(res, 500, "gagal_baca", error); return; }
        json baris = json::array(), perKategori = json::array(), perTingkat = json::array(),
             perPengguna = json::array();
        for (const auto& b : r.baris)
            baris.push_back({{"vendor", b.vendor}, {"kategori", b.kategori}, {"tingkat", b.tingkat},
                             {"harga", b.harga}, {"pemilih", b.pemilih}, {"email", b.email},
                             {"waktuPilih", b.waktuPilih}});
        for (int i = 0; i < JUMLAH_KATEGORI; ++i)
            if (r.jmlKategori[i] > 0)
                perKategori.push_back({{"kategori", kategoriKeString(kategoriDariIndeks(i))},
                                       {"jumlah", r.jmlKategori[i]}, {"totalHarga", r.hargaKategori[i]}});
        for (int i = 0; i < 3; ++i)
            if (r.jmlTingkat[i] > 0)
                perTingkat.push_back({{"tingkat", tingkatKeString(SEMUA_TINGKAT[i])},
                                      {"jumlah", r.jmlTingkat[i]}, {"totalHarga", r.hargaTingkat[i]}});
        for (const auto& u : r.pengguna)
            perPengguna.push_back({{"id", u.id}, {"nama", u.nama}, {"email", u.email}, {"totalBudget", u.totalBudget},
                                   {"terpakai", u.terpakai}, {"sisa", u.totalBudget - u.terpakai},
                                   {"tingkatAnggaran", u.tingkatAnggaran.empty() ? json(nullptr) : json(u.tingkatAnggaran)},
                                   {"jumlahVendor", u.jumlahVendor}, {"hargaVendor", u.hargaVendor}});
        kirim(res, 200, {{"baris", baris}, {"totalPerKategori", perKategori},
                         {"totalPerTingkat", perTingkat}, {"perPengguna", perPengguna}});
    });

    // Rekap admin dalam bentuk Excel (.xlsx): 3 lembar bertabel
    svr.Get("/api/admin/rekap/excel", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> g(kunci);
        if (!wajibAdmin(req, res)) return;
        Rekap r; std::string error;
        if (!kumpulkanRekap(r, error)) { gagal(res, 500, "gagal_baca", error); return; }
        using G = GayaSel;
        auto T = [](const std::string& isi, GayaSel gaya = GayaSel::Teks) { return SelExcel::teksSel(isi, gaya); };
        auto N = [](double nilai, GayaSel gaya = GayaSel::Angka) { return SelExcel::angkaSel(nilai, gaya); };
        auto labelTingkat = [&](const std::string& t) {
            Tingkat x = Tingkat::Menengah;
            return tingkatDariString(t, x) ? tingkatKeLabel(x) : std::string("-");
        };
        const std::string catatan = "Dibuat " + tanggalIndonesia(tanggalHariIni()) + " dari halaman Admin WEDORA";
        BukuExcel buku;

        LembarExcel& a = buku.tambahLembar("Rekap Vendor");
        a.setLebarKolom({6, 24, 28, 16, 32, 12, 21, 18});
        a.tambahJudul("REKAP VENDOR YANG DIPILIH PENGGUNA", 8);
        a.tambahJudul(catatan, 8, G::Catatan);
        a.barisKosong();
        a.tambahHeader({"No", "Pengguna", "Email", "Kategori", "Vendor", "Tingkat", "Waktu Dipilih", "Harga"});
        long long total = 0;
        int no = 0;
        for (const auto& b : r.baris) {
            a.tambahBaris({N(++no, G::TeksTengah), T(b.pemilih), T(b.email), T(b.kategori), T(b.vendor),
                           T(labelTingkat(b.tingkat), G::TeksTengah),
                           T(b.waktuPilih.empty() ? "-" : b.waktuPilih, G::TeksTengah), N(static_cast<double>(b.harga), G::Rupiah)});
            total += b.harga;
        }
        std::vector<SelExcel> totalBaris = {T("TOTAL (" + std::to_string(r.baris.size()) + " vendor)", G::TotalLabel)};
        for (int i = 1; i < 7; ++i) totalBaris.push_back(SelExcel::kosong(G::TotalLabel));
        totalBaris.push_back(N(static_cast<double>(total), G::TotalRupiah));
        a.tambahBaris(totalBaris);
        a.gabungKolom(0, 6);

        LembarExcel& p = buku.tambahLembar("Per Pengguna");
        p.setLebarKolom({6, 24, 28, 20, 18, 12, 20, 18});
        p.tambahJudul("RINGKASAN PER PENGGUNA", 8);
        p.tambahJudul(catatan, 8, G::Catatan);
        p.barisKosong();
        p.tambahHeader({"No", "Pengguna", "Email", "Tingkat Anggaran", "Total Budget", "Jml Vendor",
                        "Total Harga Vendor", "Sisa Budget"});
        no = 0;
        for (const auto& u : r.pengguna)
            p.tambahBaris({N(++no, G::TeksTengah), T(u.nama), T(u.email),
                           T(u.tingkatAnggaran.empty() ? "Belum diatur" : labelTingkat(u.tingkatAnggaran), G::TeksTengah),
                           N(static_cast<double>(u.totalBudget), G::Rupiah), N(u.jumlahVendor, G::TeksTengah),
                           N(static_cast<double>(u.hargaVendor), G::Rupiah),
                           N(static_cast<double>(u.totalBudget - u.terpakai), G::Rupiah)});

        LembarExcel& k = buku.tambahLembar("Per Kategori & Tingkat");
        k.setLebarKolom({6, 22, 16, 20});
        k.tambahJudul("TOTAL PER KATEGORI DAN TINGKAT", 4);
        k.tambahJudul(catatan, 4, G::Catatan);
        k.barisKosong();
        k.tambahJudul("Per Kategori", 4, G::Seksi);
        k.tambahHeader({"No", "Kategori", "Jumlah Dipilih", "Total Harga"});
        no = 0;
        long long jml = 0;
        for (int i = 0; i < JUMLAH_KATEGORI; ++i) {
            k.tambahBaris({N(++no, G::TeksTengah), T(kategoriKeString(kategoriDariIndeks(i))),
                           N(static_cast<double>(r.jmlKategori[i]), G::TeksTengah),
                           N(static_cast<double>(r.hargaKategori[i]), G::Rupiah)});
            jml += r.jmlKategori[i];
        }
        k.tambahBaris({T("TOTAL", G::TotalLabel), SelExcel::kosong(G::TotalLabel),
                       N(static_cast<double>(jml), G::TotalAngka), N(static_cast<double>(total), G::TotalRupiah)});
        k.gabungKolom(0, 1);
        k.barisKosong();
        k.tambahJudul("Per Tingkat Harga", 4, G::Seksi);
        k.tambahHeader({"No", "Tingkat", "Jumlah Dipilih", "Total Harga"});
        for (int i = 0; i < 3; ++i)
            k.tambahBaris({N(i + 1, G::TeksTengah), T(tingkatKeLabel(SEMUA_TINGKAT[i], true)),
                           N(static_cast<double>(r.jmlTingkat[i]), G::TeksTengah),
                           N(static_cast<double>(r.hargaTingkat[i]), G::Rupiah)});
        k.tambahBaris({T("TOTAL", G::TotalLabel), SelExcel::kosong(G::TotalLabel),
                       N(static_cast<double>(jml), G::TotalAngka), N(static_cast<double>(total), G::TotalRupiah)});
        k.gabungKolom(0, 1);

        res.set_header("Content-Disposition", "attachment; filename=\"rekap_vendor_wedora.xlsx\"");
        res.set_content(buku.keBytes(), MIME_XLSX);
    });

    // Rekap lengkap SATU pengguna untuk admin: info pernikahan, budget, pengeluaran, vendor, checklist.
    // Pemanggil harus memegang 'kunci'. false (dan respons error) jika pengguna tidak ditemukan.
    auto cariPengguna = [&](int id, std::optional<User>& hasil, httplib::Response& res) {
        std::vector<User> semua;
        if (db) {
            if (!db->semuaUser(semua)) { gagal(res, 500, "gagal_baca", db->pesanError()); return false; }
        } else {
            semua = auth.semuaUser();
        }
        for (const auto& u : semua)
            if (u.getId() == id) { hasil.emplace(u); return true; }
        gagal(res, 404, "pengguna_tidak_ditemukan", "Pengguna tidak ditemukan.");
        return false;
    };
    svr.Get(R"(/api/admin/rekap/pengguna/(\d+))", [&](const httplib::Request& req, httplib::Response& res) {
        int id = idDariUrl(req);
        std::lock_guard<std::mutex> g(kunci);
        if (!wajibAdmin(req, res)) return;
        std::optional<User> u;
        if (!cariPengguna(id, u, res)) return;
        auto it = rencana.find(id);
        const WeddingPlan kosong = salinKatalog();   // pengguna yang belum pernah membuka aplikasi
        const WeddingPlan& p = it != rencana.end() ? it->second : kosong;
        const Budget& b = p.getBudget();
        json vendor = json::array(), perKategori = json::array(), kategoriKosong = json::array(),
             pengeluaran = json::array();
        for (int i = 0; i < JUMLAH_KATEGORI; ++i) {
            Kategori k = kategoriDariIndeks(i);
            bool terisi = false;
            for (const auto& v : p.getVendor())
                if (v.isDipilih() && v.getKategori() == k) {
                    terisi = true;
                    vendor.push_back({{"nama", v.getNama()}, {"kategori", kategoriKeString(k)},
                                      {"tingkat", tingkatKeString(katalog.tingkatVendor(v))},
                                      {"harga", v.getHarga()}, {"waktuPilih", v.getWaktuPilih()}});
                }
            if (!terisi) kategoriKosong.push_back(kategoriKeString(k));
            if (b.totalPerKategori(k) > 0)
                perKategori.push_back({{"kategori", kategoriKeString(k)}, {"jumlah", b.totalPerKategori(k)}});
        }
        for (const auto& e : b.getPengeluaran()) pengeluaran.push_back(expenseKeJson(e));
        kirim(res, 200, {
            {"pengguna", {{"id", u->getId()}, {"nama", u->getNama()}, {"email", u->getEmail()},
                          {"role", peranKeString(u->getPeran())}}},
            {"pasangan", p.getNamaPasangan()}, {"tanggal", p.getTanggal()}, {"lokasi", p.getLokasi()},
            {"konsep", p.getKonsep()}, {"jumlahTamu", p.getJumlahTamu()},
            {"tingkatAnggaran", tingkatAnggaranJson(katalog, b.getTotal())},
            {"budget", {{"total", b.getTotal()}, {"terpakai", b.totalTerpakai()},
                        {"sisa", b.sisa()}, {"persenTerpakai", persen(b.persenTerpakai())}}},
            {"perKategori", perKategori}, {"pengeluaran", pengeluaran},
            {"vendorDipilih", vendor}, {"totalHargaVendor", p.totalHargaVendorDipilih()},
            {"kategoriTerisi", jumlahKategoriTerisi(p)}, {"jumlahKategori", JUMLAH_KATEGORI},
            {"kategoriKosong", kategoriKosong},
            {"checklist", {{"selesai", ChecklistOtomatis::jumlahSelesai(p)},
                           {"total", ChecklistOtomatis::jumlahTotal(p)}}},
            {"persiapanPersen", persen(ChecklistOtomatis::persenProgress(p))}});
    });

    // Laporan Excel lengkap satu pengguna (isi sama dengan laporan Excel milik pengguna itu sendiri)
    svr.Get(R"(/api/admin/rekap/pengguna/(\d+)/excel)", [&](const httplib::Request& req, httplib::Response& res) {
        int id = idDariUrl(req);
        std::lock_guard<std::mutex> g(kunci);
        if (!wajibAdmin(req, res)) return;
        std::optional<User> u;
        if (!cariPengguna(id, u, res)) return;
        auto it = rencana.find(id);
        const WeddingPlan kosong = salinKatalog();
        const WeddingPlan& p = it != rencana.end() ? it->second : kosong;
        std::error_code ec;
        std::filesystem::create_directories(FOLDER_LAPORAN, ec);
        std::string path = std::string(FOLDER_LAPORAN) + "/rekap_user_" + std::to_string(id) + ".xlsx";
        std::string isi;
        if (!Report(p).simpanKeExcel(path, katalog, &wilayah, tanggalHariIni()) ||
            !Report::bacaDariFile(path, isi)) {
            gagal(res, 500, "gagal_export", "Rekap Excel gagal dibuat.");
            return;
        }
        res.set_header("Content-Disposition",
                       "attachment; filename=\"rekap_wedora_user_" + std::to_string(id) + ".xlsx\"");
        res.set_content(isi, MIME_XLSX);
    });

    // ================================================================ Dashboard
    svr.Get("/api/dashboard", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> g(kunci);
        int uid = 0; WeddingPlan* p = planSaya(req, res, uid); if (!p) return;
        kirim(res, 200, {{"totalBudget", p->getBudget().getTotal()},
                         {"tingkatAnggaran", tingkatAnggaranJson(katalog, p->getBudget().getTotal())},
                         {"pasangan", p->getNamaPasangan()}, {"tanggal", p->getTanggal()},
                         {"kategoriTerisi", jumlahKategoriTerisi(*p)},
                         {"jumlahKategori", JUMLAH_KATEGORI},
                         {"vendorDipilih", p->jumlahVendorDipilih()},
                         {"jumlahVendor", p->jumlahVendor()},
                         {"taskSelesai", ChecklistOtomatis::jumlahSelesai(*p)},
                         {"jumlahTask", ChecklistOtomatis::jumlahTotal(*p)},
                         {"progressPersen", persen(ChecklistOtomatis::persenProgress(*p))},
                         {"tugasMendatang", tugasMendatangJson(*p, 3)}});
    });

    // ================================================================ Wedding Plan
    svr.Get("/api/wedding-plan", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> g(kunci);
        int uid = 0; WeddingPlan* p = planSaya(req, res, uid); if (!p) return;
        json dipilih = json::array();
        for (const auto& v : p->getVendor())
            if (v.isDipilih()) dipilih.push_back(vendorKeJson(v, wilayah, katalog));
        kirim(res, 200, {{"pasangan", p->getNamaPasangan()}, {"tanggal", p->getTanggal()},
                         {"lokasi", p->getLokasi()}, {"jumlahTamu", p->getJumlahTamu()},
                         {"konsep", p->getKonsep()}, {"vendorDipilih", dipilih},
                         {"totalVendorDipilih", p->totalHargaVendorDipilih()}});
    });

    svr.Put("/api/wedding-plan", [&](const httplib::Request& req, httplib::Response& res) {
        json b; if (!bacaJson(req, res, b)) return;
        if (!b.contains("jumlahTamu") || !b["jumlahTamu"].is_number_integer() ||
            b["jumlahTamu"].get<long long>() < 0 || b["jumlahTamu"].get<long long>() > 1000000) {
            gagal(res, 400, "jumlah_tamu_tidak_valid", "Jumlah tamu harus bilangan bulat 0 - 1.000.000.");
            return;
        }
        std::string pasangan = teksRapi(b, "pasangan"), tanggal = teks(b, "tanggal"),
                    lokasi = teksRapi(b, "lokasi"), konsep = teksRapi(b, "konsep");
        if (!tanggal.empty() && !tanggalValid(tanggal)) {
            gagal(res, 400, "tanggal_tidak_valid", "Tanggal harus berformat YYYY-MM-DD.");
            return;
        }
        if (!panjangOk(res, pasangan, 150, "Nama pasangan") || !panjangOk(res, lokasi, 200, "Lokasi") ||
            !panjangOk(res, konsep, 200, "Konsep"))
            return;
        std::lock_guard<std::mutex> g(kunci);
        int uid = 0; WeddingPlan* p = planSaya(req, res, uid); if (!p) return;
        p->setInfo(pasangan, tanggal, lokasi, b["jumlahTamu"].get<int>(), konsep);
        if (db && !simpanOk(db->simpanInfo(uid, *p), uid, res)) return;
        kirim(res, 200, {{"status", "berhasil"}});
    });

    // ================================================================ Batas tingkat harga
    // Daftar batas (semua role): dipakai frontend untuk filter Harga & keterangan batas.
    svr.Get("/api/batas-harga", [&](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> g(kunci);
        json daftar = json::array();
        for (int i = 0; i < JUMLAH_KATEGORI; ++i) {
            Kategori k = kategoriDariIndeks(i);
            const BatasHarga& b = katalog.getKebijakan().getBatas(k);
            daftar.push_back({{"kategori", kategoriKeString(k)},
                              {"batasHemat", b.hemat}, {"batasMenengah", b.menengah}});
        }
        kirim(res, 200, daftar);
    });

    // Admin mengubah batas. Perubahan memengaruhi tingkat otomatis semua vendor.
    svr.Put("/api/admin/batas-harga", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> g(kunci);
        if (!wajibAdmin(req, res)) return;
        json b; if (!bacaJson(req, res, b)) return;
        Kategori k = Kategori::WO;
        if (!kategoriDariString(teks(b, "kategori"), k)) {
            gagal(res, 400, "kategori_tidak_valid", "Kategori tidak dikenal.");
            return;
        }
        if (!b.contains("batasHemat") || !b["batasHemat"].is_number_integer() ||
            !b.contains("batasMenengah") || !b["batasMenengah"].is_number_integer()) {
            gagal(res, 400, "batas_tidak_valid", "batasHemat dan batasMenengah harus bilangan bulat.");
            return;
        }
        KebijakanTingkat cadangan = katalog.getKebijakan();
        if (!katalog.getKebijakan().setBatas(k, b["batasHemat"].get<long long>(),
                                             b["batasMenengah"].get<long long>())) {
            gagal(res, 400, "batas_tidak_valid",
                  "Batas Hemat harus lebih dari 0, batas Menengah harus lebih besar dari batas Hemat, "
                  "dan keduanya tidak lebih dari Rp1 triliun.");
            return;
        }
        if (db && !db->simpanBatasHarga(katalog)) {
            katalog.getKebijakan() = cadangan;   // batalkan perubahan di memori
            gagal(res, 500, "gagal_simpan", "Batas harga gagal disimpan: " + db->pesanError());
            return;
        }
        kirim(res, 200, {{"status", "berhasil"}});
    });

    // ================================================================ Vendors
    svr.Get("/api/vendors", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> g(kunci);
        int uid = 0; WeddingPlan* p = planSaya(req, res, uid); if (!p) return;
        // Filter (semua opsional, digabung dengan AND):
        //   ?provinsi=ID &kota=ID &kecamatan=ID &kategori=Catering &q=teks nama vendor
        bool pakaiFilter = req.has_param("kategori");
        Kategori filter = Kategori::WO;
        if (pakaiFilter && !kategoriDariString(req.get_param_value("kategori"), filter)) {
            gagal(res, 400, "kategori_tidak_valid", "Kategori tidak dikenal.");
            return;
        }
        int idProvinsi = 0, idKota = 0, idKecamatan = 0;
        if (!idQuery(req, res, "provinsi", idProvinsi) || !idQuery(req, res, "kota", idKota) ||
            !idQuery(req, res, "kecamatan", idKecamatan))
            return;
        std::string cari = req.has_param("q") ? hurufKecil(rapikan(req.get_param_value("q"))) : "";
        Sesi* sesi = cariSesi(req);
        bool admin = sesi && sesi->peran == Peran::Admin;
        json daftar = json::array();
        for (const auto& v : p->getVendor()) {
            const DetailVendor& d = v.getDetail();
            if (pakaiFilter && v.getKategori() != filter) continue;
            if (idProvinsi && d.provinsiId != idProvinsi) continue;
            if (idKota && d.kotaId != idKota) continue;
            if (idKecamatan && d.kecamatanId != idKecamatan) continue;
            if (!cari.empty() && hurufKecil(v.getNama()).find(cari) == std::string::npos) continue;
            json j = vendorKeJson(v, wilayah, katalog);
            if (admin) {   // dipakai halaman Admin: vendor yang sedang dipilih tidak bisa diubah/dihapus
                int pemilih = 0;
                for (const auto& r : rencana) {
                    const Vendor* x = r.second.getVendorById(v.getId());
                    if (x && x->isDipilih()) ++pemilih;
                }
                j["jumlahPemilih"] = pemilih;
            }
            daftar.push_back(j);
        }
        kirim(res, 200, daftar);
    });

    svr.Post(R"(/api/vendors/(\d+)/pilih)", [&](const httplib::Request& req, httplib::Response& res) {
        int id = idDariUrl(req);
        std::lock_guard<std::mutex> g(kunci);
        int uid = 0; WeddingPlan* p = planSaya(req, res, uid); if (!p) return;
        using H = WeddingPlan::HasilPilih;
        switch (p->pilihVendor(id)) {
            case H::Berhasil:
                if (db && !simpanOk(db->simpanPilihanDanPengeluaran(uid, *p), uid, res)) return;
                kirim(res, 200, {{"status", "berhasil"}, {"sisaBudget", p->getBudget().sisa()},
                                 {"persenTerpakai", persen(p->getBudget().persenTerpakai())}});
                break;
            case H::TidakDitemukan: gagal(res, 404, "tidak_ditemukan", "Vendor tidak ditemukan."); break;
            case H::SudahDipilih: gagal(res, 400, "sudah_dipilih", "Vendor sudah dipilih."); break;
            case H::BudgetKurang: gagal(res, 400, "budget_kurang", "Sisa budget tidak cukup. Atur Total Budget di halaman Budget."); break;
        }
    });

    svr.Post(R"(/api/vendors/(\d+)/batal)", [&](const httplib::Request& req, httplib::Response& res) {
        int id = idDariUrl(req);
        std::lock_guard<std::mutex> g(kunci);
        int uid = 0; WeddingPlan* p = planSaya(req, res, uid); if (!p) return;
        if (!p->batalPilihVendor(id)) { gagal(res, 400, "tidak_dipilih", "Vendor belum dipilih."); return; }
        if (db && !simpanOk(db->simpanPilihanDanPengeluaran(uid, *p), uid, res)) return;
        kirim(res, 200, {{"status", "berhasil"}, {"sisaBudget", p->getBudget().sisa()},
                         {"persenTerpakai", persen(p->getBudget().persenTerpakai())}});
    });

    // ================================================================ Paket vendor
    // Tiga paket (Hemat, Menengah, Premium): satu vendor per kategori. Paket yang sesuai
    // tingkat anggaran pengguna ditandai sebagai rekomendasi di frontend.
    svr.Get("/api/paket", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> g(kunci);
        int uid = 0; WeddingPlan* p = planSaya(req, res, uid); if (!p) return;
        const Budget& b = p->getBudget();
        const KebijakanTingkat& kb = katalog.getKebijakan();
        json daftar = json::array();
        std::vector<bool> muat;
        for (Tingkat t : {Tingkat::Hemat, Tingkat::Menengah, Tingkat::Premium}) {
            PaketVendor paket = PaketVendor::susun(*p, katalog, t);
            muat.push_back(paket.cukup(b.sisa()));
            json item = json::array();
            for (const auto& it : paket.getItem()) {
                const Vendor* v = it.vendorId ? p->getVendorById(it.vendorId) : nullptr;
                item.push_back({{"kategori", kategoriKeString(it.kategori)},
                                {"vendor", v ? vendorKeJson(*v, wilayah, katalog) : json(nullptr)},
                                {"pengganti", it.pengganti}, {"sudahDipilih", it.sudahDipilih}});
            }
            daftar.push_back({{"tingkat", tingkatKeString(t)}, {"item", item},
                              {"totalBaru", paket.getTotalBaru()}, {"totalSemua", paket.getTotalSemua()},
                              {"jumlahBaru", paket.getJumlahBaru()}, {"cukup", paket.cukup(b.sisa())}});
        }
        // Rekomendasi: paket setingkat anggaran; jika tidak muat di sisa budget, turun ke tingkat
        // di bawahnya yang muat (jika tidak ada yang muat, paket Hemat).
        json rekomendasi = nullptr;
        if (b.getTotal() > 0) {
            int i = static_cast<int>(kb.tingkatAnggaran(b.getTotal()));
            while (i > 0 && !muat[static_cast<size_t>(i)]) --i;
            rekomendasi = tingkatKeString(static_cast<Tingkat>(i));
        }
        kirim(res, 200, {{"budget", {{"total", b.getTotal()}, {"terpakai", b.totalTerpakai()}, {"sisa", b.sisa()}}},
                         {"tingkatAnggaran", tingkatAnggaranJson(katalog, b.getTotal())},
                         {"rekomendasi", rekomendasi},
                         {"batasAnggaran", {{"hemat", kb.batasAnggaranHemat()}, {"menengah", kb.batasAnggaranMenengah()}}},
                         {"paket", daftar}});
    });

    // Memilih vendor paket (sudah disesuaikan pengguna) sekaligus. Body: {"vendorIds": [1, 2, 3]}
    svr.Post("/api/paket/terapkan", [&](const httplib::Request& req, httplib::Response& res) {
        json b; if (!bacaJson(req, res, b)) return;
        if (!b.contains("vendorIds") || !b["vendorIds"].is_array() || b["vendorIds"].empty() ||
            b["vendorIds"].size() > 100) {
            gagal(res, 400, "vendor_kosong", "Pilih minimal satu vendor dari paket.");
            return;
        }
        std::vector<int> ids;
        for (const auto& x : b["vendorIds"]) {
            if (!x.is_number_integer() || x.get<long long>() <= 0 || x.get<long long>() > 999999999) {
                gagal(res, 400, "vendor_tidak_valid", "Id vendor harus bilangan bulat positif.");
                return;
            }
            ids.push_back(x.get<int>());
        }
        std::lock_guard<std::mutex> g(kunci);
        int uid = 0; WeddingPlan* p = planSaya(req, res, uid); if (!p) return;
        long long total = 0;
        for (int id : ids) if (const Vendor* v = p->getVendorById(id)) total += v->getHarga();
        using H = WeddingPlan::HasilPilih;
        switch (p->pilihBanyakVendor(ids)) {
            case H::Berhasil:
                if (db && !simpanOk(db->simpanPilihanDanPengeluaran(uid, *p), uid, res)) return;
                kirim(res, 200, {{"status", "berhasil"}, {"jumlah", ids.size()}, {"total", total},
                                 {"sisaBudget", p->getBudget().sisa()},
                                 {"persenTerpakai", persen(p->getBudget().persenTerpakai())}});
                break;
            case H::TidakDitemukan: gagal(res, 404, "tidak_ditemukan", "Ada vendor paket yang tidak ditemukan. Muat ulang halaman."); break;
            case H::SudahDipilih: gagal(res, 400, "sudah_dipilih", "Ada vendor yang sudah kamu pilih sebelumnya. Muat ulang halaman."); break;
            case H::BudgetKurang:
                gagal(res, 400, "budget_kurang",
                      "Total vendor paket (" + formatRupiah(total) + ") melebihi sisa budget (" +
                      formatRupiah(p->getBudget().sisa()) + "). Naikkan budget atau kurangi vendor.");
                break;
        }
    });

    // ================================================================ Wilayah
    // Dipakai filter lokasi (semua pengguna) dan form vendor (admin).
    svr.Get("/api/wilayah/provinsi", [&](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> g(kunci);
        std::vector<Provinsi> urut = wilayah.semuaProvinsi();
        std::sort(urut.begin(), urut.end(), [](const Provinsi& a, const Provinsi& b) { return a.nama < b.nama; });
        json daftar = json::array();
        for (const auto& p : urut) daftar.push_back({{"id", p.id}, {"nama", p.nama}});
        kirim(res, 200, daftar);
    });

    // ?provinsi=ID menyaring; tanpa parameter = semua kota/kabupaten
    svr.Get("/api/wilayah/kota", [&](const httplib::Request& req, httplib::Response& res) {
        int idProvinsi = 0;
        if (!idQuery(req, res, "provinsi", idProvinsi)) return;
        std::lock_guard<std::mutex> g(kunci);
        std::vector<Kota> urut;
        for (const auto& k : wilayah.semuaKota())
            if (!idProvinsi || k.provinsiId == idProvinsi) urut.push_back(k);
        std::sort(urut.begin(), urut.end(), [](const Kota& a, const Kota& b) {
            return a.nama != b.nama ? a.nama < b.nama : a.tipe < b.tipe;
        });
        json daftar = json::array();
        for (const auto& k : urut)
            daftar.push_back({{"id", k.id}, {"provinsiId", k.provinsiId}, {"nama", k.nama},
                              {"tipe", k.tipe}, {"label", DaftarWilayah::labelKota(k)}});
        kirim(res, 200, daftar);
    });

    // ?kota=ID menyaring; tanpa parameter = semua kecamatan
    svr.Get("/api/wilayah/kecamatan", [&](const httplib::Request& req, httplib::Response& res) {
        int idKota = 0;
        if (!idQuery(req, res, "kota", idKota)) return;
        std::lock_guard<std::mutex> g(kunci);
        std::vector<Kecamatan> urut;
        for (const auto& c : wilayah.semuaKecamatan())
            if (!idKota || c.kotaId == idKota) urut.push_back(c);
        std::sort(urut.begin(), urut.end(), [](const Kecamatan& a, const Kecamatan& b) { return a.nama < b.nama; });
        json daftar = json::array();
        for (const auto& c : urut) daftar.push_back({{"id", c.id}, {"kotaId", c.kotaId}, {"nama", c.nama}});
        kirim(res, 200, daftar);
    });

    // Admin: tambah kota/kabupaten yang belum ada di daftar. Body: {provinsiId, nama, tipe}
    svr.Post("/api/wilayah/kota", [&](const httplib::Request& req, httplib::Response& res) {
        json b; if (!bacaJson(req, res, b)) return;
        std::lock_guard<std::mutex> g(kunci);
        if (!wajibAdmin(req, res)) return;
        int idProvinsi = 0;
        if (!idJson(b, "provinsiId", idProvinsi) || !wilayah.cariProvinsi(idProvinsi)) {
            gagal(res, 400, "provinsi_tidak_valid", "Pilih provinsi terlebih dahulu.");
            return;
        }
        std::string tipe = teksRapi(b, "tipe");
        if (tipe.empty()) tipe = "Kota";
        if (tipe != "Kota" && tipe != "Kabupaten") {
            gagal(res, 400, "tipe_tidak_valid", "Tipe harus \"Kota\" atau \"Kabupaten\".");
            return;
        }
        std::string nama = buangAwalanKota(teksRapi(b, "nama"));
        if (nama.empty()) { gagal(res, 400, "data_kosong", "Nama kota/kabupaten wajib diisi."); return; }
        if (!panjangOk(res, nama, 100, "Nama kota/kabupaten")) return;
        if (wilayah.adaKota(idProvinsi, nama, tipe)) {
            gagal(res, 409, "wilayah_sudah_ada", "Kota/kabupaten ini sudah ada di provinsi tersebut.");
            return;
        }
        int id = 0;
        if (db) {
            if (!db->simpanKota(idProvinsi, nama, tipe, id)) {
                gagal(res, 500, "gagal_simpan", "Kota/kabupaten gagal disimpan: " + db->pesanError());
                return;
            }
            wilayah.muatKota(id, idProvinsi, nama, tipe);
        } else {
            id = wilayah.tambahKota(idProvinsi, nama, tipe);
        }
        const Kota* k = wilayah.cariKota(id);
        kirim(res, 201, {{"status", "berhasil"}, {"id", id}, {"provinsiId", idProvinsi}, {"nama", nama},
                         {"tipe", tipe}, {"label", DaftarWilayah::labelKota(*k)}});
    });

    // Admin: tambah kecamatan. Body: {kotaId, nama}
    svr.Post("/api/wilayah/kecamatan", [&](const httplib::Request& req, httplib::Response& res) {
        json b; if (!bacaJson(req, res, b)) return;
        std::lock_guard<std::mutex> g(kunci);
        if (!wajibAdmin(req, res)) return;
        int idKota = 0;
        if (!idJson(b, "kotaId", idKota) || !wilayah.cariKota(idKota)) {
            gagal(res, 400, "kota_tidak_valid", "Pilih kota/kabupaten terlebih dahulu.");
            return;
        }
        std::string nama = teksRapi(b, "nama");
        if (nama.empty()) { gagal(res, 400, "data_kosong", "Nama kecamatan wajib diisi."); return; }
        if (!panjangOk(res, nama, 100, "Nama kecamatan")) return;
        if (wilayah.adaKecamatan(idKota, nama)) {
            gagal(res, 409, "wilayah_sudah_ada", "Kecamatan ini sudah ada di kota/kabupaten tersebut.");
            return;
        }
        int id = 0;
        if (db) {
            if (!db->simpanKecamatan(idKota, nama, id)) {
                gagal(res, 500, "gagal_simpan", "Kecamatan gagal disimpan: " + db->pesanError());
                return;
            }
            wilayah.muatKecamatan(id, idKota, nama);
        } else {
            id = wilayah.tambahKecamatan(idKota, nama);
        }
        kirim(res, 201, {{"status", "berhasil"}, {"id", id}, {"kotaId", idKota}, {"nama", nama}});
    });

    // ================================================================ Admin: katalog vendor
    // Membaca dan memeriksa body vendor; mengirim 400 dan mengembalikan false jika tidak valid
    auto bacaVendor = [&](const httplib::Request& req, httplib::Response& res,
                          std::string& nama, Kategori& kategori, long long& harga, DetailVendor& detail,
                          std::optional<Tingkat>& manual) {
        json b; if (!bacaJson(req, res, b)) return false;
        nama = teksRapi(b, "nama");
        if (nama.empty()) { gagal(res, 400, "data_kosong", "Nama vendor wajib diisi."); return false; }
        if (!panjangOk(res, nama, 150, "Nama vendor")) return false;
        if (!kategoriDariString(teks(b, "kategori"), kategori)) {
            gagal(res, 400, "kategori_tidak_valid", "Kategori tidak dikenal.");
            return false;
        }
        if (!b.contains("harga") || !b["harga"].is_number_integer() || b["harga"].get<long long>() <= 0 ||
            b["harga"].get<long long>() > 1000000000000LL) {
            gagal(res, 400, "harga_tidak_valid", "Harga harus bilangan bulat lebih dari 0 dan tidak lebih dari Rp1 triliun.");
            return false;
        }
        harga = b["harga"].get<long long>();

        // Tingkat harga: "otomatis" / kosong = dihitung dari harga; selain itu penimpaan admin.
        manual.reset();
        std::string tingkat = teks(b, "tingkat");
        if (!tingkat.empty() && tingkat != "otomatis") {
            Tingkat t = Tingkat::Menengah;
            if (!tingkatDariString(tingkat, t)) {
                gagal(res, 400, "tingkat_tidak_valid",
                      "Tingkat harus otomatis, hemat, menengah, atau premium.");
                return false;
            }
            manual = t;
        }

        // Kisaran harga (opsional): harga = harga mulai, hargaMaks = batas atas
        detail = DetailVendor();
        if (b.contains("hargaMaks") && !b["hargaMaks"].is_null()) {
            if (!b["hargaMaks"].is_number_integer() || b["hargaMaks"].get<long long>() < 0) {
                gagal(res, 400, "harga_maks_tidak_valid", "Harga maksimum harus bilangan bulat 0 atau lebih.");
                return false;
            }
            detail.hargaMaks = b["hargaMaks"].get<long long>();
            if (detail.hargaMaks > 0 && detail.hargaMaks < harga) {
                gagal(res, 400, "harga_maks_tidak_valid", "Harga maksimum tidak boleh lebih kecil dari harga mulai.");
                return false;
            }
        }

        detail.deskripsi = teksRapi(b, "deskripsi");
        detail.telepon = teksRapi(b, "telepon");
        detail.alamat = teksRapi(b, "alamat");
        if (!panjangOk(res, detail.deskripsi, 1000, "Deskripsi") ||
            !panjangOk(res, detail.telepon, 25, "Nomor telepon") ||
            !panjangOk(res, detail.alamat, 255, "Alamat"))
            return false;
        if (!detail.telepon.empty() && !teleponValid(detail.telepon)) {
            gagal(res, 400, "telepon_tidak_valid",
                  "Nomor telepon/WhatsApp hanya boleh berisi angka, spasi, +, -, dan tanda kurung (8 - 15 digit).");
            return false;
        }

        // Lokasi bertingkat: provinsi dan kota wajib, kecamatan opsional; harus saling berinduk
        if (!idJson(b, "provinsiId", detail.provinsiId) || !idJson(b, "kotaId", detail.kotaId) ||
            !idJson(b, "kecamatanId", detail.kecamatanId)) {
            gagal(res, 400, "lokasi_tidak_valid", "Id lokasi harus berupa angka.");
            return false;
        }
        if (!wilayah.cariProvinsi(detail.provinsiId)) {
            gagal(res, 400, "provinsi_tidak_valid", "Provinsi wajib dipilih.");
            return false;
        }
        const Kota* kota = wilayah.cariKota(detail.kotaId);
        if (!kota) { gagal(res, 400, "kota_tidak_valid", "Kota/kabupaten wajib dipilih."); return false; }
        if (kota->provinsiId != detail.provinsiId) {
            gagal(res, 400, "kota_tidak_valid", "Kota/kabupaten tidak berada di provinsi yang dipilih.");
            return false;
        }
        if (detail.kecamatanId > 0) {
            const Kecamatan* kec = wilayah.cariKecamatan(detail.kecamatanId);
            if (!kec || kec->kotaId != detail.kotaId) {
                gagal(res, 400, "kecamatan_tidak_valid", "Kecamatan tidak berada di kota/kabupaten yang dipilih.");
                return false;
            }
        }
        return true;
    };

    svr.Post("/api/vendors", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> g(kunci);
        if (!wajibAdmin(req, res)) return;
        std::string nama; Kategori kategori = Kategori::WO; long long harga = 0;
        DetailVendor detail; std::optional<Tingkat> manual;
        if (!bacaVendor(req, res, nama, kategori, harga, detail, manual)) return;
        int id = katalog.tambahVendor(nama, kategori, harga);
        katalog.ubahDetailVendor(id, detail);
        katalog.ubahTingkatManual(id, manual);
        if (!terapkanKatalog(id, res)) { katalog.hapusVendor(id); return; }
        kirim(res, 201, {{"status", "berhasil"}, {"id", id}});
    });

    svr.Put(R"(/api/vendors/(\d+))", [&](const httplib::Request& req, httplib::Response& res) {
        int id = idDariUrl(req);
        std::lock_guard<std::mutex> g(kunci);
        if (!wajibAdmin(req, res)) return;
        std::string nama; Kategori kategori = Kategori::WO; long long harga = 0;
        DetailVendor detail; std::optional<Tingkat> manual;
        if (!bacaVendor(req, res, nama, kategori, harga, detail, manual)) return;
        const Vendor* lama = katalog.getVendorById(id);
        if (!lama) { gagal(res, 404, "tidak_ditemukan", "Vendor tidak ditemukan."); return; }
        // Nama, kategori, dan harga sudah tercatat di budget pengguna yang memilihnya, jadi terkunci.
        // Lokasi, kontak, deskripsi, kisaran harga, dan tingkat tidak memengaruhi budget dan tetap bisa diubah.
        bool dataInti = nama != lama->getNama() || kategori != lama->getKategori() || harga != lama->getHarga();
        if (dataInti && adaYangMemilih(id)) {
            gagal(res, 409, "vendor_sedang_dipilih",
                  "Vendor ini sedang dipilih pengguna, jadi nama, kategori, dan harganya tidak bisa diubah "
                  "(lokasi, kontak, deskripsi, dan tingkat masih bisa).");
            return;
        }
        Vendor cadangan = *lama;
        if (dataInti) katalog.ubahVendor(id, nama, kategori, harga);
        katalog.ubahDetailVendor(id, detail);
        katalog.ubahTingkatManual(id, manual);
        if (!terapkanKatalog(id, res)) {
            katalog.ubahVendor(id, cadangan.getNama(), cadangan.getKategori(), cadangan.getHarga());
            katalog.ubahDetailVendor(id, cadangan.getDetail());
            katalog.ubahTingkatManual(id, cadangan.getTingkatManual());
        } else {
            kirim(res, 200, {{"status", "berhasil"}});
        }
    });

    svr.Delete(R"(/api/vendors/(\d+))", [&](const httplib::Request& req, httplib::Response& res) {
        int id = idDariUrl(req);
        std::lock_guard<std::mutex> g(kunci);
        if (!wajibAdmin(req, res)) return;
        const Vendor* v = katalog.getVendorById(id);
        if (!v) { gagal(res, 404, "tidak_ditemukan", "Vendor tidak ditemukan."); return; }
        if (adaYangMemilih(id)) {
            gagal(res, 409, "vendor_sedang_dipilih", "Vendor ini sedang dipilih pengguna, jadi tidak bisa dihapus.");
            return;
        }
        std::string fotoLama = v->getFoto();
        if (db && !db->hapusVendorKatalog(id)) {
            gagal(res, 500, "gagal_simpan", "Vendor gagal dihapus: " + db->pesanError());
            return;
        }
        katalog.hapusVendor(id);
        for (auto& p : rencana) p.second.hapusVendor(id);
        hapusFotoUpload(fotoLama);
        kirim(res, 200, {{"status", "berhasil"}});
    });

    // Admin: unggah foto vendor (multipart/form-data, field "foto"; JPG/PNG/WEBP/GIF, maks 2 MB)
    svr.Post(R"(/api/vendors/(\d+)/foto)", [&](const httplib::Request& req, httplib::Response& res) {
        int id = idDariUrl(req);
        std::lock_guard<std::mutex> g(kunci);
        if (!wajibAdmin(req, res)) return;
        const Vendor* v = katalog.getVendorById(id);
        if (!v) { gagal(res, 404, "tidak_ditemukan", "Vendor tidak ditemukan."); return; }
        if (!req.form.has_file("foto")) { gagal(res, 400, "foto_kosong", "Pilih file foto terlebih dahulu."); return; }
        const std::string& isi = req.form.get_file("foto").content;
        if (isi.empty() || isi.size() > MAKS_UKURAN_FOTO) {
            gagal(res, 400, "ukuran_foto_tidak_valid", "Ukuran foto harus antara 1 byte dan 2 MB.");
            return;
        }
        std::string ekstensi = ekstensiGambar(isi);
        if (ekstensi.empty()) {
            gagal(res, 400, "format_foto_tidak_valid", "Foto harus berformat JPG, PNG, WEBP, atau GIF.");
            return;
        }

        std::error_code ec;
        std::filesystem::create_directories(std::filesystem::path(FOLDER_PUBLIC) / FOLDER_UPLOAD, ec);
        // Nama file memakai waktu agar browser tidak menampilkan foto lama dari cache
        std::string fotoBaru = std::string(FOLDER_UPLOAD) + "/vendor-" + std::to_string(id) + "-" +
                               std::to_string(std::time(nullptr)) + "." + ekstensi;
        std::ofstream file(std::filesystem::path(FOLDER_PUBLIC) / fotoBaru, std::ios::binary);
        if (!file || !file.write(isi.data(), static_cast<std::streamsize>(isi.size()))) {
            gagal(res, 500, "gagal_simpan_foto", "Foto gagal disimpan di server.");
            return;
        }
        file.close();

        std::string fotoLama = v->getFoto();
        katalog.ubahFotoVendor(id, fotoBaru);
        if (!terapkanKatalog(id, res)) {
            katalog.ubahFotoVendor(id, fotoLama);
            hapusFotoUpload(fotoBaru);
            return;
        }
        if (fotoLama != fotoBaru) hapusFotoUpload(fotoLama);
        kirim(res, 200, {{"status", "berhasil"}, {"foto", fotoBaru}});
    });

    // Admin: kembalikan foto vendor ke gambar bawaan kategori
    svr.Delete(R"(/api/vendors/(\d+)/foto)", [&](const httplib::Request& req, httplib::Response& res) {
        int id = idDariUrl(req);
        std::lock_guard<std::mutex> g(kunci);
        if (!wajibAdmin(req, res)) return;
        const Vendor* v = katalog.getVendorById(id);
        if (!v) { gagal(res, 404, "tidak_ditemukan", "Vendor tidak ditemukan."); return; }
        std::string fotoLama = v->getFoto();
        katalog.ubahFotoVendor(id, "");
        if (!terapkanKatalog(id, res)) { katalog.ubahFotoVendor(id, fotoLama); return; }
        hapusFotoUpload(fotoLama);
        kirim(res, 200, {{"status", "berhasil"}});
    });

    // ================================================================ Checklist
    svr.Get("/api/checklist", [&](const httplib::Request& req, httplib::Response& res) {
        std::string status = req.has_param("status") ? req.get_param_value("status") : "semua";
        if (status != "semua" && status != "selesai" && status != "pending") {
            gagal(res, 400, "status_tidak_valid", "Status harus semua, selesai, atau pending.");
            return;
        }
        std::lock_guard<std::mutex> g(kunci);
        int uid = 0; WeddingPlan* p = planSaya(req, res, uid); if (!p) return;
        json tugas = json::array(), otomatis = json::array();
        for (const auto& t : p->getTask()) {
            if (status == "selesai" && !t.isSelesai()) continue;
            if (status == "pending" && t.isSelesai()) continue;
            tugas.push_back(taskKeJson(t));
        }
        for (const auto& t : ChecklistOtomatis::bangun(*p)) {
            if (status == "selesai" && !t.selesai) continue;
            if (status == "pending" && t.selesai) continue;
            otomatis.push_back(tugasOtomatisKeJson(t));
        }
        // total/selesai/sisa = gabungan tugas otomatis (dari alur) dan tugas manual
        int total = ChecklistOtomatis::jumlahTotal(*p), selesai = ChecklistOtomatis::jumlahSelesai(*p);
        kirim(res, 200, {{"total", total}, {"selesai", selesai}, {"sisa", total - selesai},
                         {"otomatis", otomatis}, {"tugas", tugas}});
    });

    svr.Post("/api/checklist", [&](const httplib::Request& req, httplib::Response& res) {
        json b; if (!bacaJson(req, res, b)) return;
        Kategori k = Kategori::WO;
        std::string judul = teksRapi(b, "judul"), tenggat = teks(b, "tenggat");
        if (judul.empty()) { gagal(res, 400, "data_kosong", "Judul wajib diisi."); return; }
        if (!panjangOk(res, judul, 200, "Judul")) return;
        if (!kategoriDariString(teks(b, "kategori"), k)) {
            gagal(res, 400, "kategori_tidak_valid", "Kategori tidak dikenal.");
            return;
        }
        if (!tenggat.empty() && !tanggalValid(tenggat)) {
            gagal(res, 400, "tanggal_tidak_valid", "Tenggat harus berformat YYYY-MM-DD.");
            return;
        }
        std::lock_guard<std::mutex> g(kunci);
        int uid = 0; WeddingPlan* p = planSaya(req, res, uid); if (!p) return;
        int id = p->tambahTask(judul, k, tenggat);
        if (db && !simpanOk(db->simpanChecklist(uid, *p), uid, res)) return;
        kirim(res, 201, {{"status", "berhasil"}, {"id", id}});
    });

    svr.Post(R"(/api/checklist/(\d+)/selesai)", [&](const httplib::Request& req, httplib::Response& res) {
        int id = idDariUrl(req);
        std::lock_guard<std::mutex> g(kunci);
        int uid = 0; WeddingPlan* p = planSaya(req, res, uid); if (!p) return;
        if (!p->selesaikanTask(id)) {
            gagal(res, 400, "tidak_ditemukan_atau_sudah_selesai", "Gagal menandai tugas.");
            return;
        }
        if (db && !simpanOk(db->simpanChecklist(uid, *p), uid, res)) return;
        kirim(res, 200, {{"status", "berhasil"}, {"progressPersen", persen(p->persenProgress())}});
    });

    svr.Post(R"(/api/checklist/(\d+)/batal-selesai)", [&](const httplib::Request& req, httplib::Response& res) {
        int id = idDariUrl(req);
        std::lock_guard<std::mutex> g(kunci);
        int uid = 0; WeddingPlan* p = planSaya(req, res, uid); if (!p) return;
        if (!p->batalSelesaiTask(id)) {
            gagal(res, 400, "tidak_ditemukan_atau_belum_selesai", "Gagal membatalkan penyelesaian tugas.");
            return;
        }
        if (db && !simpanOk(db->simpanChecklist(uid, *p), uid, res)) return;
        kirim(res, 200, {{"status", "berhasil"}, {"progressPersen", persen(p->persenProgress())}});
    });

    svr.Delete(R"(/api/checklist/(\d+))", [&](const httplib::Request& req, httplib::Response& res) {
        int id = idDariUrl(req);
        std::lock_guard<std::mutex> g(kunci);
        int uid = 0; WeddingPlan* p = planSaya(req, res, uid); if (!p) return;
        if (!p->hapusTask(id)) { gagal(res, 404, "tidak_ditemukan", "Tugas tidak ditemukan."); return; }
        if (db && !simpanOk(db->simpanChecklist(uid, *p), uid, res)) return;
        kirim(res, 200, {{"status", "berhasil"}});
    });

    // ================================================================ Timeline
    svr.Get("/api/timeline", [&](const httplib::Request& req, httplib::Response& res) {
        // Parameter opsional ?tanggalAcuan=YYYY-MM-DD untuk mensimulasikan "hari ini" (berguna saat demo)
        std::string hariIni = tanggalHariIni();
        if (req.has_param("tanggalAcuan")) {
            hariIni = req.get_param_value("tanggalAcuan");
            if (!tanggalValid(hariIni)) {
                gagal(res, 400, "tanggal_tidak_valid", "tanggalAcuan harus berformat YYYY-MM-DD.");
                return;
            }
        }
        std::lock_guard<std::mutex> g(kunci);
        int uid = 0; WeddingPlan* p = planSaya(req, res, uid); if (!p) return;
        json daftar = json::array();
        for (const auto& e : TimelineGenerator::bangun(*p, hariIni)) daftar.push_back(eventKeJson(e));
        kirim(res, 200, daftar);
    });

    // Event manual (tombol "+ Tambah Event"); ikut digabung ke timeline otomatis
    svr.Post("/api/timeline", [&](const httplib::Request& req, httplib::Response& res) {
        json b; if (!bacaJson(req, res, b)) return;
        std::string judul = teksRapi(b, "judul"), tanggal = teks(b, "tanggal"), label = teksRapi(b, "label");
        if (judul.empty()) { gagal(res, 400, "data_kosong", "Judul event wajib diisi."); return; }
        if (!tanggalValid(tanggal)) {
            gagal(res, 400, "tanggal_tidak_valid", "Tanggal event wajib diisi (YYYY-MM-DD).");
            return;
        }
        if (!panjangOk(res, judul, 200, "Judul event") || !panjangOk(res, label, 50, "Label")) return;
        if (label.empty()) label = "Event";
        std::lock_guard<std::mutex> g(kunci);
        int uid = 0; WeddingPlan* p = planSaya(req, res, uid); if (!p) return;
        int id = p->tambahEvent(judul, tanggal, label);
        if (db && !simpanOk(db->simpanTimeline(uid, *p), uid, res)) return;
        kirim(res, 201, {{"status", "berhasil"}, {"id", id}});
    });

    svr.Delete(R"(/api/timeline/(\d+))", [&](const httplib::Request& req, httplib::Response& res) {
        int id = idDariUrl(req);
        std::lock_guard<std::mutex> g(kunci);
        int uid = 0; WeddingPlan* p = planSaya(req, res, uid); if (!p) return;
        if (!p->hapusEvent(id)) { gagal(res, 404, "tidak_ditemukan", "Event manual tidak ditemukan."); return; }
        if (db && !simpanOk(db->simpanTimeline(uid, *p), uid, res)) return;
        kirim(res, 200, {{"status", "berhasil"}});
    });

    // ================================================================ Budget
    svr.Get("/api/budget", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> g(kunci);
        int uid = 0; WeddingPlan* p = planSaya(req, res, uid); if (!p) return;
        const Budget& b = p->getBudget();
        json perKategori = json::array(), pengeluaran = json::array();
        for (int i = 0; i < JUMLAH_KATEGORI; ++i) {
            Kategori k = kategoriDariIndeks(i);
            long long jml = b.totalPerKategori(k);
            if (jml > 0) perKategori.push_back({{"kategori", kategoriKeString(k)}, {"jumlah", jml}});
        }
        for (const auto& e : b.getPengeluaran()) pengeluaran.push_back(expenseKeJson(e));
        const KebijakanTingkat& kb = katalog.getKebijakan();
        kirim(res, 200, {{"total", b.getTotal()}, {"terpakai", b.totalTerpakai()},
                         {"sisa", b.sisa()}, {"persenTerpakai", persen(b.persenTerpakai())},
                         {"perKategori", perKategori}, {"pengeluaran", pengeluaran},
                         {"tingkatAnggaran", tingkatAnggaranJson(katalog, b.getTotal())},
                         {"batasAnggaran", {{"hemat", kb.batasAnggaranHemat()},
                                            {"menengah", kb.batasAnggaranMenengah()}}}});
    });

    svr.Put("/api/budget", [&](const httplib::Request& req, httplib::Response& res) {
        json b; if (!bacaJson(req, res, b)) return;
        if (!b.contains("total") || !b["total"].is_number_integer() || b["total"].get<long long>() < 0 ||
            b["total"].get<long long>() > 10000000000000LL) {
            gagal(res, 400, "total_tidak_valid", "Total harus bilangan bulat 0 atau lebih dan tidak lebih dari Rp10 triliun.");
            return;
        }
        std::lock_guard<std::mutex> g(kunci);
        int uid = 0; WeddingPlan* p = planSaya(req, res, uid); if (!p) return;
        if (!p->getBudget().setTotal(b["total"].get<long long>())) {
            gagal(res, 400, "total_terlalu_kecil", "Total lebih kecil dari yang sudah terpakai.");
            return;
        }
        if (db && !simpanOk(db->simpanInfo(uid, *p), uid, res)) return;
        kirim(res, 200, {{"status", "berhasil"}});
    });

    // Pengeluaran manual (tombol "+ Tambah Pengeluaran")
    svr.Post("/api/budget/pengeluaran", [&](const httplib::Request& req, httplib::Response& res) {
        json b; if (!bacaJson(req, res, b)) return;
        std::string deskripsi = teksRapi(b, "deskripsi");
        Kategori k = Kategori::WO;
        if (deskripsi.empty()) { gagal(res, 400, "data_kosong", "Keterangan pengeluaran wajib diisi."); return; }
        if (!panjangOk(res, deskripsi, 200, "Keterangan")) return;
        if (!kategoriDariString(teks(b, "kategori"), k)) {
            gagal(res, 400, "kategori_tidak_valid", "Kategori tidak dikenal.");
            return;
        }
        if (!b.contains("jumlah") || !b["jumlah"].is_number_integer() || b["jumlah"].get<long long>() <= 0) {
            gagal(res, 400, "jumlah_tidak_valid", "Jumlah harus bilangan bulat lebih dari 0.");
            return;
        }
        std::lock_guard<std::mutex> g(kunci);
        int uid = 0; WeddingPlan* p = planSaya(req, res, uid); if (!p) return;
        int id = p->getBudget().tambahPengeluaran(deskripsi, k, b["jumlah"].get<long long>());
        if (id == 0) { gagal(res, 400, "budget_kurang", "Jumlah melebihi sisa budget."); return; }
        if (db && !simpanOk(db->simpanPilihanDanPengeluaran(uid, *p), uid, res)) return;
        kirim(res, 201, {{"status", "berhasil"}, {"id", id}});
    });

    svr.Delete(R"(/api/budget/pengeluaran/(\d+))", [&](const httplib::Request& req, httplib::Response& res) {
        int id = idDariUrl(req);
        std::lock_guard<std::mutex> g(kunci);
        int uid = 0; WeddingPlan* p = planSaya(req, res, uid); if (!p) return;
        using H = Budget::HasilHapus;
        switch (p->getBudget().hapusPengeluaran(id)) {
            case H::Berhasil:
                if (db && !simpanOk(db->simpanPilihanDanPengeluaran(uid, *p), uid, res)) return;
                kirim(res, 200, {{"status", "berhasil"}});
                break;
            case H::TidakDitemukan: gagal(res, 404, "tidak_ditemukan", "Pengeluaran tidak ditemukan."); break;
            case H::DariVendor: gagal(res, 400, "pengeluaran_vendor", "Pengeluaran vendor dihapus dengan membatalkan pilihan vendornya."); break;
        }
    });

    // ================================================================ Reports
    svr.Get("/api/reports", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> g(kunci);
        int uid = 0; WeddingPlan* p = planSaya(req, res, uid); if (!p) return;
        const Budget& b = p->getBudget();
        json vendor = json::array(), perKategori = json::array();
        for (int i = 0; i < JUMLAH_KATEGORI; ++i) {
            Kategori k = kategoriDariIndeks(i);
            for (const auto& v : p->getVendor())
                if (v.isDipilih() && v.getKategori() == k)
                    vendor.push_back({{"nama", v.getNama()}, {"kategori", kategoriKeString(k)},
                                      {"tingkat", tingkatKeString(katalog.tingkatVendor(v))},
                                      {"harga", v.getHarga()}, {"waktuPilih", v.getWaktuPilih()}});
            if (b.totalPerKategori(k) > 0)
                perKategori.push_back({{"kategori", kategoriKeString(k)}, {"jumlah", b.totalPerKategori(k)}});
        }
        kirim(res, 200, {
            {"pasangan", p->getNamaPasangan()}, {"tanggal", p->getTanggal()},
            {"tingkatAnggaran", tingkatAnggaranJson(katalog, b.getTotal())},
            {"vendorDipilih", vendor}, {"perKategori", perKategori},
            {"kategoriTerisi", jumlahKategoriTerisi(*p)}, {"jumlahKategori", JUMLAH_KATEGORI},
            {"budget", {{"total", b.getTotal()}, {"terpakai", b.totalTerpakai()},
                        {"sisa", b.sisa()}, {"persenTerpakai", persen(b.persenTerpakai())}}},
            {"vendor", {{"dipilih", p->jumlahVendorDipilih()}, {"total", p->jumlahVendor()}}},
            {"checklist", {{"selesai", ChecklistOtomatis::jumlahSelesai(*p)},
                           {"total", ChecklistOtomatis::jumlahTotal(*p)}}},
            {"persiapanPersen", persen(ChecklistOtomatis::persenProgress(*p))},
            {"status", ChecklistOtomatis::persenProgress(*p) >= 50 ? "Persiapan berjalan dengan baik"
                                                                  : "Persiapan masih perlu dipercepat"}});
    });

    // Laporan disimpan ke file teks (ofstream), lalu dibaca lagi (ifstream) dan dikirim sebagai unduhan
    svr.Get("/api/reports/export", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> g(kunci);
        int uid = 0; WeddingPlan* p = planSaya(req, res, uid); if (!p) return;
        std::error_code ec;
        std::filesystem::create_directories(FOLDER_LAPORAN, ec);
        std::string path = std::string(FOLDER_LAPORAN) + "/laporan_user_" + std::to_string(uid) + ".txt";
        std::string isi;
        if (!Report(*p).simpanKeFile(path) || !Report::bacaDariFile(path, isi)) {
            gagal(res, 500, "gagal_export", "Laporan gagal dibuat.");
            return;
        }
        res.set_header("Content-Disposition", "attachment; filename=\"laporan_wedora.txt\"");
        res.set_content(isi, "text/plain; charset=utf-8");
    });

    // Laporan Excel (.xlsx) bertabel: disimpan ke file (ofstream biner), dibaca lagi, lalu dikirim
    svr.Get("/api/reports/excel", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> g(kunci);
        int uid = 0; WeddingPlan* p = planSaya(req, res, uid); if (!p) return;
        std::error_code ec;
        std::filesystem::create_directories(FOLDER_LAPORAN, ec);
        std::string path = std::string(FOLDER_LAPORAN) + "/laporan_user_" + std::to_string(uid) + ".xlsx";
        std::string isi;
        if (!Report(*p).simpanKeExcel(path, katalog, &wilayah, tanggalHariIni()) ||
            !Report::bacaDariFile(path, isi)) {
            gagal(res, 500, "gagal_export", "Laporan Excel gagal dibuat.");
            return;
        }
        res.set_header("Content-Disposition", "attachment; filename=\"laporan_wedora.xlsx\"");
        res.set_content(isi, MIME_XLSX);
    });

    // Error handler: pastikan kesalahan tak terduga tetap berbentuk JSON
    svr.set_exception_handler([](const httplib::Request&, httplib::Response& res, std::exception_ptr) {
        res.status = 500;
        res.set_content(R"({"status":"gagal","kode":"server_error","pesan":"Terjadi kesalahan di server."})",
                        "application/json; charset=utf-8");
    });

    std::cout << "Akun admin bawaan: admin@wedora.id / admin123 (ganti lewat Settings)\n";
    std::cout << "WEDORA server berjalan di http://localhost:" << port << "\n" << std::flush;
    if (!svr.listen(ambilEnv("WEDORA_HOST", "0.0.0.0"), port)) {
        std::cerr << "Gagal membuka port " << port << " (mungkin sudah dipakai).\n";
        return 1;
    }
    return 0;
}
