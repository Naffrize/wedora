#include "Database.h"
#include <string>
#include <random>

#if __has_include(<mysql/mysql.h>)
#include <mysql/mysql.h>
#elif __has_include(<mariadb/mysql.h>)
#include <mariadb/mysql.h>
#else
#include <mysql.h>
#endif

namespace {

const int KODE_DUPLIKAT = 1062;   // ER_DUP_ENTRY: email sudah ada

// Mengambil nilai kolom sebagai string ("" jika NULL)
std::string nilai(const std::vector<std::string>& baris, size_t i) {
    return i < baris.size() ? baris[i] : "";
}

// Salt acak (16 karakter heksadesimal) untuk hash password per akun
std::string buatSalt() {
    static std::random_device acak;
    const char* heks = "0123456789abcdef";
    std::string s;
    for (int i = 0; i < 8; ++i) {
        unsigned char b = static_cast<unsigned char>(acak() & 0xFF);
        s += heks[b >> 4];
        s += heks[b & 15];
    }
    return s;
}

}  // namespace

Database::Database(const Konfigurasi& konfigurasi) : konfig(konfigurasi), koneksi(nullptr) {}

Database::~Database() {
    if (koneksi) mysql_close(koneksi);
}

bool Database::sambung() {
    koneksi = mysql_init(nullptr);
    if (!koneksi) { error = "mysql_init gagal"; return false; }

    bool sambungUlang = true;
    mysql_options(koneksi, MYSQL_OPT_RECONNECT, &sambungUlang);

    // Library klien versi baru mewajibkan TLS secara bawaan, padahal database lokal
    // (mis. XAMPP/MariaDB di komputer yang sama) biasanya tidak menyediakannya.
    // Untuk aplikasi lokal ini, TLS tidak diwajibkan. Jika database ada di jaringan lain,
    // aktifkan TLS di server dan hapus dua baris di bawah.
    char tanpaTls = 0;
    mysql_options(koneksi, MYSQL_OPT_SSL_ENFORCE, &tanpaTls);
    mysql_options(koneksi, MYSQL_OPT_SSL_VERIFY_SERVER_CERT, &tanpaTls);
    mysql_options(koneksi, MYSQL_SET_CHARSET_NAME, "utf8mb4");

    if (!mysql_real_connect(koneksi, konfig.host.c_str(), konfig.user.c_str(),
                            konfig.password.c_str(), konfig.nama.c_str(),
                            konfig.port, nullptr, 0)) {
        error = mysql_error(koneksi);
        mysql_close(koneksi);
        koneksi = nullptr;
        return false;
    }
    return true;
}

bool Database::jalankan(const std::string& sql) {
    if (!koneksi) { error = "belum terhubung ke database"; return false; }
    if (mysql_real_query(koneksi, sql.c_str(), static_cast<unsigned long>(sql.size())) != 0) {
        error = mysql_error(koneksi);
        return false;
    }
    return true;
}

bool Database::ambil(const std::string& sql, std::vector<std::vector<std::string>>& baris) {
    baris.clear();
    if (!jalankan(sql)) return false;
    MYSQL_RES* hasil = mysql_store_result(koneksi);
    if (!hasil) { error = mysql_error(koneksi); return false; }
    unsigned int jumlahKolom = mysql_num_fields(hasil);
    while (MYSQL_ROW r = mysql_fetch_row(hasil)) {
        unsigned long* panjang = mysql_fetch_lengths(hasil);
        std::vector<std::string> satu;
        for (unsigned int i = 0; i < jumlahKolom; ++i)
            satu.push_back(r[i] ? std::string(r[i], panjang[i]) : "");
        baris.push_back(satu);
    }
    mysql_free_result(hasil);
    return true;
}

