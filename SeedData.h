#pragma once
#include "WeddingPlan.h"
#include "Wilayah.h"

// Mengisi data contoh sesuai desain Figma (dipakai konsol dan server)
void isiDataContoh(WeddingPlan& p);

// Hanya untuk mode --memori (tanpa database): wilayah contoh dan lokasi 9 vendor contoh.
// Dengan database, wilayah dan lokasi vendor berasal dari tabel wilayah_* dan vendors.
void isiWilayahContoh(DaftarWilayah& w);
void isiLokasiVendorContoh(WeddingPlan& katalog, const DaftarWilayah& w);
