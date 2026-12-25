#include "TimelineEvent.h"
#include <iostream>

std::string statusKeString(StatusEvent s) {
    switch (s) {
        case StatusEvent::Selesai:   return "selesai";
        case StatusEvent::Terlambat: return "terlambat";
        case StatusEvent::Segera:    return "segera";
        case StatusEvent::Mendatang: return "mendatang";
        case StatusEvent::Terlewat:  return "terlewat";
    }
    return "mendatang";
}

TimelineEvent::TimelineEvent(int id, const std::string& judul, const std::string& tanggal,
                             const std::string& label, const std::string& sumber,
                             StatusEvent status, int idTerkait)
    : BaseEntity(id), judul(judul), tanggal(tanggal), label(label),
      sumber(sumber), status(status), idTerkait(idTerkait) {}

void TimelineEvent::tampilkan() const {
    std::cout << "[" << id << "] " << tanggal << "  " << judul
              << "  (" << label << ", " << sumber << ", " << statusKeString(status) << ")\n";
}
