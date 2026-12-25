#include "Excel.h"
#include <cmath>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <sstream>

namespace {

// ------------------------------------------------------------------ XML
// Teks aman untuk XML: karakter khusus di-escape, karakter kontrol (selain tab/enter) dibuang
std::string escapeXml(const std::string& teks) {
    std::string hasil;
    hasil.reserve(teks.size());
    for (char c : teks) {
        unsigned char u = static_cast<unsigned char>(c);
        switch (c) {
            case '&': hasil += "&amp;"; break;
            case '<': hasil += "&lt;"; break;
            case '>': hasil += "&gt;"; break;
            case '"': hasil += "&quot;"; break;
            case '\'': hasil += "&apos;"; break;
            default:
                if (u < 0x20 && c != '\t' && c != '\n' && c != '\r') break;
                hasil += c;
        }
    }
    return hasil;
}

std::string angkaKeTeks(double nilai) {
    if (std::isnan(nilai) || std::isinf(nilai)) return "0";
    if (std::fabs(nilai) < 1e15 && nilai == std::floor(nilai))
        return std::to_string(static_cast<long long>(nilai));
    std::ostringstream keluar;
    keluar.precision(15);
    keluar << nilai;
    return keluar.str();
}

const char* const XML_AWAL = "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n";
const char* const NS_MAIN = "http://schemas.openxmlformats.org/spreadsheetml/2006/main";
const char* const NS_REL = "http://schemas.openxmlformats.org/officeDocument/2006/relationships";

// Urutan <xf> di bawah ini harus sama dengan enum GayaSel
std::string stylesXml() {
    const std::string garis = "<color rgb=\"FFD9C79A\"/>";
    std::string x = XML_AWAL;
    x += "<styleSheet xmlns=\"" + std::string(NS_MAIN) + "\">"
         "<numFmts count=\"1\"><numFmt numFmtId=\"164\" formatCode=\"&quot;Rp&quot;#,##0\"/></numFmts>"
         "<fonts count=\"6\">"
         "<font><sz val=\"11\"/><color rgb=\"FF2B211F\"/><name val=\"Calibri\"/><family val=\"2\"/></font>"
         "<font><b/><sz val=\"11\"/><color rgb=\"FF2B211F\"/><name val=\"Calibri\"/><family val=\"2\"/></font>"
         "<font><b/><sz val=\"16\"/><color rgb=\"FF7A1F2B\"/><name val=\"Calibri\"/><family val=\"2\"/></font>"
         "<font><b/><sz val=\"11\"/><color rgb=\"FFFFFFFF\"/><name val=\"Calibri\"/><family val=\"2\"/></font>"
         "<font><i/><sz val=\"10\"/><color rgb=\"FF766963\"/><name val=\"Calibri\"/><family val=\"2\"/></font>"
         "<font><b/><sz val=\"12\"/><color rgb=\"FF7A1F2B\"/><name val=\"Calibri\"/><family val=\"2\"/></font>"
         "</fonts>"
         "<fills count=\"4\">"
         "<fill><patternFill patternType=\"none\"/></fill>"
         "<fill><patternFill patternType=\"gray125\"/></fill>"
         "<fill><patternFill patternType=\"solid\"><fgColor rgb=\"FF7A1F2B\"/><bgColor indexed=\"64\"/></patternFill></fill>"
         "<fill><patternFill patternType=\"solid\"><fgColor rgb=\"FFF8F0DC\"/><bgColor indexed=\"64\"/></patternFill></fill>"
         "</fills>"
         "<borders count=\"2\">"
         "<border><left/><right/><top/><bottom/><diagonal/></border>"
         "<border><left style=\"thin\">" + garis + "</left><right style=\"thin\">" + garis +
         "</right><top style=\"thin\">" + garis + "</top><bottom style=\"thin\">" + garis +
         "</bottom><diagonal/></border>"
         "</borders>"
         "<cellStyleXfs count=\"1\"><xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"0\"/></cellStyleXfs>";

    struct Xf { int numFmt, font, fill, border; const char* align; };
    const Xf daftar[] = {
        {0, 0, 0, 0, ""},                                                        // Biasa
        {0, 2, 0, 0, "<alignment vertical=\"center\"/>"},                        // Judul
        {0, 4, 0, 0, ""},                                                        // Catatan
        {0, 1, 0, 0, ""},                                                        // Label
        {0, 5, 0, 0, ""},                                                        // Seksi
        {0, 3, 2, 1, "<alignment horizontal=\"center\" vertical=\"center\" wrapText=\"1\"/>"},  // Header
        {0, 0, 0, 1, "<alignment vertical=\"center\"/>"},                        // Teks
        {0, 0, 0, 1, "<alignment horizontal=\"center\" vertical=\"center\"/>"},  // TeksTengah
        {3, 0, 0, 1, "<alignment vertical=\"center\"/>"},                        // Angka
        {164, 0, 0, 1, "<alignment vertical=\"center\"/>"},                      // Rupiah
        {9, 0, 0, 1, "<alignment vertical=\"center\"/>"},                        // Persen
        {0, 1, 3, 1, "<alignment vertical=\"center\"/>"},                        // TotalLabel
        {3, 1, 3, 1, "<alignment vertical=\"center\"/>"},                        // TotalAngka
        {164, 1, 3, 1, "<alignment vertical=\"center\"/>"},                      // TotalRupiah
        {9, 1, 3, 1, "<alignment vertical=\"center\"/>"},                        // TotalPersen
    };
    x += "<cellXfs count=\"" + std::to_string(sizeof(daftar) / sizeof(daftar[0])) + "\">";
    for (const Xf& f : daftar) {
        x += "<xf numFmtId=\"" + std::to_string(f.numFmt) + "\" fontId=\"" + std::to_string(f.font) +
             "\" fillId=\"" + std::to_string(f.fill) + "\" borderId=\"" + std::to_string(f.border) +
             "\" xfId=\"0\"";
        if (f.numFmt) x += " applyNumberFormat=\"1\"";
        if (f.font) x += " applyFont=\"1\"";
        if (f.fill) x += " applyFill=\"1\"";
        if (f.border) x += " applyBorder=\"1\"";
        std::string align = f.align;
        if (align.empty()) x += "/>";
        else x += " applyAlignment=\"1\">" + align + "</xf>";
    }
    x += "</cellXfs>"
         "<cellStyles count=\"1\"><cellStyle name=\"Normal\" xfId=\"0\" builtinId=\"0\"/></cellStyles>"
         "</styleSheet>";
    return x;
}

// ------------------------------------------------------------------ ZIP (tanpa kompresi)
void tulis16(std::string& keluar, unsigned int nilai) {
    keluar += static_cast<char>(nilai & 0xFF);
    keluar += static_cast<char>((nilai >> 8) & 0xFF);
}

void tulis32(std::string& keluar, unsigned long nilai) {
    for (int i = 0; i < 4; ++i) keluar += static_cast<char>((nilai >> (8 * i)) & 0xFF);
}

struct BerkasZip { std::string nama, isi; };

std::string buatZip(const std::vector<BerkasZip>& berkas) {
    // Waktu dan tanggal format DOS (dipakai header ZIP)
    std::time_t t = std::time(nullptr);
    std::tm lokal = *std::localtime(&t);
    unsigned int jamDos = static_cast<unsigned int>((lokal.tm_hour << 11) | (lokal.tm_min << 5) | (lokal.tm_sec / 2));
    unsigned int tanggalDos = static_cast<unsigned int>(((lokal.tm_year + 1900 - 1980) << 9) |
                                                        ((lokal.tm_mon + 1) << 5) | lokal.tm_mday);
    std::string arsip, direktori;
    for (const auto& b : berkas) {
        unsigned long crc = crc32Excel(b.isi);
        unsigned long posisi = static_cast<unsigned long>(arsip.size());
        unsigned long ukuran = static_cast<unsigned long>(b.isi.size());
        unsigned int panjangNama = static_cast<unsigned int>(b.nama.size());

        tulis32(arsip, 0x04034b50UL);   // local file header
        tulis16(arsip, 20);             // versi yang dibutuhkan (2.0)
        tulis16(arsip, 0);              // flag
        tulis16(arsip, 0);              // metode: 0 = disimpan tanpa kompresi
        tulis16(arsip, jamDos);
        tulis16(arsip, tanggalDos);
        tulis32(arsip, crc);
        tulis32(arsip, ukuran);         // ukuran terkompresi = ukuran asli
        tulis32(arsip, ukuran);
        tulis16(arsip, panjangNama);
        tulis16(arsip, 0);              // panjang extra field
        arsip += b.nama;
        arsip += b.isi;

        tulis32(direktori, 0x02014b50UL);   // central directory header
        tulis16(direktori, 20);             // versi pembuat
        tulis16(direktori, 20);             // versi yang dibutuhkan
        tulis16(direktori, 0);
        tulis16(direktori, 0);
        tulis16(direktori, jamDos);
        tulis16(direktori, tanggalDos);
        tulis32(direktori, crc);
        tulis32(direktori, ukuran);
        tulis32(direktori, ukuran);
        tulis16(direktori, panjangNama);
        tulis16(direktori, 0);              // extra
        tulis16(direktori, 0);              // komentar
        tulis16(direktori, 0);              // nomor disk
        tulis16(direktori, 0);              // atribut internal
        tulis32(direktori, 0);              // atribut eksternal
        tulis32(direktori, posisi);
        direktori += b.nama;
    }
    unsigned long posisiDirektori = static_cast<unsigned long>(arsip.size());
    arsip += direktori;
    tulis32(arsip, 0x06054b50UL);   // end of central directory
    tulis16(arsip, 0);
    tulis16(arsip, 0);
    tulis16(arsip, static_cast<unsigned int>(berkas.size()));
    tulis16(arsip, static_cast<unsigned int>(berkas.size()));
    tulis32(arsip, static_cast<unsigned long>(direktori.size()));
    tulis32(arsip, posisiDirektori);
    tulis16(arsip, 0);
    return arsip;
}

// Nama lembar Excel: maks 31 karakter, tanpa []:*?/\ , tidak boleh kosong
std::string rapikanNamaLembar(const std::string& nama, int nomor) {
    std::string hasil;
    size_t jumlahKarakter = 0;
    for (char c : nama) {
        unsigned char u = static_cast<unsigned char>(c);
        bool awalKarakter = (u & 0xC0) != 0x80;
        if (awalKarakter && jumlahKarakter == 31) break;
        if (awalKarakter) ++jumlahKarakter;
        if (std::string("[]:*?/\\").find(c) != std::string::npos || u < 0x20) c = '-';
        hasil += c;
    }
    if (hasil.empty()) hasil = "Lembar " + std::to_string(nomor);
    return hasil;
}

}  // namespace

