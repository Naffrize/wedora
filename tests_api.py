#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Skrip pengujian API WEDORA (jalankan saat server berjalan, bawaan http://localhost:8080).

Cara pakai:
    pip install requests      # jika belum ada
    python tests_api.py

Catatan: pengujian "login terkunci" memakai email khayal supaya akun admin tidak terkunci.
"""
import sys
import requests

BASE = "http://localhost:8080"
ADMIN_EMAIL = "admin@wedora.id"
ADMIN_PASS = "admin123"

lulus = 0
gagal = 0


def cek(nama, kondisi):
    global lulus, gagal
    print(("[LULUS] " if kondisi else "[GAGAL] ") + nama)
    if kondisi:
        lulus += 1
    else:
        gagal += 1


def api(path, method="GET", token=None, body=None):
    headers = {}
    if token:
        headers["Authorization"] = "Bearer " + token
    kwargs = {"headers": headers}
    if body is not None:
        kwargs["json"] = body
    r = requests.request(method, BASE + path, timeout=10, **kwargs)
    try:
        data = r.json()
    except Exception:
        data = {}
    return r.status_code, data


def main():
    # ---------- Register & validasi password ----------
    st, d = api("/api/register", "POST", body={
        "nama": "Penguji API", "email": "api.test@wedora.id",
        "password": "pendek", "konfirmasi": "pendek"})
    cek("Register password pendek ditolak (400)", st == 400)

    st, d = api("/api/register", "POST", body={
        "nama": "Penguji API", "email": "api.test2@wedora.id",
        "password": "tanpaangka", "konfirmasi": "tanpaangka"})
    cek("Register password tanpa angka ditolak (400)", st == 400)

    st, d = api("/api/register", "POST", body={
        "nama": "Penguji API", "email": "api.test3@wedora.id",
        "password": "rahasia123", "konfirmasi": "rahasia123"})
    cek("Register password valid diterima (201)", st == 201)

    # ---------- Login ----------
    st, d = api("/api/login", "POST", body={"email": ADMIN_EMAIL, "password": ADMIN_PASS})
    cek("Login admin berhasil (200)", st == 200 and "token" in d)
    token = d.get("token", "")

    st, d = api("/api/login", "POST", body={"email": ADMIN_EMAIL, "password": "salah"})
    cek("Login password salah ditolak (401)", st == 401)

    # ---------- Login terkunci setelah 5x salah ----------
    email_khayal = "tidak-ada@wedora.id"
    terkunci = False
    for _ in range(5):
        st, d = api("/api/login", "POST", body={"email": email_khayal, "password": "salah"})
        if st == 429:
            terkunci = True
            break
    cek("Login dikunci (429) setelah 5x gagal", terkunci)

    # ---------- Batas harga (semua role) ----------
    st, d = api("/api/batas-harga", token=token)
    cek("GET /api/batas-harga 9 kategori", st == 200 and len(d) == 9)

    # ---------- Vendor memuat tingkat ----------
    st, d = api("/api/vendors", token=token)
    cek("GET /api/vendors berisi tingkat & tingkatManual",
        st == 200 and (len(d) == 0 or ("tingkat" in d[0] and "tingkatManual" in d[0])))

    # ---------- Timeline memuat idTerkait ----------
    st, d = api("/api/timeline", token=token)
    cek("GET /api/timeline berisi idTerkait",
        st == 200 and (len(d) == 0 or "idTerkait" in d[0]))

    # ---------- Admin: ubah batas harga ----------
    st, d = api("/api/admin/batas-harga", "PUT", token=token,
                body={"kategori": "WO", "batasHemat": 5000000, "batasMenengah": 15000000})
    cek("PUT /api/admin/batas-harga berhasil", st == 200)

    st, d = api("/api/admin/batas-harga", "PUT", token=token,
                body={"kategori": "WO", "batasHemat": 100, "batasMenengah": 50})
    cek("PUT batas-harga tidak valid ditolak (400)", st == 400)

    # ---------- Admin: rekap vendor dipilih ----------
    st, d = api("/api/admin/rekap", token=token)
    cek("GET /api/admin/rekap punya baris + total",
        st == 200 and "baris" in d and "totalPerKategori" in d and "totalPerTingkat" in d)

    # ---------- Akses admin tanpa role ditolak ----------
    st, d = api("/api/login", "POST", body={"email": "api.test3@wedora.id", "password": "rahasia123"})
    token_user = d.get("token", "") if st == 200 else ""
    st2, _ = api("/api/admin/rekap", token=token_user)
    cek("Rekap admin ditolak untuk non-admin (403)", st2 == 403)
    st2, _ = api("/api/admin/rekap/excel", token=token_user)
    cek("Rekap Excel ditolak untuk non-admin (403)", st2 == 403)

    # ---------- Tingkat anggaran pengguna (Low / Medium / High) ----------
    api("/api/budget", "PUT", token=token_user, body={"total": 40000000})
    st, d = api("/api/budget", token=token_user)
    cek("Budget 40 jt tergolong hemat + batas anggaran dikirim",
        st == 200 and d.get("tingkatAnggaran") == "hemat" and "batasAnggaran" in d)
    st, d = api("/api/dashboard", token=token_user)
    cek("Dashboard berisi data alur (tingkatAnggaran, kategoriTerisi)",
        st == 200 and d.get("tingkatAnggaran") == "hemat" and "kategoriTerisi" in d)

    st, d = api("/api/checklist", token=token_user)
    cek("GET /api/checklist berisi 11 tugas otomatis dari alur",
        st == 200 and len(d.get("otomatis", [])) == 11 and d.get("total", 0) >= 11)

    # ---------- Paket vendor ----------
    st, d = api("/api/paket", token=token_user)
    cek("GET /api/paket berisi 3 paket + rekomendasi",
        st == 200 and [p["tingkat"] for p in d.get("paket", [])] == ["hemat", "menengah", "premium"]
        and "rekomendasi" in d)
    st, d2 = api("/api/paket/terapkan", "POST", token=token_user, body={"vendorIds": []})
    cek("Terapkan paket kosong ditolak (400)", st == 400)
    st, d2 = api("/api/paket/terapkan", "POST", token=token_user, body={"vendorIds": ["x"]})
    cek("Terapkan paket dengan id bukan angka ditolak (400)", st == 400)
    hemat = [p for p in d.get("paket", []) if p["tingkat"] == "hemat"]
    ids = [i["vendor"]["id"] for i in (hemat[0]["item"] if hemat else [])
           if i["vendor"] and not i["sudahDipilih"]][:2]
    if ids:
        st, d2 = api("/api/paket/terapkan", "POST", token=token_user, body={"vendorIds": ids})
        cek("Terapkan 2 vendor paket Hemat berhasil", st == 200 and d2.get("jumlah") == 2)
        st, d2 = api("/api/paket/terapkan", "POST", token=token_user, body={"vendorIds": ids[:1]})
        cek("Vendor yang sudah dipilih tidak bisa dipilih lagi (400)", st == 400)
        for i in ids:
            api("/api/vendors/%d/batal" % i, "POST", token=token_user)

    # ---------- Laporan Excel ----------
    for path, nama in (("/api/reports/excel", "laporan_wedora.xlsx"),
                       ("/api/admin/rekap/excel", "rekap_vendor_wedora.xlsx")):
        r = requests.get(BASE + path, headers={"Authorization": "Bearer " + token}, timeout=10)
        cek("GET %s menghasilkan file %s" % (path, nama),
            r.status_code == 200 and r.content[:2] == b"PK" and nama in r.headers.get("Content-Disposition", "")
            and "spreadsheetml" in r.headers.get("Content-Type", ""))

    print("\nHasil: %d lulus, %d gagal" % (lulus, gagal))
    return 0 if gagal == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