bool Database::transaksi(const std::vector<std::string>& perintah) {
    if (!jalankan("START TRANSACTION")) return false;
    for (const auto& sql : perintah) {
        if (jalankan(sql)) continue;
        std::string pesanAsli = error;
        jalankan("ROLLBACK");
        error = pesanAsli;
        return false;
    }
    return jalankan("COMMIT");
}

// Semua teks dari pengguna di-escape sebelum masuk ke SQL (mencegah SQL injection)
std::string Database::escape(const std::string& teks) {
    std::string keluar(teks.size() * 2 + 1, '\0');
    unsigned long n = mysql_real_escape_string(koneksi, &keluar[0], teks.c_str(),
                                               static_cast<unsigned long>(teks.size()));
    keluar.resize(n);
    return keluar;
}

std::string Database::kutip(const std::string& teks) { return "'" + escape(teks) + "'"; }

std::string Database::tanggalSql(const std::string& tanggal) {
    return tanggal.empty() ? "NULL" : kutip(tanggal);
}

// -------------------------------------------------------------- katalog
namespace {
// Id wilayah 0 (= belum diatur) disimpan sebagai NULL
std::string idAtauNull(int id) { return id > 0 ? std::to_string(id) : "NULL"; }
}  // namespace

bool Database::muatKatalog(WeddingPlan& katalog) {
    std::vector<std::vector<std::string>> baris;
    if (!ambil("SELECT id, nama, kategori, harga, foto, harga_maks, deskripsi, telepon, "
               "IFNULL(provinsi_id,0), IFNULL(kota_id,0), IFNULL(kecamatan_id,0), alamat, "
               "IFNULL(tingkat_manual,'') "
               "FROM vendors ORDER BY id", baris))
        return false;
    for (const auto& r : baris) {
        Kategori k = Kategori::WO;
        kategoriDariString(nilai(r, 2), k);
        DetailVendor d;
        d.hargaMaks = std::stoll(nilai(r, 5));
        d.deskripsi = nilai(r, 6);
        d.telepon = nilai(r, 7);
        d.provinsiId = std::stoi(nilai(r, 8));
        d.kotaId = std::stoi(nilai(r, 9));
        d.kecamatanId = std::stoi(nilai(r, 10));
        d.alamat = nilai(r, 11);
        std::optional<Tingkat> manual;
        Tingkat t = Tingkat::Menengah;
        if (tingkatDariString(nilai(r, 12), t)) manual = t;
        katalog.muatVendor(std::stoi(nilai(r, 0)), nilai(r, 1), k, std::stoll(nilai(r, 3)),
                           false, nilai(r, 4), d, manual);
    }
    return true;
}

bool Database::simpanVendorKatalog(const Vendor& v) {
    const DetailVendor& d = v.getDetail();
    return jalankan(
        "INSERT INTO vendors (id, nama, kategori, harga, harga_maks, foto, deskripsi, telepon, "
        "provinsi_id, kota_id, kecamatan_id, alamat, tingkat_manual) VALUES (" +
        std::to_string(v.getId()) + "," + kutip(v.getNama()) + "," +
        kutip(kategoriKeString(v.getKategori())) + "," + std::to_string(v.getHarga()) + "," +
        std::to_string(d.hargaMaks) + "," + kutip(v.getFoto()) + "," + kutip(d.deskripsi) + "," +
        kutip(d.telepon) + "," + idAtauNull(d.provinsiId) + "," + idAtauNull(d.kotaId) + "," +
        idAtauNull(d.kecamatanId) + "," + kutip(d.alamat) + "," +
        (v.getTingkatManual() ? kutip(tingkatKeString(*v.getTingkatManual())) : std::string("NULL")) +
        ") ON DUPLICATE KEY UPDATE "
        "nama=VALUES(nama), kategori=VALUES(kategori), harga=VALUES(harga), "
        "harga_maks=VALUES(harga_maks), foto=VALUES(foto), deskripsi=VALUES(deskripsi), "
        "telepon=VALUES(telepon), provinsi_id=VALUES(provinsi_id), kota_id=VALUES(kota_id), "
        "kecamatan_id=VALUES(kecamatan_id), alamat=VALUES(alamat), tingkat_manual=VALUES(tingkat_manual)");
}

