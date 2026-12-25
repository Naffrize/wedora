#pragma once
#include <string>
#include "BaseEntity.h"

// Status sebuah item timeline terhadap tanggal acuan (biasanya hari ini)
enum class StatusEvent { Selesai, Terlambat, Segera, Mendatang, Terlewat };
std::string statusKeString(StatusEvent s);   // "selesai", "terlambat", "segera", "mendatang", "terlewat"

class TimelineEvent : public BaseEntity {
private:
    std::string judul;
    std::string tanggal;
    std::string label;    // contoh: "Venue", "Catering", "Hari H"
    std::string sumber;   // "jadwal" (otomatis dari tanggal pernikahan), "checklist", atau "manual"
    StatusEvent status;
    int idTerkait = 0;    // id tugas checklist untuk item sumber "checklist" (0 = tidak ada)
public:
    TimelineEvent(int id, const std::string& judul, const std::string& tanggal,
                  const std::string& label, const std::string& sumber = "manual",
                  StatusEvent status = StatusEvent::Mendatang, int idTerkait = 0);

    const std::string& getJudul() const { return judul; }
    const std::string& getTanggal() const { return tanggal; }
    const std::string& getLabel() const { return label; }
    const std::string& getSumber() const { return sumber; }
    StatusEvent getStatus() const { return status; }
    int getIdTerkait() const { return idTerkait; }

    void tampilkan() const override;
};