// ================================================================== fungsi umum
std::string namaKolomExcel(int indeks) {
    std::string nama;
    for (int n = indeks + 1; n > 0; n = (n - 1) / 26)
        nama.insert(nama.begin(), static_cast<char>('A' + (n - 1) % 26));
    return nama;
}

unsigned long crc32Excel(const std::string& data) {
    static unsigned long tabel[256];
    static bool siap = false;
    if (!siap) {
        for (unsigned long i = 0; i < 256; ++i) {
            unsigned long c = i;
            for (int k = 0; k < 8; ++k) c = (c & 1) ? (0xEDB88320UL ^ (c >> 1)) : (c >> 1);
            tabel[i] = c;
        }
        siap = true;
    }
    unsigned long crc = 0xFFFFFFFFUL;
    for (unsigned char b : data) crc = tabel[(crc ^ b) & 0xFF] ^ (crc >> 8);
    return (crc ^ 0xFFFFFFFFUL) & 0xFFFFFFFFUL;
}

// ================================================================== SelExcel
SelExcel SelExcel::kosong(GayaSel gaya) {
    SelExcel s;
    s.gaya = gaya;
    return s;
}

SelExcel SelExcel::teksSel(const std::string& isi, GayaSel gaya) {
    SelExcel s;
    s.jenis = Jenis::Teks;
    s.teks = isi;
    s.gaya = gaya;
    return s;
}