bool Database::hapusVendorKatalog(int id) {
    return jalankan("DELETE FROM vendors WHERE id=" + std::to_string(id));
}

// -------------------------------------------------------------- batas harga
bool Database::muatBatasHarga(WeddingPlan& katalog) {
    std::vector<std::vector<std::string>> baris;
    if (!ambil("SELECT kategori, batas_hemat, batas_menengah FROM batas_harga", baris)) return false;
    for (const auto& r : baris) {
        Kategori k = Kategori::WO;
        if (kategoriDariString(nilai(r, 0), k))
            katalog.getKebijakan().setBatas(k, std::stoll(nilai(r, 1)), std::stoll(nilai(r, 2)));
    }
    return true;
}

bool Database::simpanBatasHarga(const WeddingPlan& katalog) {
    std::vector<std::string> perintah = {"DELETE FROM batas_harga"};
    std::string isi;
    for (int i = 0; i < JUMLAH_KATEGORI; ++i) {
        Kategori k = kategoriDariIndeks(i);
        const BatasHarga& b = katalog.getKebijakan().getBatas(k);
        isi += (isi.empty() ? "" : ",") +
            ("(" + kutip(kategoriKeString(k)) + "," + std::to_string(b.hemat) + "," +
             std::to_string(b.menengah) + ")");
    }
    if (!isi.empty())
        perintah.push_back("INSERT INTO batas_harga (kategori, batas_hemat, batas_menengah) VALUES " + isi);
    return transaksi(perintah);
}

// -------------------------------------------------------------- wilayah
bool Database::muatWilayah(DaftarWilayah& wilayah) {
    std::vector<std::vector<std::string>> baris;
    if (!ambil("SELECT id, nama FROM wilayah_provinsi ORDER BY nama", baris)) return false;
    for (const auto& r : baris) wilayah.muatProvinsi(std::stoi(nilai(r, 0)), nilai(r, 1));

    if (!ambil("SELECT id, provinsi_id, nama, tipe FROM wilayah_kota ORDER BY nama, tipe", baris)) return false;
    for (const auto& r : baris)
        wilayah.muatKota(std::stoi(nilai(r, 0)), std::stoi(nilai(r, 1)), nilai(r, 2), nilai(r, 3));

    if (!ambil("SELECT id, kota_id, nama FROM wilayah_kecamatan ORDER BY nama", baris)) return false;
    for (const auto& r : baris)
        wilayah.muatKecamatan(std::stoi(nilai(r, 0)), std::stoi(nilai(r, 1)), nilai(r, 2));
    return true;
}

bool Database::simpanKota(int provinsiId, const std::string& nama, const std::string& tipe, int& idBaru) {
    if (!jalankan("INSERT INTO wilayah_kota (provinsi_id, nama, tipe) VALUES (" +
                  std::to_string(provinsiId) + "," + kutip(nama) + "," + kutip(tipe) + ")"))
        return false;
    idBaru = static_cast<int>(mysql_insert_id(koneksi));
    return true;
}

bool Database::simpanKecamatan(int kotaId, const std::string& nama, int& idBaru) {
    if (!jalankan("INSERT INTO wilayah_kecamatan (kota_id, nama) VALUES (" +
                  std::to_string(kotaId) + "," + kutip(nama) + ")"))
        return false;
    idBaru = static_cast<int>(mysql_insert_id(koneksi));
    return true;
}

