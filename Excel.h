#pragma once
#include <deque>
#include <string>
#include <vector>

// Penulis file Excel (.xlsx) sederhana tanpa library luar.
// File .xlsx sebenarnya arsip ZIP berisi beberapa file XML (format Office Open XML):
//   [Content_Types].xml, _rels/.rels, xl/workbook.xml, xl/styles.xml, xl/worksheets/sheetN.xml, ...
// Kelas di sini menyusun XML-nya lalu membungkusnya menjadi ZIP (tanpa kompresi).

// Gaya sel. Urutannya SAMA dengan daftar <cellXfs> di styles.xml (lihat Excel.cpp).
enum class GayaSel {
    Biasa,          // tanpa format
    Judul,          // judul lembar: tebal, besar, burgundy
    Catatan,        // teks kecil abu-abu miring
    Label,          // teks tebal tanpa garis
    Seksi,          // judul bagian: tebal burgundy
    Header,         // kepala tabel: tebal putih, latar burgundy, bergaris
    Teks,           // isi tabel: teks bergaris
    TeksTengah,     // isi tabel: teks rata tengah bergaris (No, status)
    Angka,          // isi tabel: bilangan #,##0 bergaris
    Rupiah,         // isi tabel: "Rp"#,##0 bergaris
    Persen,         // isi tabel: 0% bergaris (nilai 0.25 = 25%)
    TotalLabel,     // baris total: teks tebal, latar emas pucat
    TotalAngka,     // baris total: bilangan
    TotalRupiah,    // baris total: rupiah
    TotalPersen     // baris total: persen
};

struct SelExcel {
    enum class Jenis { Kosong, Teks, Angka };
    Jenis jenis = Jenis::Kosong;
    std::string teks;
    double angka = 0;
    GayaSel gaya = GayaSel::Biasa;

    static SelExcel kosong(GayaSel gaya = GayaSel::Biasa);
    static SelExcel teksSel(const std::string& isi, GayaSel gaya = GayaSel::Teks);
    static SelExcel angkaSel(double nilai, GayaSel gaya = GayaSel::Angka);
};

// Satu lembar (sheet) berisi baris-baris sel.
class LembarExcel {
private:
    std::string nama;
    std::vector<std::vector<SelExcel>> baris;
    std::vector<double> lebarKolom;          // dalam satuan karakter
    std::vector<std::string> selGabung;      // rentang sel yang digabung, mis. "A1:F1"
    std::vector<int> barisTinggi;            // nomor baris (1-based) yang dibuat lebih tinggi (judul)
public:
    explicit LembarExcel(const std::string& nama);

    const std::string& getNama() const { return nama; }
    int jumlahBaris() const { return static_cast<int>(baris.size()); }

    void setLebarKolom(const std::vector<double>& lebar) { lebarKolom = lebar; }
    void tambahBaris(const std::vector<SelExcel>& isi);
    void barisKosong() { baris.emplace_back(); }
    // Judul yang membentang di 'jumlahKolom' kolom pertama (sel digabung)
    void tambahJudul(const std::string& teks, int jumlahKolom, GayaSel gaya = GayaSel::Judul);
    // Baris kepala tabel (tebal, latar burgundy)
    void tambahHeader(const std::vector<std::string>& judulKolom);
    // Menggabungkan sel di baris terakhir dari kolom 'awal' sampai 'akhir' (0-based)
    void gabungKolom(int awal, int akhir);

    std::string keXml() const;
};

// Buku kerja (workbook) berisi satu atau beberapa lembar.
class BukuExcel {
private:
    std::deque<LembarExcel> lembar;   // deque: referensi lembar lama tetap sah saat lembar baru ditambah
public:
    // Nama lembar dirapikan otomatis (maks 31 karakter, tanpa []:*?/\)
    LembarExcel& tambahLembar(const std::string& nama);
    int jumlahLembar() const { return static_cast<int>(lembar.size()); }

    std::string keBytes() const;                          // isi file .xlsx (biner)
    bool simpanKeFile(const std::string& path) const;     // File I/O: ofstream mode biner
};

// Nama kolom Excel dari indeks 0-based: 0 -> A, 25 -> Z, 26 -> AA
std::string namaKolomExcel(int indeks);
// CRC-32 (dipakai format ZIP); diekspos agar bisa diuji
unsigned long crc32Excel(const std::string& data);

const char* const MIME_XLSX = "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet";
