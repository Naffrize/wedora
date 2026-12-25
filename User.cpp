#include "User.h"
#include "Utils.h"

std::string peranKeString(Peran peran) { return peran == Peran::Admin ? "admin" : "user"; }

bool peranDariString(const std::string& teks, Peran& hasil) {
    if (teks == "admin") { hasil = Peran::Admin; return true; }
    if (teks == "user")  { hasil = Peran::Pengguna; return true; }
    return false;
}

User::User(int id, const std::string& nama, const std::string& email,
           const std::string& password, Peran peran)
    : id(id), nama(nama), email(email), password(password), peran(peran) {}

AuthManager::AuthManager() : idBerikutnya(1) {
    daftarUser.emplace_back(idBerikutnya++, "Administrator", "admin@wedora.id",
                            "admin123", Peran::Admin);
}

AuthManager::HasilRegister AuthManager::validasi(const std::string& nama,
        const std::string& email, const std::string& password,
        const std::string& konfirmasi) {
    if (rapikan(nama).empty() || rapikan(email).empty() || password.empty())
        return HasilRegister::DataKosong;
    if (!emailValid(email))
        return HasilRegister::EmailTidakValid;
    if (password != konfirmasi)
        return HasilRegister::PasswordTidakSama;
    if (!passwordValid(password))
        return HasilRegister::PasswordTerlaluPendek;
    return HasilRegister::Berhasil;
}

bool AuthManager::ubahNama(int idUser, const std::string& namaBaru) {
    if (rapikan(namaBaru).empty()) return false;
    for (auto& u : daftarUser)
        if (u.getId() == idUser) { u.setNama(namaBaru); return true; }
    return false;
}

AuthManager::HasilUbahPassword AuthManager::ubahPassword(int idUser, const std::string& lama,
                                                         const std::string& baru) {
    if (!passwordValid(baru)) return HasilUbahPassword::PasswordTerlaluPendek;
    for (auto& u : daftarUser) {
        if (u.getId() != idUser) continue;
        if (!u.cekPassword(lama)) return HasilUbahPassword::PasswordLamaSalah;
        u.setPassword(baru);
        return HasilUbahPassword::Berhasil;
    }
    return HasilUbahPassword::TidakDitemukan;
}

AuthManager::HasilRegister AuthManager::daftar(const std::string& nama,
        const std::string& email, const std::string& password,
        const std::string& konfirmasi) {
    HasilRegister hasil = validasi(nama, email, password, konfirmasi);
    if (hasil != HasilRegister::Berhasil) return hasil;
    for (const auto& u : daftarUser)
        if (u.getEmail() == email) return HasilRegister::EmailSudahTerdaftar;
    daftarUser.emplace_back(idBerikutnya++, nama, email, password, Peran::Pengguna);
    return HasilRegister::Berhasil;
}

const User* AuthManager::masuk(const std::string& email, const std::string& password) const {
    for (const auto& u : daftarUser)
        if (u.getEmail() == email && u.cekPassword(password)) return &u;
    return nullptr;
}

AuthManager::HasilUbahPeran AuthManager::ubahPeran(int idUser, Peran peranBaru) {
    User* sasaran = nullptr;
    int jumlahAdmin = 0;
    for (auto& u : daftarUser) {
        if (u.isAdmin()) ++jumlahAdmin;
        if (u.getId() == idUser) sasaran = &u;
    }
    if (!sasaran) return HasilUbahPeran::TidakDitemukan;
    if (sasaran->isAdmin() && peranBaru == Peran::Pengguna && jumlahAdmin <= 1)
        return HasilUbahPeran::AdminTerakhir;
    sasaran->setPeran(peranBaru);
    return HasilUbahPeran::Berhasil;
}
