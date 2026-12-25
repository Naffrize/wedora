#pragma once
#include <string>
#include "BaseEntity.h"
#include "Utils.h"

class ChecklistTask : public BaseEntity {
private:
    std::string judul;
    Kategori kategori;
    std::string tenggat;   // contoh: "15 September 2026"
    bool selesai;
public:
    ChecklistTask(int id, const std::string& judul, Kategori kategori,
                  const std::string& tenggat, bool selesai = false);

    const std::string& getJudul() const { return judul; }
    Kategori getKategori() const { return kategori; }
    const std::string& getTenggat() const { return tenggat; }
    bool isSelesai() const { return selesai; }

    void tandaiSelesai()   { selesai = true; }
    void tandaiBelum()     { selesai = false; }

    void tampilkan() const override;
};
