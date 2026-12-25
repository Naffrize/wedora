#pragma once
#include <string>
#include <vector>
#include "TimelineEvent.h"
#include "WeddingPlan.h"

// Menyusun timeline otomatis dari dua sumber:
//   1. Tanggal pernikahan: jadwal panduan mundur dari hari H (H-180, H-150, ..., H).
//   2. Checklist: setiap tugas yang punya tenggat menjadi satu item.
// Hasilnya diurutkan menurut tanggal. Timeline tidak disimpan, selalu dihitung ulang
// dari data terbaru, sehingga ikut berubah saat tanggal pernikahan, vendor, atau tugas berubah.
class TimelineGenerator {
public:
    static std::vector<TimelineEvent> bangun(const WeddingPlan& plan, const std::string& hariIni);
};
