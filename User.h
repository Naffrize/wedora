#pragma once
#include <string>
#include <vector>

// Peran pengguna: Pengguna biasa atau Admin
enum class Peran { Pengguna, Admin };
std::string peranKeString(Peran peran);                       // "user" atau "admin"
bool peranDariString(const std::string& teks, Peran& hasil);  // false jika bukan "user"/"admin"

class User {
private:
    int id;
    std::string nama;
    std::string email;
    std::string password;   // demo saja; di database disimpan sebagai hash SHA-256
    Peran peran;
public:
    User(int id, const std::string& nama, const std::string& email,
         const std::string& password, Peran peran = Peran::Pengguna);

    int getId() const { return id; }
    const std::string& getNama() const { return nama; }
    const std::string& getEmail() const { return email; }
    Peran getPeran() const { return peran; }
    bool isAdmin() const { return peran == Peran::Admin; }
    bool cekPassword(const std::string& input) const { return input == password; }
    void setPeran(Peran peranBaru) { peran = peranBaru; }
    void setNama(const std::string& namaBaru) { nama = namaBaru; }
    void setPassword(const std::string& passwordBaru) { password = passwordBaru; }
};

const size_t PANJANG_PASSWORD_MIN = 8;   // panjang minimum; aturan huruf+angka dicek di passwordValid()

// Mengelola register, login, dan peran (dipakai pada mode tanpa database)
class AuthManager {
private:
    std::vector<User> daftarUser;
    int idBerikutnya;
public:
    enum class HasilRegister { Berhasil, DataKosong, EmailTidakValid,
                               PasswordTidakSama, PasswordTerlaluPendek, EmailSudahTerdaftar };
    enum class HasilUbahPeran { Berhasil, TidakDitemukan, AdminTerakhir, GagalSimpan };
    enum class HasilUbahPassword { Berhasil, TidakDitemukan, PasswordLamaSalah, PasswordTerlaluPendek,
                                   GagalSimpan };

    AuthManager();   // membuat satu akun admin bawaan (admin@wedora.id)

    // Hanya memeriksa isi form (tanpa cek email ganda). Dipakai juga oleh server database.
    static HasilRegister validasi(const std::string& nama, const std::string& email,
                                  const std::string& password, const std::string& konfirmasi);
    HasilRegister daftar(const std::string& nama, const std::string& email,
                         const std::string& password, const std::string& konfirmasi);
    // Mengembalikan pointer ke User jika berhasil, nullptr jika gagal
    const User* masuk(const std::string& email, const std::string& password) const;

    const std::vector<User>& semuaUser() const { return daftarUser; }
    // Aturan: admin terakhir tidak boleh diturunkan menjadi pengguna biasa
    HasilUbahPeran ubahPeran(int idUser, Peran peranBaru);
    bool ubahNama(int idUser, const std::string& namaBaru);   // false jika id tidak ada / nama kosong
    HasilUbahPassword ubahPassword(int idUser, const std::string& lama, const std::string& baru);
};
