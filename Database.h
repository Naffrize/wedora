#pragma once
#include <string>
#include <vector>
#include "WeddingPlan.h"
#include "User.h"
#include "Wilayah.h"

struct st_mysql;   // tipe koneksi MySQL (header mysql hanya dipakai di Database.cpp)

// Lapisan penyimpanan MySQL. Logika bisnis tetap di class PBO (WeddingPlan, Budget, ...);
// kelas ini hanya memuat data saat server mulai dan menyimpan setiap perubahan.
// Katalog vendor dipakai bersama; wedding plan, checklist, timeline, dan budget milik tiap pengguna.
class Database {
public:
    struct Konfigurasi {
        std::string host = "127.0.0.1";
        std::string user = "wedora";
        std::string password = "wedora123";
        std::string nama = "wedora_db";
        unsigned int port = 3306;
    };
    enum class HasilDaftar { Berhasil, EmailSudahTerdaftar, Gagal };

    explicit Database(const Konfigurasi& konfigurasi);
    ~Database();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    bool sambung();
    const std::string& pesanError() const { return error; }

    // ---- Katalog vendor (dikelola admin) ----
    bool muatKatalog(WeddingPlan& katalog);          // hanya daftar vendor yang diisi
    bool simpanVendorKatalog(const Vendor& v);        // tambah atau perbarui satu vendor
    bool hapusVendorKatalog(int id);

    // ---- Batas tingkat harga (global, dipakai semua pengguna) ----
    bool muatBatasHarga(WeddingPlan& katalog);
    bool simpanBatasHarga(const WeddingPlan& katalog);

    // ---- Wilayah (Provinsi -> Kota/Kabupaten -> Kecamatan) ----
    bool muatWilayah(DaftarWilayah& wilayah);
    // Mengembalikan id baru lewat 'idBaru' (AUTO_INCREMENT di database)
    bool simpanKota(int provinsiId, const std::string& nama, const std::string& tipe, int& idBaru);
    bool simpanKecamatan(int kotaId, const std::string& nama, int& idBaru);

    // ---- Data milik satu pengguna ----
    // 'plan' harus sudah berisi salinan katalog; status dipilih diisi dari vendor_dipilih.
    bool muatRencana(int idUser, WeddingPlan& plan);
    bool simpanInfo(int idUser, const WeddingPlan& plan);                // info + total budget
    bool simpanPilihanDanPengeluaran(int idUser, const WeddingPlan& plan);
    bool simpanChecklist(int idUser, const WeddingPlan& plan);
    bool simpanTimeline(int idUser, const WeddingPlan& plan);            // event manual saja

    // ---- Pengguna (password disimpan sebagai SHA-256) ----
    HasilDaftar daftarUser(const std::string& nama, const std::string& email,
                           const std::string& password);
    // Mengisi 'hasil' (id, nama, email, peran) jika email dan password cocok
    bool masukUser(const std::string& email, const std::string& password, User& hasil);
    // true jika password akun dikosongkan oleh 10_migrasi_keamanan.sql (harus daftar ulang)
    bool perluDaftarUlang(const std::string& email);
    bool semuaUser(std::vector<User>& hasil);   // password tidak ikut dimuat
    // Aturan sama dengan AuthManager: admin terakhir tidak boleh diturunkan
    AuthManager::HasilUbahPeran ubahPeran(int idUser, Peran peranBaru);
    bool ubahNama(int idUser, const std::string& namaBaru);
    AuthManager::HasilUbahPassword ubahPassword(int idUser, const std::string& lama,
                                                const std::string& baru);

private:
    Konfigurasi konfig;
    st_mysql* koneksi;
    std::string error;

    bool jalankan(const std::string& sql);
    bool ambil(const std::string& sql, std::vector<std::vector<std::string>>& baris);
    // Menjalankan beberapa perintah dalam satu transaksi (ROLLBACK jika ada yang gagal)
    bool transaksi(const std::vector<std::string>& perintah);
    std::string escape(const std::string& teks);
    std::string kutip(const std::string& teks);            // 'teks' yang sudah di-escape
    std::string tanggalSql(const std::string& tanggal);    // kosong -> NULL
};