SelExcel SelExcel::angkaSel(double nilai, GayaSel gaya) {
    SelExcel s;
    s.jenis = Jenis::Angka;
    s.angka = nilai;
    s.gaya = gaya;
    return s;
}

// ================================================================== LembarExcel
LembarExcel::LembarExcel(const std::string& namaLembar) : nama(namaLembar) {}

void LembarExcel::tambahBaris(const std::vector<SelExcel>& isi) { baris.push_back(isi); }

void LembarExcel::tambahJudul(const std::string& teks, int jumlahKolom, GayaSel gaya) {
    baris.push_back({SelExcel::teksSel(teks, gaya)});
    int nomor = jumlahBaris();
    if (jumlahKolom > 1)
        selGabung.push_back("A" + std::to_string(nomor) + ":" + namaKolomExcel(jumlahKolom - 1) +
                            std::to_string(nomor));
    if (gaya == GayaSel::Judul) barisTinggi.push_back(nomor);
}

void LembarExcel::tambahHeader(const std::vector<std::string>& judulKolom) {
    std::vector<SelExcel> isi;
    for (const auto& j : judulKolom) isi.push_back(SelExcel::teksSel(j, GayaSel::Header));
    baris.push_back(isi);
    barisTinggi.push_back(jumlahBaris());
}