// ------------------------------------------------------------- rencana
bool Database::muatRencana(int idUser, WeddingPlan& plan) {
    std::vector<std::vector<std::string>> baris;
    const std::string milik = " WHERE user_id=" + std::to_string(idUser);

    if (!ambil("SELECT nama_pasangan, IFNULL(DATE_FORMAT(tanggal,'%Y-%m-%d'),''), lokasi, "
               "jumlah_tamu, konsep, total_budget FROM wedding_plan" + milik, baris))
        return false;
    if (!baris.empty()) {
        const auto& r = baris[0];
        plan.setInfo(nilai(r, 0), nilai(r, 1), nilai(r, 2), std::stoi(nilai(r, 3)), nilai(r, 4));
        plan.getBudget().setTotal(std::stoll(nilai(r, 5)));
    }

    // Pengeluaran dimuat langsung (tanpa cek sisa budget), lalu status vendor ditandai dipilih
    if (!ambil("SELECT id, deskripsi, kategori, jumlah, IFNULL(vendor_id,0) FROM expenses" + milik +
               " ORDER BY id", baris))
        return false;
    for (const auto& r : baris) {
        Kategori k = Kategori::WO;
        kategoriDariString(nilai(r, 2), k);
        plan.getBudget().muatPengeluaran(std::stoi(nilai(r, 0)), nilai(r, 1), k,
                                         std::stoll(nilai(r, 3)), std::stoi(nilai(r, 4)));
    }
    if (!ambil("SELECT vendor_id, IFNULL(DATE_FORMAT(waktu_pilih,'%Y-%m-%d %H:%i:%s'),'') "
               "FROM vendor_dipilih" + milik, baris)) return false;
    for (const auto& r : baris) plan.tandaiVendorDipilih(std::stoi(nilai(r, 0)), nilai(r, 1));

    if (!ambil("SELECT id, judul, kategori, IFNULL(DATE_FORMAT(tenggat,'%Y-%m-%d'),''), selesai "
               "FROM checklist_tasks" + milik + " ORDER BY id", baris))
        return false;
    for (const auto& r : baris) {
        Kategori k = Kategori::WO;
        kategoriDariString(nilai(r, 2), k);
        plan.muatTask(std::stoi(nilai(r, 0)), nilai(r, 1), k, nilai(r, 3), nilai(r, 4) == "1");
    }

    if (!ambil("SELECT id, judul, IFNULL(DATE_FORMAT(tanggal,'%Y-%m-%d'),''), label "
               "FROM timeline_events" + milik + " ORDER BY tanggal, id", baris))
        return false;
    for (const auto& r : baris)
        plan.muatEvent(std::stoi(nilai(r, 0)), nilai(r, 1), nilai(r, 2), nilai(r, 3));
    return true;
}

bool Database::simpanInfo(int idUser, const WeddingPlan& plan) {
    return jalankan(
        "INSERT INTO wedding_plan (user_id, nama_pasangan, tanggal, lokasi, jumlah_tamu, konsep, "
        "total_budget) VALUES (" + std::to_string(idUser) + "," + kutip(plan.getNamaPasangan()) + "," +
        tanggalSql(plan.getTanggal()) + "," + kutip(plan.getLokasi()) + "," +
        std::to_string(plan.getJumlahTamu()) + "," + kutip(plan.getKonsep()) + "," +
        std::to_string(plan.getBudget().getTotal()) + ") ON DUPLICATE KEY UPDATE "
        "nama_pasangan=VALUES(nama_pasangan), tanggal=VALUES(tanggal), lokasi=VALUES(lokasi), "
        "jumlah_tamu=VALUES(jumlah_tamu), konsep=VALUES(konsep), total_budget=VALUES(total_budget)");
}

