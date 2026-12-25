#include "Utils.h"
#include <ctime>
#include <cstdio>
#include <cctype>

std::string kategoriKeString(Kategori k) {
    switch (k) {
        case Kategori::WO:            return "WO";
        case Kategori::Venue:         return "Venue";
        case Kategori::Catering:      return "Catering";
        case Kategori::Decoration:    return "Decoration";
        case Kategori::MUA:           return "MUA";
        case Kategori::BridalAttire:  return "Bridal Attire";
        case Kategori::Documentation: return "Documentation";
        case Kategori::Entertainment: return "Entertainment";
        case Kategori::Invitation:    return "Invitation";
    }
    return "-";
}

Kategori kategoriDariIndeks(int indeks) {
    if (indeks < 0 || indeks >= JUMLAH_KATEGORI) return Kategori::WO;
    return static_cast<Kategori>(indeks);
}

std::string formatRupiah(long long jumlah) {
    bool negatif = jumlah < 0;
    if (negatif) jumlah = -jumlah;
    std::string s = std::to_string(jumlah), hasil;
    int hitung = 0;
    for (int i = static_cast<int>(s.size()) - 1; i >= 0; --i) {
        hasil.insert(hasil.begin(), s[i]);
        if (++hitung % 3 == 0 && i > 0) hasil.insert(hasil.begin(), '.');
    }
    return std::string(negatif ? "-Rp" : "Rp") + hasil;
}

bool kategoriDariString(const std::string& teks, Kategori& hasil) {
    for (int i = 0; i < JUMLAH_KATEGORI; ++i) {
        if (kategoriKeString(kategoriDariIndeks(i)) == teks) {
            hasil = kategoriDariIndeks(i);
            return true;
        }
    }
    return false;
}

bool tanggalValid(const std::string& s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    for (size_t i = 0; i < s.size(); ++i) {
        if (i == 4 || i == 7) continue;
        if (s[i] < '0' || s[i] > '9') return false;
    }
    int tahun = std::stoi(s.substr(0, 4));
    int bulan = std::stoi(s.substr(5, 2));
    int hari  = std::stoi(s.substr(8, 2));
    if (tahun < 1900 || bulan < 1 || bulan > 12 || hari < 1) return false;
    static const int hariPerBulan[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    bool kabisat = (tahun % 4 == 0 && tahun % 100 != 0) || tahun % 400 == 0;
    int maks = hariPerBulan[bulan - 1] + ((bulan == 2 && kabisat) ? 1 : 0);
    return hari <= maks;
}

// Algoritma days_from_civil (Howard Hinnant): akurat untuk semua tanggal kalender Gregorian
long long hariDariTanggal(const std::string& s) {
    int y = std::stoi(s.substr(0, 4));
    unsigned m = static_cast<unsigned>(std::stoi(s.substr(5, 2)));
    unsigned d = static_cast<unsigned>(std::stoi(s.substr(8, 2)));
    y -= m <= 2;
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<long long>(doe) - 719468;
}

std::string tanggalDariHari(long long z) {
    z += 719468;
    const long long era = (z >= 0 ? z : z - 146096) / 146097;
    const unsigned doe = static_cast<unsigned>(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long long y = static_cast<long long>(yoe) + era * 400;
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const unsigned mp = (5 * doy + 2) / 153;
    const unsigned d = doy - (153 * mp + 2) / 5 + 1;
    const unsigned m = mp < 10 ? mp + 3 : mp - 9;
    y += (m <= 2);
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%04lld-%02u-%02u", y, m, d);
    return buf;
}

std::string tambahHari(const std::string& tanggal, int selisih) {
    return tanggalDariHari(hariDariTanggal(tanggal) + selisih);
}

std::string rapikan(const std::string& teks) {
    const char* spasi = " \t\r\n";
    size_t awal = teks.find_first_not_of(spasi);
    if (awal == std::string::npos) return "";
    size_t akhir = teks.find_last_not_of(spasi);
    return teks.substr(awal, akhir - awal + 1);
}

bool emailValid(const std::string& email) {
    if (email.find_first_of(" \t\r\n") != std::string::npos) return false;
    size_t at = email.find('@');
    if (at == std::string::npos || at == 0 || email.find('@', at + 1) != std::string::npos)
        return false;
    std::string domain = email.substr(at + 1);
    size_t titik = domain.find('.');
    return titik != std::string::npos && titik > 0 && domain.back() != '.' &&
           domain.find("..") == std::string::npos;
}

size_t panjangKarakter(const std::string& teks) {
    size_t n = 0;
    for (unsigned char c : teks)
        if ((c & 0xC0) != 0x80) ++n;   // byte awal karakter (bukan byte lanjutan UTF-8)
    return n;
}

bool passwordValid(const std::string& password) {
    if (password.size() < 8) return false;
    bool adaHuruf = false, adaAngka = false;
    for (unsigned char c : password) {
        if (std::isalpha(c)) adaHuruf = true;
        else if (std::isdigit(c)) adaAngka = true;
    }
    return adaHuruf && adaAngka;
}

std::string tanggalHariIni() {
    std::time_t t = std::time(nullptr);
    std::tm lokal = *std::localtime(&t);
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", lokal.tm_year + 1900, lokal.tm_mon + 1, lokal.tm_mday);
    return buf;
}

std::string waktuSekarang() {
    std::time_t t = std::time(nullptr);
    std::tm lokal = *std::localtime(&t);
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d",
                  lokal.tm_year + 1900, lokal.tm_mon + 1, lokal.tm_mday,
                  lokal.tm_hour, lokal.tm_min, lokal.tm_sec);
    return buf;
}