void LembarExcel::gabungKolom(int awal, int akhir) {
    if (baris.empty() || akhir <= awal) return;
    std::string nomor = std::to_string(jumlahBaris());
    selGabung.push_back(namaKolomExcel(awal) + nomor + ":" + namaKolomExcel(akhir) + nomor);
}

std::string LembarExcel::keXml() const {
    std::string x = XML_AWAL;
    x += "<worksheet xmlns=\"" + std::string(NS_MAIN) + "\" xmlns:r=\"" + NS_REL + "\">"
         "<sheetPr><pageSetUpPr fitToPage=\"1\"/></sheetPr>"
         "<sheetViews><sheetView workbookViewId=\"0\" showGridLines=\"0\"/></sheetViews>"
         "<sheetFormatPr defaultRowHeight=\"15\"/>";
    if (!lebarKolom.empty()) {
        x += "<cols>";
        for (size_t i = 0; i < lebarKolom.size(); ++i)
            x += "<col min=\"" + std::to_string(i + 1) + "\" max=\"" + std::to_string(i + 1) +
                 "\" width=\"" + angkaKeTeks(lebarKolom[i]) + "\" customWidth=\"1\"/>";
        x += "</cols>";
    }
    x += "<sheetData>";
    for (size_t r = 0; r < baris.size(); ++r) {
        if (baris[r].empty()) continue;   // baris kosong cukup dilewati
        std::string nomor = std::to_string(r + 1);
        bool tinggi = false;
        for (int b : barisTinggi) if (b == static_cast<int>(r + 1)) tinggi = true;
        x += "<row r=\"" + nomor + "\"" + (tinggi ? " ht=\"24\" customHeight=\"1\"" : "") + ">";
        for (size_t c = 0; c < baris[r].size(); ++c) {
            const SelExcel& sel = baris[r][c];
            std::string ref = namaKolomExcel(static_cast<int>(c)) + nomor;
            std::string gaya = std::to_string(static_cast<int>(sel.gaya));
            switch (sel.jenis) {
                case SelExcel::Jenis::Kosong:
                    if (sel.gaya != GayaSel::Biasa) x += "<c r=\"" + ref + "\" s=\"" + gaya + "\"/>";
                    break;
                case SelExcel::Jenis::Teks:
                    x += "<c r=\"" + ref + "\" s=\"" + gaya + "\" t=\"inlineStr\"><is><t xml:space=\"preserve\">" +
                         escapeXml(sel.teks) + "</t></is></c>";
                    break;
                case SelExcel::Jenis::Angka:
                    x += "<c r=\"" + ref + "\" s=\"" + gaya + "\"><v>" + angkaKeTeks(sel.angka) + "</v></c>";
                    break;
            }
        }
        x += "</row>";
    }
    x += "</sheetData>";
    if (!selGabung.empty()) {
        x += "<mergeCells count=\"" + std::to_string(selGabung.size()) + "\">";
        for (const auto& g : selGabung) x += "<mergeCell ref=\"" + g + "\"/>";
        x += "</mergeCells>";
    }
    x += "<pageMargins left=\"0.5\" right=\"0.5\" top=\"0.6\" bottom=\"0.6\" header=\"0.3\" footer=\"0.3\"/>"
         "<pageSetup paperSize=\"9\" orientation=\"landscape\" fitToWidth=\"1\" fitToHeight=\"0\"/>"
         "</worksheet>";
    return x;
}

// ================================================================== BukuExcel
LembarExcel& BukuExcel::tambahLembar(const std::string& nama) {
    std::string bersih = rapikanNamaLembar(nama, jumlahLembar() + 1);
    std::string unik = bersih;
    for (int n = 2;; ++n) {   // nama lembar harus unik dalam satu buku
        bool dipakai = false;
        for (const auto& l : lembar) if (l.getNama() == unik) dipakai = true;
        if (!dipakai) break;
        unik = bersih.substr(0, 26) + " (" + std::to_string(n) + ")";
    }
    lembar.emplace_back(unik);
    return lembar.back();
}