bool Database::simpanPilihanDanPengeluaran(int idUser, const WeddingPlan& plan) {
    const std::string u = std::to_string(idUser);
    std::vector<std::string> perintah = {"DELETE FROM expenses WHERE user_id=" + u,
                                         "DELETE FROM vendor_dipilih WHERE user_id=" + u};

    std::string pilihan;
    for (const auto& v : plan.getVendor())
        if (v.isDipilih()) {
            pilihan += (pilihan.empty() ? "" : ",") +
                ("(" + u + "," + std::to_string(v.getId()) + "," +
                 (v.getWaktuPilih().empty() ? "NOW()" : kutip(v.getWaktuPilih())) + ")");
        }
    if (!pilihan.empty())
        perintah.push_back("INSERT INTO vendor_dipilih (user_id, vendor_id, waktu_pilih) VALUES " + pilihan);

    std::string pengeluaran;
    for (const auto& e : plan.getBudget().getPengeluaran())
        pengeluaran += (pengeluaran.empty() ? "" : ",") +
            ("(" + u + "," + std::to_string(e.getId()) + "," + kutip(e.getDeskripsi()) + "," +
             kutip(kategoriKeString(e.getKategori())) + "," + std::to_string(e.getJumlah()) + "," +
             (e.getVendorId() > 0 ? std::to_string(e.getVendorId()) : "NULL") + ")");
    if (!pengeluaran.empty())
        perintah.push_back("INSERT INTO expenses (user_id, id, deskripsi, kategori, jumlah, vendor_id) "
                           "VALUES " + pengeluaran);
    return transaksi(perintah);
}

bool Database::simpanChecklist(int idUser, const WeddingPlan& plan) {
    const std::string u = std::to_string(idUser);
    std::vector<std::string> perintah = {"DELETE FROM checklist_tasks WHERE user_id=" + u};
    std::string isi;
    for (const auto& t : plan.getTask())
        isi += (isi.empty() ? "" : ",") +
            ("(" + u + "," + std::to_string(t.getId()) + "," + kutip(t.getJudul()) + "," +
             kutip(kategoriKeString(t.getKategori())) + "," + tanggalSql(t.getTenggat()) + "," +
             (t.isSelesai() ? "1" : "0") + ")");
    if (!isi.empty())
        perintah.push_back("INSERT INTO checklist_tasks (user_id, id, judul, kategori, tenggat, selesai) "
                           "VALUES " + isi);
    return transaksi(perintah);
}

bool Database::simpanTimeline(int idUser, const WeddingPlan& plan) {
    const std::string u = std::to_string(idUser);
    std::vector<std::string> perintah = {"DELETE FROM timeline_events WHERE user_id=" + u};
    std::string isi;
    for (const auto& e : plan.getEvent())
        isi += (isi.empty() ? "" : ",") +
            ("(" + u + "," + std::to_string(e.getId()) + "," + kutip(e.getJudul()) + "," +
             tanggalSql(e.getTanggal()) + "," + kutip(e.getLabel()) + ")");
    if (!isi.empty())
        perintah.push_back("INSERT INTO timeline_events (user_id, id, judul, tanggal, label) VALUES " + isi);
    return transaksi(perintah);
}

// ------------------------------------------------------------ pengguna
Database::HasilDaftar Database::daftarUser(const std::string& nama, const std::string& email,
                                           const std::string& password) {
    std::string salt = buatSalt();
    std::string sql = "INSERT INTO users (nama, email, password_hash, salt) VALUES (" + kutip(nama) +
                      "," + kutip(email) + ",SHA2(CONCAT(" + kutip(salt) + "," + kutip(password) + "),256)," +
                      kutip(salt) + ")";
    if (jalankan(sql)) return HasilDaftar::Berhasil;
    if (!koneksi || mysql_errno(koneksi) != KODE_DUPLIKAT) return HasilDaftar::Gagal;
    // Email sudah ada. Akun yang password-nya dikosongkan oleh 10_migrasi_keamanan.sql boleh
    // didaftarkan ulang: password baru dipasang, data wedding plan lamanya tetap miliknya.
    std::string saltBaru = buatSalt();
    if (!jalankan("UPDATE users SET nama=" + kutip(nama) + ", salt=" + kutip(saltBaru) +
                  ", password_hash=SHA2(CONCAT(" + kutip(saltBaru) + "," + kutip(password) + "),256)"
                  " WHERE email=" + kutip(email) + " AND password_hash=''"))
        return HasilDaftar::Gagal;
    return mysql_affected_rows(koneksi) == 1 ? HasilDaftar::Berhasil : HasilDaftar::EmailSudahTerdaftar;
}

