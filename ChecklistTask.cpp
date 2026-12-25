#include "ChecklistTask.h"
#include <iostream>

ChecklistTask::ChecklistTask(int id, const std::string& judul, Kategori kategori,
                             const std::string& tenggat, bool selesai)
    : BaseEntity(id), judul(judul), kategori(kategori), tenggat(tenggat), selesai(selesai) {}

void ChecklistTask::tampilkan() const {
    std::cout << "[" << id << "] " << (selesai ? "[v] " : "[ ] ") << judul
              << "  | " << kategoriKeString(kategori)
              << " - Due " << tenggat << "\n";
}