std::string BukuExcel::keBytes() const {
    std::vector<const LembarExcel*> isi;
    LembarExcel cadangan("Lembar 1");   // Excel menolak buku tanpa lembar
    for (const auto& l : lembar) isi.push_back(&l);
    if (isi.empty()) isi.push_back(&cadangan);
    const size_t n = isi.size();

    std::string tipe = XML_AWAL;
    tipe += "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">"
            "<Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/>"
            "<Default Extension=\"xml\" ContentType=\"application/xml\"/>"
            "<Override PartName=\"/xl/workbook.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml\"/>";
    for (size_t i = 1; i <= n; ++i)
        tipe += "<Override PartName=\"/xl/worksheets/sheet" + std::to_string(i) +
                ".xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml\"/>";
    tipe += "<Override PartName=\"/xl/styles.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.styles+xml\"/>"
            "<Override PartName=\"/docProps/core.xml\" ContentType=\"application/vnd.openxmlformats-package.core-properties+xml\"/>"
            "<Override PartName=\"/docProps/app.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.extended-properties+xml\"/>"
            "</Types>";

    std::string rels = XML_AWAL;
    rels += "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
            "<Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument\" Target=\"xl/workbook.xml\"/>"
            "<Relationship Id=\"rId2\" Type=\"http://schemas.openxmlformats.org/package/2006/relationships/metadata/core-properties\" Target=\"docProps/core.xml\"/>"
            "<Relationship Id=\"rId3\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/extended-properties\" Target=\"docProps/app.xml\"/>"
            "</Relationships>";

    std::string workbook = XML_AWAL;
    workbook += "<workbook xmlns=\"" + std::string(NS_MAIN) + "\" xmlns:r=\"" + NS_REL + "\">"
                "<bookViews><workbookView xWindow=\"0\" yWindow=\"0\" windowWidth=\"16000\" windowHeight=\"9000\"/></bookViews><sheets>";
    for (size_t i = 0; i < n; ++i)
        workbook += "<sheet name=\"" + escapeXml(isi[i]->getNama()) + "\" sheetId=\"" + std::to_string(i + 1) +
                    "\" r:id=\"rId" + std::to_string(i + 1) + "\"/>";
    workbook += "</sheets></workbook>";

    std::string workbookRels = XML_AWAL;
    workbookRels += "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">";
    for (size_t i = 1; i <= n; ++i)
        workbookRels += "<Relationship Id=\"rId" + std::to_string(i) +
                        "\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/worksheet\" Target=\"worksheets/sheet" +
                        std::to_string(i) + ".xml\"/>";
    workbookRels += "<Relationship Id=\"rId" + std::to_string(n + 1) +
                    "\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/styles\" Target=\"styles.xml\"/>"
                    "</Relationships>";

    // Waktu dibuat (UTC, format W3CDTF)
    std::time_t t = std::time(nullptr);
    std::tm utc = *std::gmtime(&t);
    char waktu[32];
    std::snprintf(waktu, sizeof(waktu), "%04d-%02d-%02dT%02d:%02d:%02dZ", utc.tm_year + 1900,
                  utc.tm_mon + 1, utc.tm_mday, utc.tm_hour, utc.tm_min, utc.tm_sec);
    std::string core = XML_AWAL;
    core += "<cp:coreProperties xmlns:cp=\"http://schemas.openxmlformats.org/package/2006/metadata/core-properties\" "
            "xmlns:dc=\"http://purl.org/dc/elements/1.1/\" xmlns:dcterms=\"http://purl.org/dc/terms/\" "
            "xmlns:dcmitype=\"http://purl.org/dc/dcmitype/\" xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\">"
            "<dc:title>Laporan WEDORA</dc:title><dc:creator>WEDORA</dc:creator>"
            "<dcterms:created xsi:type=\"dcterms:W3CDTF\">" + std::string(waktu) + "</dcterms:created>"
            "</cp:coreProperties>";
    std::string app = XML_AWAL;
    app += "<Properties xmlns=\"http://schemas.openxmlformats.org/officeDocument/2006/extended-properties\">"
           "<Application>WEDORA</Application></Properties>";

    std::vector<BerkasZip> berkas = {
        {"[Content_Types].xml", tipe},
        {"_rels/.rels", rels},
        {"docProps/core.xml", core},
        {"docProps/app.xml", app},
        {"xl/workbook.xml", workbook},
        {"xl/_rels/workbook.xml.rels", workbookRels},
        {"xl/styles.xml", stylesXml()},
    };
    for (size_t i = 0; i < n; ++i)
        berkas.push_back({"xl/worksheets/sheet" + std::to_string(i + 1) + ".xml", isi[i]->keXml()});
    return buatZip(berkas);
}

bool BukuExcel::simpanKeFile(const std::string& path) const {
    std::ofstream file(path, std::ios::binary);
    if (!file) return false;
    std::string isi = keBytes();
    file.write(isi.data(), static_cast<std::streamsize>(isi.size()));
    return static_cast<bool>(file);
}