bool Database::masukUser(const std::string& email, const std::string& password, User& hasil) {
    std::vector<std::vector<std::string>> baris;
    std::string sql = "SELECT id, nama, email, role FROM users WHERE email=" + kutip(email) +
                      " AND password_hash=SHA2(CONCAT(salt," + kutip(password) + "),256) LIMIT 1";
    if (!ambil(sql, baris) || baris.empty()) return false;
    Peran peran = Peran::Pengguna;
    peranDariString(baris[0][3], peran);
    hasil = User(std::stoi(baris[0][0]), baris[0][1], baris[0][2], "", peran);
    return true;
}

bool Database::perluDaftarUlang(const std::string& email) {
    std::vector<std::vector<std::string>> baris;
    return ambil("SELECT 1 FROM users WHERE email=" + kutip(email) + " AND password_hash='' LIMIT 1", baris) &&
           !baris.empty();
}

bool Database::semuaUser(std::vector<User>& hasil) {
    std::vector<std::vector<std::string>> baris;
    hasil.clear();
    if (!ambil("SELECT id, nama, email, role FROM users ORDER BY id", baris)) return false;
    for (const auto& r : baris) {
        Peran peran = Peran::Pengguna;
        peranDariString(r[3], peran);
        hasil.emplace_back(std::stoi(r[0]), r[1], r[2], "", peran);
    }
    return true;
}

AuthManager::HasilUbahPeran Database::ubahPeran(int idUser, Peran peranBaru) {
    std::vector<std::vector<std::string>> baris;
    if (!ambil("SELECT role FROM users WHERE id=" + std::to_string(idUser), baris))
        return AuthManager::HasilUbahPeran::GagalSimpan;
    if (baris.empty()) return AuthManager::HasilUbahPeran::TidakDitemukan;

    if (baris[0][0] == "admin" && peranBaru == Peran::Pengguna) {
        if (!ambil("SELECT COUNT(*) FROM users WHERE role='admin'", baris))
            return AuthManager::HasilUbahPeran::GagalSimpan;
        if (std::stoi(baris[0][0]) <= 1) return AuthManager::HasilUbahPeran::AdminTerakhir;
    }
    if (!jalankan("UPDATE users SET role=" + kutip(peranKeString(peranBaru)) +
                  " WHERE id=" + std::to_string(idUser)))
        return AuthManager::HasilUbahPeran::GagalSimpan;
    return AuthManager::HasilUbahPeran::Berhasil;
}

bool Database::ubahNama(int idUser, const std::string& namaBaru) {
    return jalankan("UPDATE users SET nama=" + kutip(namaBaru) + " WHERE id=" + std::to_string(idUser));
}

AuthManager::HasilUbahPassword Database::ubahPassword(int idUser, const std::string& lama,
                                                      const std::string& baru) {
    using H = AuthManager::HasilUbahPassword;
    if (!passwordValid(baru)) return H::PasswordTerlaluPendek;
    std::vector<std::vector<std::string>> baris;
    if (!ambil("SELECT password_hash = SHA2(CONCAT(salt," + kutip(lama) + "),256) FROM users WHERE id=" +
               std::to_string(idUser), baris))
        return H::GagalSimpan;
    if (baris.empty()) return H::TidakDitemukan;
    if (baris[0][0] != "1") return H::PasswordLamaSalah;
    if (!jalankan("UPDATE users SET password_hash=SHA2(CONCAT(salt," + kutip(baru) + "),256) WHERE id=" +
                  std::to_string(idUser)))
        return H::GagalSimpan;
    return H::Berhasil;
}
