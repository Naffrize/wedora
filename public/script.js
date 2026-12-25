"use strict";
const $ = (s) => document.querySelector(s);
const h = (value) =>
  String(value ?? "").replace(
    /[&<>"']/g,
    (c) =>
      ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" })[
        c
      ],
  );
const rupiah = (n) =>
  new Intl.NumberFormat("id-ID", {
    style: "currency",
    currency: "IDR",
    maximumFractionDigits: 0,
  }).format(Number(n) || 0);
const percent = (n) => `${Math.round(Number(n) || 0)}%`;
const KATEGORI = [
  "WO",
  "Venue",
  "Catering",
  "Decoration",
  "MUA",
  "Bridal Attire",
  "Documentation",
  "Entertainment",
  "Invitation",
];
let page = "dashboard",
  currentUser = null,
  vendorsCache = [],
  vendorCategory = "All",
  adminVendors = [],
  vendorTingkat = new Set(),
  batasCache = [],
  batasAnggaranCache = null,
  paketData = null,
  paketVendors = [],
  paketTingkat = "",
  paketPilihan = {}, // kategori -> { pakai, vendorId } (penyesuaian paket oleh pengguna)
  rekapTerbuka = null; // id pengguna yang rekap lengkapnya sedang dibuka di halaman Admin
const TIER_LABEL = { hemat: "Hemat", menengah: "Menengah", premium: "Premium" };
const TIER_EN = { hemat: "Low", menengah: "Medium", premium: "High" };
const TIER_URUT = ["hemat", "menengah", "premium"];
// Alur perencanaan: satu jalur dari detail pernikahan, budget, vendor, checklist, sampai laporan
const ALUR = [
  { page: "plan", judul: "Wedding Plan" },
  { page: "budget", judul: "Budget" },
  { page: "paket", judul: "Pilih Vendor" },
  { page: "checklist", judul: "Checklist" },
  { page: "reports", judul: "Laporan" },
];
const LANGKAH_HALAMAN = { plan: 0, budget: 1, paket: 2, vendors: 2, checklist: 3, reports: 4 };
const STATUS_LABEL = {
  selesai: "Selesai",
  terlambat: "Terlambat",
  segera: "Segera",
  mendatang: "Mendatang",
  terlewat: "Terlewat",
};
const SUMBER_LABEL = {
  jadwal: "Jadwal otomatis",
  checklist: "Dari checklist",
  manual: "Manual",
};
// Filter halaman Vendors (provinsi/kota/kecamatan berisi id sebagai string, "" = semua)
const vendorFilter = { provinsi: "", kota: "", kecamatan: "", q: "" };
let wilayahCache = null; // { provinsi: [...], kota: [...] } dimuat sekali
const kecamatanCache = {}; // id kota -> daftar kecamatan
let filterSeq = 0;
let token = localStorage.getItem("wedoraToken") || "";
const pageInfo = {
  dashboard: [
    "Dashboard",
    "Selamat datang kembali! Yuk, siapkan hari spesialmu.",
  ],
  plan: ["Wedding Plan", "Atur detail pernikahanmu di sini."],
  paket: [
    "Pilih Vendor",
    "Pilih paket sesuai tingkat anggaranmu, atau pilih vendor satu per satu.",
  ],
  vendors: [
    "Pilih Vendor",
    "Pilih paket sesuai tingkat anggaranmu, atau pilih vendor satu per satu.",
  ],
  checklist: ["Checklist", "Atur dan pantau tugas persiapan pernikahanmu."],
  timeline: [
    "Timeline",
    "Atur jadwal persiapan pernikahanmu dengan lebih terstruktur.",
  ],
  budget: [
    "Budget",
    "Kelola anggaran pernikahanmu dengan mudah dan terkontrol.",
  ],
  reports: [
    "Laporan",
    "Ringkasan persiapan pernikahan dalam tabel, siap diunduh sebagai Excel.",
  ],
  admin: ["Admin", "Kelola pengguna, rekap vendor pilihan, dan katalog vendor."],
  settings: ["Settings", "Kelola akun dan preferensi workspace WEDORA."],
};
async function api(path, method = "GET", body) {
  const options = { method, headers: {} };
  if (token) options.headers["Authorization"] = "Bearer " + token;
  if (body instanceof FormData) {
    options.body = body;
  } else if (body !== undefined) {
    options.headers["Content-Type"] = "application/json";
    options.body = JSON.stringify(body);
  }
  let response;
  try {
    response = await fetch("/api" + path, options);
  } catch (_) {
    throw Error(
      "Tidak dapat menghubungi server. Pastikan WEDORA server sedang berjalan.",
    );
  }
  let data;
  try {
    data = await response.json();
  } catch (_) {
    throw Error("Server memberikan respons yang bukan JSON.");
  }
  if (response.status === 401 && path !== "/login" && path !== "/register") {
    forceLogout("Sesi berakhir. Silakan masuk lagi.");
    throw Error(data.pesan || "Sesi berakhir.");
  }
  if (!response.ok)
    throw Error(data.pesan || `Permintaan gagal (${response.status}).`);
  return data;
}
function notify(message) {
  const t = $("#toast");
  t.textContent = message;
  t.style.display = "block";
  clearTimeout(notify.timer);
  notify.timer = setTimeout(() => (t.style.display = "none"), 3300);
}
function metric(label, value, detail = "", symbol = "◈") {
  return `<article class="card metric-card"><div><span class="metric-icon">${symbol}</span><div class="metric-label">${h(label)}</div><div class="metric">${h(value)}</div></div>${detail ? `<div class="metric-detail">${h(detail)}</div>` : ""}</article>`;
}
function table(head, rows) {
  return `<div class="card tablewrap"><table><thead><tr>${head.map((x) => `<th>${h(x)}</th>`).join("")}</tr></thead><tbody>${rows || `<tr><td colspan="${head.length}" class="empty">Belum ada data</td></tr>`}</tbody></table></div>`;
}
function moneyBar(label, value, total) {
  const pct =
    total > 0 ? Math.min(100, ((Number(value) || 0) / total) * 100) : 0;
  return `<div><div class="bar-item-top"><span>${h(label)}</span><strong>${rupiah(value)}</strong></div><div class="progress"><span style="width:${pct}%"></span></div></div>`;
}
function dateText(date) {
  if (!date) return "Tanggal belum ditentukan";
  const d = new Date(`${date}T00:00:00`);
  return Number.isNaN(d.getTime())
    ? date
    : d.toLocaleDateString("id-ID", {
        day: "2-digit",
        month: "long",
        year: "numeric",
      });
}
function emptyState(text) {
  return `<div class="empty">${h(text)}</div>`;
}
const tierBadge = (t) =>
  t ? `<span class="tier-badge tier-${h(t)}">${h(TIER_LABEL[t] || t)}</span>` : "";

// ---------- Alur perencanaan (ditampilkan paling atas di Dashboard dan Timeline) ----------
function alurHtml(d) {
  const total = Number(d.totalBudget) || 0;
  const selesai = [
    Boolean(d.tanggal && d.pasangan),
    total > 0,
    Number(d.vendorDipilih) > 0,
    Number(d.jumlahTask) > 0 && Number(d.taskSelesai) === Number(d.jumlahTask),
    false,
  ];
  const detail = [
    d.tanggal ? dateText(d.tanggal) : "Isi tanggal & nama pasangan",
    total > 0
      ? `${TIER_LABEL[d.tingkatAnggaran] || "-"} (${TIER_EN[d.tingkatAnggaran] || "-"}) · ${rupiah(total)}`
      : "Tentukan total anggaran",
    `${d.kategoriTerisi || 0} dari ${d.jumlahKategori || 9} kategori terisi`,
    `${d.taskSelesai || 0} dari ${d.jumlahTask || 0} tugas selesai`,
    Number(d.vendorDipilih) > 0 ? "Siap diunduh sebagai Excel" : "Pilih vendor terlebih dahulu",
  ];
  let sekarang = selesai.findIndex((x) => !x);
  if (sekarang < 0) sekarang = ALUR.length - 1;
  return `<section class="card alur-card"><div class="panel-heading"><div><h2>Alur Perencanaan</h2><p style="margin:5px 0 0">Satu alur dari detail pernikahan, budget, paket vendor, sampai laporan. Klik langkah untuk membukanya.</p></div><span class="pill">Berikutnya: ${h(ALUR[sekarang].judul)}</span></div><ol class="alur">${ALUR.map(
    (s, i) =>
      `<li><button type="button" class="alur-step${selesai[i] ? " done" : ""}${i === sekarang ? " current" : ""}" data-goto="${s.page}"><span class="alur-no">${selesai[i] ? "✓" : i + 1}</span><span class="alur-text"><strong>${h(s.judul)}</strong><small>${h(detail[i])}</small></span></button></li>`,
  ).join("")}</ol></section>`;
}
// Navigasi "sebelumnya / lanjut" di bawah halaman yang termasuk alur
function langkahNav(key) {
  const i = LANGKAH_HALAMAN[key];
  if (i === undefined) return "";
  const prev = ALUR[i - 1];
  const next = ALUR[i + 1];
  return `<nav class="step-nav" aria-label="Alur perencanaan"><div><span class="step-count">Langkah ${i + 1} dari ${ALUR.length}</span><strong>${h(ALUR[i].judul)}</strong></div><div class="row">${prev ? `<button type="button" class="secondary" data-goto="${prev.page}">← ${h(prev.judul)}</button>` : ""}${next ? `<button type="button" class="primary" data-goto="${next.page}">Lanjut: ${h(next.judul)} →</button>` : ""}</div></nav>`;
}
// Langkah 3 punya dua cara memilih vendor: paket (sesuai budget) atau satu per satu
function vendorTabs(aktif) {
  const tab = (page, teks, ket) =>
    `<button type="button" class="mode-tab${aktif === page ? " active" : ""}" data-goto="${page}" aria-pressed="${aktif === page}"><strong>${teks}</strong><small>${ket}</small></button>`;
  return `<div class="mode-tabs">${tab("paket", "★ Paket sesuai budget", "Satu vendor per kategori, bisa disesuaikan")}${tab("vendors", "Pilih satu per satu", "Cari & saring vendor sendiri (custom)")}</div>`;
}
// Tugas checklist otomatis: tercentang sendiri saat langkah alurnya selesai
function aksiTugasOtomatis(t) {
  if (t.halaman === "vendors")
    return `<button type="button" class="chip-button" data-goto-vendor="${h(t.kategori)}">Pilih vendor →</button>`;
  return `<button type="button" class="chip-button" data-goto="${h(t.halaman)}">${t.halaman === "plan" ? "Isi Wedding Plan" : "Atur budget"} →</button>`;
}
function tugasOtomatisRows(list) {
  return (
    list
      .map(
        (t) =>
          `<div class="task-item auto-task${t.selesai ? " done" : ""}"><span class="auto-check" aria-label="${t.selesai ? "Selesai" : "Belum selesai"}">${t.selesai ? "✓" : ""}</span><div class="task-copy"><strong>${h(t.judul)}</strong><small>${h(t.label)}${t.tenggat ? " • Due " + h(dateText(t.tenggat)) : ""} <span class="auto-badge">Otomatis</span></small></div>${t.selesai ? '<span class="status-badge selesai">Selesai</span>' : aksiTugasOtomatis(t)}</div>`,
      )
      .join("") || emptyState("Tidak ada tugas otomatis pada filter ini.")
  );
}
// Tingkat anggaran dari total budget (sama dengan perhitungan server)
function tingkatDariTotal(total, batas) {
  if (!(total > 0) || !batas) return "";
  return total <= batas.hemat ? "hemat" : total <= batas.menengah ? "menengah" : "premium";
}
function tierMeter(total, batas) {
  if (!batas) return "";
  const aktif = tingkatDariTotal(total, batas);
  const rentang = {
    hemat: `sampai ${rupiah(batas.hemat)}`,
    menengah: `${rupiah(batas.hemat + 1)} – ${rupiah(batas.menengah)}`,
    premium: `di atas ${rupiah(batas.menengah)}`,
  };
  const kotak = TIER_URUT.map(
    (t) =>
      `<div class="tier-box${t === aktif ? " active" : ""}">${tierBadge(t)}<strong>${TIER_EN[t]} budget</strong><small>${rentang[t]}</small></div>`,
  ).join("");
  const kalimat = aktif
    ? `Anggaran ${rupiah(total)} tergolong <strong>${TIER_LABEL[aktif]} (${TIER_EN[aktif]})</strong>. <button type="button" class="link-button" data-goto="paket">Lihat Paket ${TIER_LABEL[aktif]} →</button>`
    : "Isi total budget untuk melihat tingkat anggaranmu.";
  return `<div class="tier-meter">${kotak}</div><p class="tier-kalimat">${kalimat}</p>`;
}
// Mengunduh file dari API (butuh token) lalu menyimpannya di komputer pengguna
async function unduh(path, namaFile) {
  try {
    const response = await fetch("/api" + path, {
      headers: { Authorization: "Bearer " + token },
    });
    if (!response.ok) {
      let pesan = `Permintaan gagal (${response.status}).`;
      try {
        pesan = (await response.json()).pesan || pesan;
      } catch (_) {}
      throw Error(pesan);
    }
    const url = URL.createObjectURL(await response.blob());
    const a = document.createElement("a");
    a.href = url;
    a.download = namaFile;
    document.body.appendChild(a);
    a.click();
    a.remove();
    setTimeout(() => URL.revokeObjectURL(url), 1000);
    notify("File diunduh: " + namaFile);
  } catch (e) {
    notify("Gagal mengunduh: " + e.message);
  }
}
function timelineItemHtml(e, bisaHapus = true) {
  return `<article class="timeline-item status-${h(e.status)}"><span class="timeline-dot"></span><div class="timeline-date">${h(dateText(e.tanggal))}</div><h3>${h(e.judul)}</h3><p>${h(e.label || "Persiapan pernikahan")} · ${h(SUMBER_LABEL[e.sumber] || e.sumber)} <span class="status-badge ${h(e.status)}">${h(STATUS_LABEL[e.status] || e.status)}</span>${bisaHapus && e.sumber === "manual" ? ` <button class="link-button" data-delete-event="${e.id}">Hapus</button>` : ""}</p>${timelineAksi(e)}</article>`;
}
function errorView(error) {
  $("#content").innerHTML =
    `<div class="error"><strong>Gagal memuat ${h(pageInfo[page][0])}</strong><p>${h(error.message)}</p><button class="secondary" id="retry">Coba Lagi</button></div>`;
  $("#retry").onclick = render;
}
let lastHtml = "";
async function render() {
  const target = page;
  $("#page-title").textContent = pageInfo[page][0];
  $("#page-subtitle").textContent = pageInfo[page][1];
  $("#content").innerHTML = '<div class="loading-card">Memuat data...</div>';
  try {
    const html = await views[page]();
    if (target === page) {
      lastHtml = html;
      $("#content").innerHTML = html;
      bindPage();
    }
  } catch (e) {
    if (target === page) errorView(e);
  }
}
// Halaman ringkasan diperbarui sendiri tanpa reload (mis. status timeline berganti hari,
// atau data diubah dari tab/perangkat lain). Dilewati saat pengguna sedang mengisi form.
const LIVE_PAGES = ["dashboard", "timeline", "reports"];
async function liveRefresh() {
  if (!token || document.hidden || !LIVE_PAGES.includes(page)) return;
  if ($("#content").querySelector("form:not([hidden])")) return;
  const target = page;
  try {
    const html = await views[target]();
    if (target !== page || html === lastHtml) return;
    if ($("#content").querySelector("form:not([hidden])")) return;
    lastHtml = html;
    $("#content").innerHTML = html;
    bindPage();
  } catch (_) {}
}
setInterval(liveRefresh, 15000);
document.addEventListener("visibilitychange", liveRefresh);
const views = {
  dashboard: async () => {
    const [d, b, r, t] = await Promise.all([
      api("/dashboard"),
      api("/budget"),
      api("/reports"),
      api("/timeline"),
    ]);
    const total = Number(b.total) || Number(d.totalBudget) || 0;
    const upcoming = (d.tugasMendatang || [])
      .map(
        (task) =>
          `<div class="task-item"><span class="task-check-static">${task.selesai ? "✓" : "○"}</span><div class="task-copy"><strong>${h(task.judul)}</strong><small>${h(task.otomatis ? task.label : task.kategori || "Checklist")}${task.otomatis ? ' <span class="auto-badge">Otomatis</span>' : ""}</small></div><span class="task-date">${h(dateText(task.tenggat))}</span></div>`,
      )
      .join("");
    const categories = (b.perKategori || [])
      .map((x) => moneyBar(x.kategori, x.jumlah, total))
      .join("");
    const timelineMendatang = (t || [])
      .filter((e) => e.status !== "selesai" && e.status !== "terlewat")
      .slice(0, 5);
    const timelineSection = `<section class="card" style="margin-top:20px"><div class="panel-heading"><div><h2>Wedding Timeline</h2><p style="margin:5px 0 0">Item persiapan terdekat. Tekan tombol pada item untuk langsung mengerjakannya.</p></div><button class="secondary small" data-goto="timeline">Lihat semua →</button></div><div class="timeline-list">${timelineMendatang.map((e) => timelineItemHtml(e, false)).join("") || emptyState("Belum ada item timeline. Isi tanggal pernikahan atau tambahkan tugas.")}</div></section>`;
    return `${alurHtml(d)}${timelineSection}<div class="grid" style="margin-top:22px">${metric("Total Budget", rupiah(total), d.tingkatAnggaran ? `Tingkat ${TIER_LABEL[d.tingkatAnggaran]} (${TIER_EN[d.tingkatAnggaran]})` : "Anggaran pernikahan", "◈")}${metric("Vendor", `${d.kategoriTerisi} / ${d.jumlahKategori}`, "Kategori vendor terisi", "✿")}${metric("Checklist", `${d.taskSelesai} / ${d.jumlahTask}`, "Tugas selesai", "☑")}${metric("Progress", percent(d.progressPersen), "Persiapan pernikahan", "↗")}</div>
  <div class="content-two"><section class="card"><div class="panel-heading"><h2>Budget Overview</h2><span class="pill">${percent(b.persenTerpakai)} digunakan</span></div><div class="muted">Total Budget</div><div class="budget-total">${rupiah(total)}</div><div class="bar-list">${categories || '<div class="muted" style="margin:10px 0">Belum ada pengeluaran tercatat.</div>'}</div><div class="progress-row"><span class="muted">Total terpakai</span><strong>${rupiah(b.terpakai)}</strong></div><div class="progress"><span style="width:${Math.min(100, Number(b.persenTerpakai) || 0)}%"></span></div></section>
  <section class="card"><div class="panel-heading"><h2>Upcoming Tasks</h2><button class="secondary small" data-goto="checklist">Lihat semua →</button></div><div class="task-list">${upcoming || emptyState("Belum ada tugas mendatang.")}</div></section></div>
  <section class="card" style="margin-top:20px"><div class="panel-heading"><h2>Wedding Progress</h2><span class="pill">${h(r.status)}</span></div><div class="content-two"><div><div class="progress-row"><span>Checklist</span><strong>${r.checklist.selesai} / ${r.checklist.total}</strong></div><div class="progress"><span style="width:${r.checklist.total ? (100 * r.checklist.selesai) / r.checklist.total : 0}%"></span></div></div><div><div class="progress-row"><span>Kategori vendor terisi</span><strong>${d.kategoriTerisi} / ${d.jumlahKategori}</strong></div><div class="progress"><span style="width:${d.jumlahKategori ? (100 * d.kategoriTerisi) / d.jumlahKategori : 0}%"></span></div></div></div></section>
  <div class="dashboard-flower-band"><img src="assets/gold-flower-bouquet.png" alt="" aria-hidden="true"><img src="assets/gold-leaves.png" alt="" aria-hidden="true"></div>`;
  },
  plan: async () => {
    const d = await api("/wedding-plan");
    const selected = d.vendorDipilih || [];
    return `<section class="card"><div class="panel-heading"><h2>Wedding Information</h2><span class="pill">Wedding plan</span></div><form id="plan-form"><div class="fields"><label>Nama Pasangan<input name="pasangan" value="${h(d.pasangan)}" placeholder="Contoh: Sarira & Leya"></label><label>Tanggal Pernikahan<input name="tanggal" type="date" value="${h(d.tanggal)}"></label><label>Lokasi Pernikahan<input name="lokasi" value="${h(d.lokasi)}" placeholder="Masukkan lokasi pernikahan"></label><label>Jumlah Tamu<input name="jumlahTamu" type="number" min="0" required value="${Number(d.jumlahTamu) || 0}" placeholder="Contoh: 500 orang"></label><label class="full">Konsep Pernikahan<input name="konsep" value="${h(d.konsep)}" placeholder="Contoh: Elegant, Traditional, Modern"></label></div><div class="form-actions"><button class="primary">Simpan Perubahan</button></div></form></section>
  <section class="card" style="margin-top:20px"><div class="panel-heading"><h2>Wedding Preparation Progress</h2><span class="muted">Ringkasan dari data saat ini</span></div><div class="summary-strip">${metric("Vendor", `${new Set(selected.map((v) => v.kategori)).size} / ${KATEGORI.length}`, "Kategori terisi (langkah 3)", "✿")}${metric("Wedding Plan", d.tanggal ? dateText(d.tanggal) : "Belum diatur", "Tanggal pernikahan", "♡")}${metric("Budget Vendor", rupiah(d.totalVendorDipilih || 0), "Total vendor dipilih", "◈")}</div></section>${langkahNav("plan")}`;
  },
  vendors: async () => {
    await loadWilayah();
    const kecamatan = await kecamatanDi(vendorFilter.kota);
    const [daftarVendor, daftarBatas, budget] = await Promise.all([
      api("/vendors" + vendorQuery()),
      api("/batas-harga"),
      api("/budget"),
    ]);
    vendorsCache = daftarVendor;
    batasCache = daftarBatas;
    const saran = budget.tingkatAnggaran;
    const banner = saran
      ? `<div class="tier-banner">Anggaranmu ${rupiah(budget.total)} tergolong ${tierBadge(saran)} <span class="muted">(${TIER_EN[saran]})</span> · sisa ${rupiah(budget.sisa)}.<span class="tier-banner-aksi"><button type="button" class="chip-button" data-tingkat-saran="${h(saran)}">Tampilkan vendor ${TIER_LABEL[saran]} saja</button></span></div>`
      : `<div class="tier-banner">Total budget belum diatur. <button type="button" class="chip-button" data-goto="budget">Atur budget</button> supaya WEDORA bisa menyarankan tingkat harga vendor.</div>`;
    const categories = ["All", ...KATEGORI];
    const tingkatList = [
      ["hemat", "Hemat", "murah dan terjangkau"],
      ["menengah", "Menengah", "harga sedang"],
      ["premium", "Premium", "harga tinggi"],
    ];
    return `${vendorTabs("vendors")}${banner}${vendorFilterPanel(kecamatan)}<div class="vendor-categories">${categories.map((c) => `<button class="category-filter ${vendorCategory === c ? "active" : ""}" data-category="${h(c)}">${h(c)}</button>`).join("")}</div><div class="vendor-categories tingkat-filters"><span class="filter-label">Harga</span>${tingkatList.map(([k, l, dd]) => `<button class="category-filter ${vendorTingkat.has(k) ? "active" : ""}" data-tingkat="${k}" aria-pressed="${vendorTingkat.has(k)}" title="${h(dd)}">${h(l)}</button>`).join("")}<button class="category-filter" data-tingkat-reset ${vendorTingkat.size ? "" : "hidden"}>Hapus filter harga</button></div><div id="batas-info">${batasText(vendorCategory)}</div><div class="panel-heading"><div><h2 class="section-title" style="margin:0">Available Vendors</h2></div></div><div id="vendor-grid" class="vendor-grid">${vendorCards(filteredVendors())}</div>${langkahNav("vendors")}`;
  },
  checklist: async () => {
    const d = await api("/checklist");
    const opts = [
      "WO",
      "Venue",
      "Catering",
      "Decoration",
      "MUA",
      "Bridal Attire",
      "Documentation",
      "Entertainment",
      "Invitation",
    ];
    return `<div class="summary-strip">${metric("Total Tasks", d.total, "Semua tugas", "☷")}${metric("Completed", d.selesai, "Tugas selesai", "✓")}${metric("Remaining", d.sisa, "Tugas belum selesai", "◷")}</div><section class="card"><div class="panel-heading"><h2>Wedding Tasks</h2><div class="row"><div class="task-tabs"><button class="task-tab active" data-filter="semua">All</button><button class="task-tab" data-filter="selesai">Completed</button><button class="task-tab" data-filter="pending">Pending</button></div><button class="primary small" id="show-task-form">+ Tambah Tugas</button></div></div><p class="muted" style="margin:-6px 0 12px">Tugas <strong>Otomatis</strong> tercentang sendiri saat langkah alurnya selesai (isi Wedding Plan, atur budget, pilih vendor). Tugas tambahan dicentang manual.</p><form id="task-form" class="inline-form" hidden><div class="fields"><label>Nama tugas<input name="judul" required placeholder="Contoh: Finalize catering menu"></label><label>Kategori<select name="kategori">${opts.map((o) => `<option value="${o}">${o}</option>`).join("")}</select></label><label class="full">Tenggat<input name="tenggat" type="date"></label></div><div class="form-actions"><button class="secondary" type="button" id="cancel-task">Batal</button><button class="primary">Simpan Tugas</button></div></form><h3 class="sub-title">Otomatis dari alur</h3><div id="task-auto" class="task-list">${tugasOtomatisRows(d.otomatis || [])}</div><h3 class="sub-title">Tugas tambahan</h3><div id="task-list" class="task-list">${taskRows(d.tugas || [])}</div></section>${langkahNav("checklist")}`;
  },
  timeline: async () => {
    const [d, dash] = await Promise.all([api("/timeline"), api("/dashboard")]);
    const jumlah = (st) => d.filter((e) => e.status === st).length;
    const adaJadwal = d.some((e) => e.sumber === "jadwal");
    const hint = adaJadwal
      ? ""
      : `<div class="timeline-hint">Isi tanggal pernikahan di <button class="secondary small" data-goto="plan">Wedding Plan</button> agar jadwal persiapan otomatis dari hari H ikut muncul.</div>`;
    return `${alurHtml(dash)}<div class="summary-strip" style="margin-top:20px">${metric("Selesai", jumlah("selesai"), "Item selesai", "✓")}${metric("Segera", jumlah("segera"), "Dalam 7 hari ke depan", "◷")}${metric("Terlambat", jumlah("terlambat"), "Perlu ditindaklanjuti", "!")}</div><section class="card" style="margin-top:20px"><div class="panel-heading"><div><h2>Wedding Timeline</h2><p style="margin:5px 0 0">Diperbarui otomatis dari tanggal pernikahan, vendor terpilih, dan checklist. Tekan tombol pada item untuk langsung ke halamannya.</p></div><div class="row"><span class="pill">${d.length} item</span><button class="primary small" id="show-event-form">+ Tambah Event</button></div></div><form id="event-form" class="inline-form" hidden><div class="fields"><label>Nama event<input name="judul" required placeholder="Contoh: Lamaran keluarga"></label><label>Tanggal<input name="tanggal" type="date" required></label><label class="full">Label<input name="label" placeholder="Contoh: Keluarga, Fitting, Rapat vendor"></label></div><div class="form-actions"><button class="secondary" type="button" id="cancel-event">Batal</button><button class="primary">Simpan Event</button></div></form>${hint}<div class="timeline-list">${d.map((e) => timelineItemHtml(e)).join("") || emptyState("Belum ada item. Isi tanggal pernikahan, tambahkan tugas dengan tenggat, atau tambah event.")}</div></section>`;
  },
  budget: async () => {
    const b = await api("/budget");
    const total = Number(b.total) || 0;
    const expenses = b.pengeluaran || [];
    batasAnggaranCache = b.batasAnggaran || null;
    return `<section class="card budget-setup"><div class="panel-heading"><div><h2>Anggaran Pernikahan</h2><p style="margin:5px 0 0">Isi total anggaran. WEDORA mengelompokkannya menjadi Hemat (Low), Menengah (Medium), atau Premium (High) untuk menyarankan paket vendor.</p></div><span class="pill">Langkah 2</span></div><form id="budget-form" class="budget-form"><label>Total Budget (Rp)<input name="total" type="number" min="0" step="1" required value="${total}"></label><button class="primary">Simpan Anggaran</button></form><div id="tier-meter">${tierMeter(total, batasAnggaranCache)}</div></section><div class="summary-strip" style="margin-top:20px">${metric("Total Budget", rupiah(total), "Anggaran keseluruhan", "◈")}${metric("Total Terpakai", rupiah(b.terpakai), "Pengeluaran tercatat", "↗")}${metric("Sisa Budget", rupiah(b.sisa), "Anggaran tersedia", "♡")}</div><div class="content-two"><section class="card"><div class="panel-heading"><h2>Budget Breakdown</h2><span class="pill">${percent(b.persenTerpakai)} used</span></div><div class="bar-list">${(b.perKategori || []).map((x) => moneyBar(x.kategori, x.jumlah, total)).join("") || emptyState("Belum ada rincian pengeluaran.")}</div><div class="category-row" style="margin-top:18px"><span>Total</span><strong>${rupiah(total)}</strong></div></section><section class="card"><div class="panel-heading"><h2>Expenses</h2><button class="primary small" id="show-expense-form">+ Tambah Pengeluaran</button></div><form id="expense-form" class="inline-form" hidden><div class="fields"><label>Keterangan<input name="deskripsi" required maxlength="200" placeholder="Contoh: DP souvenir"></label><label>Kategori<select name="kategori">${KATEGORI.map((k) => `<option>${h(k)}</option>`).join("")}</select></label><label class="full">Jumlah (Rp)<input name="jumlah" type="number" min="1" step="1" required></label></div><div class="form-actions"><button class="secondary" type="button" id="cancel-expense">Batal</button><button class="primary">Simpan Pengeluaran</button></div></form>${expenses.map((e) => `<div class="category-row"><span>${h(e.deskripsi)}<small class="expense-meta">${h(e.kategori)} · ${e.vendorId ? "Vendor dipilih" : `Manual <button class="link-button" data-delete-expense="${e.id}">Hapus</button>`}</small></span><strong>${rupiah(e.jumlah)}</strong></div>`).join("") || emptyState("Belum ada pengeluaran.")}<div class="category-row" style="margin-top:10px"><span>Total Terpakai</span><strong>${rupiah(b.terpakai)}</strong></div></section></div>${langkahNav("budget")}`;
  },
  paket: async () => {
    const [d, semua] = await Promise.all([api("/paket"), api("/vendors")]);
    paketData = d;
    paketVendors = semua;
    const tingkat = d.tingkatAnggaran;
    const rekom = d.rekomendasi;
    if (!TIER_URUT.includes(paketTingkat)) paketTingkat = rekom || "menengah";
    const total = Number(d.budget.total) || 0;
    const paketSetingkat = d.paket.find((p) => p.tingkat === tingkat);
    const alasan =
      rekom && rekom !== tingkat && paketSetingkat
        ? ` Paket ${TIER_LABEL[tingkat]} (${rupiah(paketSetingkat.totalBaru)}) melebihi sisa budget, jadi <strong>Paket ${TIER_LABEL[rekom]}</strong> yang disarankan.`
        : rekom
          ? ` <strong>Paket ${TIER_LABEL[rekom]}</strong> disarankan, tapi kamu bebas memilih paket lain.`
          : "";
    const contoh = d.paket[0];
    const semuaTerisi = !!contoh && contoh.item.every((i) => i.sudahDipilih || !i.vendor);
    const totalTerpilih = semua
      .filter((v) => v.dipilih)
      .reduce((sum, v) => sum + Number(v.harga || 0), 0);
    const intro = semuaTerisi
      ? `<strong class="paket-lengkap">✓ Semua kategori sudah punya vendor</strong> (total ${rupiah(totalTerpilih)}, sisa budget ${rupiah(d.budget.sisa)}). Untuk mengganti vendor, tekan <strong>✕</strong> di ujung kanan tabel, lalu pilih lagi dari paket atau satu per satu.`
      : total > 0
        ? `Budget kamu <strong>${rupiah(total)}</strong> tergolong ${tierBadge(tingkat)} <strong>(${TIER_EN[tingkat]} budget)</strong>, sisa <strong>${rupiah(d.budget.sisa)}</strong>.${alasan}`
        : `Total budget belum diatur. <button type="button" class="chip-button" data-goto="budget">Atur budget dulu</button> agar paket bisa dipilih.`;
    const kartu = d.paket
      .map((p) => {
        const sudah = p.item.filter((i) => i.sudahDipilih).length;
        const aktif = p.tingkat === paketTingkat;
        return `<button type="button" class="paket-card${aktif ? " active" : ""}" data-paket="${p.tingkat}" aria-pressed="${aktif}">${p.tingkat === rekom ? '<span class="paket-rekom">★ Rekomendasi</span>' : ""}<span class="paket-nama">Paket ${TIER_LABEL[p.tingkat]}</span><small class="paket-en">${TIER_EN[p.tingkat]} budget</small><span class="paket-total">${rupiah(p.totalBaru)}</span><small>${p.jumlahBaru} vendor baru${sudah ? ` · ${sudah} kategori sudah dipilih` : ""}</small><span class="paket-status ${p.cukup ? "ok" : "over"}">${p.cukup ? "✓ Muat di sisa budget" : "Melebihi sisa budget"}</span></button>`;
      })
      .join("");
    const penjelasan = semuaTerisi
      ? ""
      : '<p class="muted">Setiap paket berisi satu vendor per kategori sesuai tingkat harga. Pilih paket, sesuaikan (ganti atau lewati vendor), lalu pilih semuanya sekaligus. Vendor yang sudah dipilih bisa dibatalkan langsung dari tabel.</p>';
    return `${vendorTabs("paket")}<section class="card paket-intro"><p>${intro}</p>${penjelasan}</section>${semuaTerisi ? "" : `<div class="paket-grid">${kartu}</div>`}<section class="card" id="paket-editor"${semuaTerisi ? ' style="margin-top:20px"' : ""}>${paketEditorHtml()}</section>${langkahNav("paket")}`;
  },
  reports: async () => {
    const d = await api("/reports"),
      b = d.budget,
      c = d.checklist;
    const vendor = d.vendorDipilih || [];
    const totalVendor = vendor.reduce((sum, x) => sum + Number(x.harga || 0), 0);
    const vendorRows = vendor
      .map(
        (x, i) =>
          `<tr><td class="num">${i + 1}</td><td>${h(x.kategori)}</td><td>${h(x.nama)}</td><td>${tierBadge(x.tingkat)}</td><td class="money">${rupiah(x.harga)}</td></tr>`,
      )
      .join("");
    const anggaranRows = (d.perKategori || [])
      .map(
        (x, i) =>
          `<tr><td class="num">${i + 1}</td><td>${h(x.kategori)}</td><td class="money">${rupiah(x.jumlah)}</td><td class="money">${percent(b.total ? (100 * x.jumlah) / b.total : 0)}</td></tr>`,
      )
      .join("");
    return `<section class="card laporan-excel"><div><h2>Laporan Excel</h2><p>File .xlsx berisi 5 lembar bertabel: Ringkasan, Vendor Dipilih, Anggaran, Checklist, dan Timeline. Bisa dibuka di Microsoft Excel, Google Sheets, atau WPS.</p></div><div class="row"><button class="primary" id="export-excel">⬇ Unduh Laporan Excel</button><button class="secondary" id="print-report">Cetak</button></div></section><div class="summary-strip" style="margin-top:20px">${metric("Budget Terpakai", rupiah(b.terpakai), "Penggunaan anggaran", "◈")}${metric("Vendor", `${d.kategoriTerisi} / ${d.jumlahKategori}`, "Kategori vendor terisi", "✿")}${metric("Task Selesai", `${c.selesai} / ${c.total}`, "Checklist selesai", "☑")}</div><div class="content-two"><section class="card"><div class="panel-heading"><h2>Budget Summary</h2>${d.tingkatAnggaran ? tierBadge(d.tingkatAnggaran) : ""}</div><div class="muted">Total Budget</div><div class="budget-total">${rupiah(b.total)}</div><div class="category-row"><span>Total Terpakai</span><strong>${rupiah(b.terpakai)}</strong></div><div class="category-row"><span>Sisa Budget</span><strong>${rupiah(b.sisa)}</strong></div><div class="progress-row"><span>Penggunaan Budget</span><strong>${percent(b.persenTerpakai)}</strong></div><div class="progress"><span style="width:${Math.min(100, Number(b.persenTerpakai) || 0)}%"></span></div></section><section class="card"><div class="panel-heading"><h2>Wedding Progress</h2></div><div class="progress-row"><span>Kategori vendor terisi</span><strong>${d.kategoriTerisi} / ${d.jumlahKategori}</strong></div><div class="progress"><span style="width:${d.jumlahKategori ? (100 * d.kategoriTerisi) / d.jumlahKategori : 0}%"></span></div><div class="progress-row"><span>Checklist</span><strong>${c.selesai} / ${c.total}</strong></div><div class="progress"><span style="width:${c.total ? (100 * c.selesai) / c.total : 0}%"></span></div><div class="progress-row"><span>Overall Preparation</span><strong>${percent(d.persiapanPersen)}</strong></div><div class="progress"><span style="width:${Math.min(100, Number(d.persiapanPersen) || 0)}%"></span></div></section></div><div class="panel-heading" style="margin-top:24px"><h2>Vendor Dipilih</h2><span class="pill">${vendor.length} vendor</span></div>${table(["No", "Kategori", "Vendor", "Tingkat", "Harga"], vendorRows ? vendorRows + `<tr class="total-row"><td colspan="4">Total harga vendor</td><td class="money">${rupiah(totalVendor)}</td></tr>` : "")}<div class="panel-heading" style="margin-top:24px"><h2>Rincian Anggaran per Kategori</h2><span class="pill">${percent(b.persenTerpakai)} terpakai</span></div>${table(["No", "Kategori", "Terpakai", "% dari Budget"], anggaranRows ? anggaranRows + `<tr class="total-row"><td colspan="2">Total terpakai</td><td class="money">${rupiah(b.terpakai)}</td><td class="money">${percent(b.persenTerpakai)}</td></tr><tr class="total-row"><td colspan="2">Sisa budget</td><td class="money">${rupiah(b.sisa)}</td><td></td></tr>` : "")}<section class="status-banner" style="margin-top:20px"><strong>Wedding Plan Status</strong><div style="margin-top:7px">${h(d.status)}.</div></section>${langkahNav("reports")}`;
  },
  admin: async () => {
    const [users, vendors, batas, rekap] = await Promise.all([
      api("/admin/users"),
      api("/vendors"),
      api("/batas-harga"),
      api("/admin/rekap"),
      loadWilayah(),
    ]);
    const kats = KATEGORI;
    adminVendors = vendors;
    const userRows = users
      .map(
        (u) =>
          `<tr><td>${h(u.nama)}${currentUser && u.id === currentUser.id ? ' <small class="muted">(kamu)</small>' : ""}</td><td>${h(u.email)}</td><td><select data-role-user="${u.id}" aria-label="Role ${h(u.nama)}"><option value="user" ${u.role === "user" ? "selected" : ""}>user</option><option value="admin" ${u.role === "admin" ? "selected" : ""}>admin</option></select></td></tr>`,
      )
      .join("");
    const vendorRows = vendors
      .map(
        (v) =>
          `<tr><td><div class="admin-photo"><img src="${h(vendorPhoto(v))}" alt="Foto ${h(v.nama)}" loading="lazy"><div class="admin-photo-actions"><label class="secondary small file-button">Ganti Foto<input type="file" accept="image/jpeg,image/png,image/webp,image/gif" data-photo-vendor="${v.id}" hidden></label>${v.foto ? `<button class="link-button" data-reset-photo="${v.id}">Pakai bawaan</button>` : ""}</div></div></td><td>${h(v.nama)}${v.telepon ? `<small class="muted" style="display:block">${h(v.telepon)}</small>` : ""}</td><td>${h(v.kategori)}</td><td><span class="tier-badge tier-${h(v.tingkat)}">${h(TIER_LABEL[v.tingkat] || v.tingkat)}</span>${v.tingkatManual ? ' <small class="muted">(manual)</small>' : ""}</td><td>${lokasiTeks(v) ? `${h(lokasiTeks(v))}<small class="muted" style="display:block">${h(v.provinsiNama)}</small>` : '<span class="muted">Belum diatur</span>'}</td><td>${h(hargaTeks(v))}</td><td>${v.jumlahPemilih ? `Dipilih ${v.jumlahPemilih} pengguna` : "Belum dipilih"}</td><td><button class="secondary small" data-edit-vendor="${v.id}">Ubah</button> <button class="danger small" data-delete-vendor="${v.id}">Hapus</button></td></tr>`,
      )
      .join("");
    const batasRows = batas
      .map(
        (x) =>
          `<tr><td>${h(x.kategori)}</td><td><input type="number" min="1" value="${x.batasHemat}" data-batas-hemat="${h(x.kategori)}" aria-label="Batas Hemat ${h(x.kategori)}"></td><td><input type="number" min="1" value="${x.batasMenengah}" data-batas-menengah="${h(x.kategori)}" aria-label="Batas Menengah ${h(x.kategori)}"></td><td><button class="primary small" data-save-batas="${h(x.kategori)}">Simpan</button></td></tr>`,
      )
      .join("");
    // Daftar pengguna yang ringkas; rekap lengkap satu pengguna baru dimuat saat tombolnya ditekan
    const kategoriPerPengguna = {};
    for (const x of rekap.baris || []) (kategoriPerPengguna[x.email] ||= new Set()).add(x.kategori);
    const penggunaRows = (rekap.perPengguna || [])
      .map((u) => {
        const terisi = kategoriPerPengguna[u.email]?.size || 0;
        const terbuka = rekapTerbuka === u.id;
        return `<tr class="rekap-user${terbuka ? " open" : ""}" data-rekap-user="${u.id}"><td>${h(u.nama)}<small class="muted" style="display:block">${h(u.email)}</small></td><td>${u.tingkatAnggaran ? tierBadge(u.tingkatAnggaran) : '<span class="muted">Belum diatur</span>'}</td><td class="money">${rupiah(u.totalBudget)}</td><td class="num">${terisi} / ${KATEGORI.length}</td><td class="money">${rupiah(u.hargaVendor)}</td><td class="money">${rupiah(u.sisa)}</td><td class="aksi-x"><button type="button" class="secondary small rekap-toggle" aria-expanded="${terbuka}" aria-controls="rekap-detail-${u.id}">${terbuka ? "Tutup" : "Lihat Rekap"} <span class="rekap-panah">▾</span></button></td></tr><tr class="rekap-detail" id="rekap-detail-${u.id}"${terbuka ? "" : " hidden"}><td colspan="7"><div class="rekap-detail-box">${emptyState("Memuat rekap...")}</div></td></tr>`;
      })
      .join("");
    const rekapKategori = (rekap.totalPerKategori || [])
      .map((x) => `<div class="category-row"><span>${h(x.kategori)}</span><strong>${x.jumlah} vendor · ${rupiah(x.totalHarga)}</strong></div>`)
      .join("");
    const rekapTingkat = (rekap.totalPerTingkat || [])
      .map((x) => `<div class="category-row"><span>${tierBadge(x.tingkat)}</span><strong>${x.jumlah} vendor · ${rupiah(x.totalHarga)}</strong></div>`)
      .join("");
    const rekapSection = `<section id="rekap-section" style="margin-top:28px"><div class="panel-heading"><div><h2>Rekap Pengguna</h2><p class="muted" style="margin:5px 0 0">Tekan <strong>Lihat Rekap</strong> pada satu pengguna untuk melihat rekap lengkapnya: detail pernikahan, budget, vendor yang dipilih, dan progres persiapan.</p></div><div class="row"><button class="primary small" id="rekap-excel">⬇ Excel Semua Pengguna</button><button class="secondary small" id="rekap-print">Cetak Rekap</button></div></div>${table(["Pengguna", "Tingkat Anggaran", "Total Budget", "Kategori Terisi", "Total Harga Vendor", "Sisa Budget", "Rekap"], penggunaRows)}<details class="card rekap-statistik" id="rekap-statistik"><summary>Statistik vendor semua pengguna</summary><div class="content-two"><section><div class="panel-heading"><h2>Total per Kategori</h2></div>${rekapKategori || emptyState("Belum ada vendor dipilih.")}</section><section><div class="panel-heading"><h2>Total per Tingkat</h2></div>${rekapTingkat || emptyState("Belum ada vendor dipilih.")}</section></div></details></section>`;
    return `<div class="panel-heading"><h2>Pengguna</h2><span class="pill">${users.length} akun</span></div><p class="muted">Ubah role lewat pilihan di kolom Role. Admin terakhir tidak bisa diturunkan.</p>${table(["Nama", "Email", "Role"], userRows)}${rekapSection}<section class="card" style="margin-top:28px"><div class="panel-heading"><h2 id="vendor-form-title">Tambah Vendor</h2><span class="pill">Katalog vendor</span></div><form id="vendor-admin-form"><div class="fields"><h3 class="form-section full">Informasi Vendor</h3><label>Nama Vendor<input name="nama" required maxlength="150"></label><label>Kategori<select name="kategori">${kats.map((k) => `<option>${h(k)}</option>`).join("")}</select></label><label class="full">Deskripsi<textarea name="deskripsi" rows="3" maxlength="1000" placeholder="Layanan, kapasitas, atau keunggulan vendor"></textarea></label><label>Nomor Telepon / WhatsApp<input name="telepon" type="tel" maxlength="25" placeholder="Contoh: 081234567890"></label><div></div><h3 class="form-section full">Lokasi</h3><label>Provinsi<select name="provinsiId" required></select></label><label>Kota / Kabupaten<select name="kotaId" required disabled></select></label><label><span>Kecamatan <small>(opsional)</small></span><select name="kecamatanId" disabled></select></label><div class="wilayah-tools"><span class="muted">Daftar tidak lengkap?</span><button class="secondary small" type="button" id="show-add-kota">+ Kota/Kabupaten</button><button class="secondary small" type="button" id="show-add-kec">+ Kecamatan</button></div><div class="wilayah-add full" id="add-kota-box" hidden><select id="kota-baru-tipe" aria-label="Tipe"><option value="Kota">Kota</option><option value="Kabupaten">Kabupaten</option></select><input id="kota-baru-nama" maxlength="100" placeholder="Nama kota/kabupaten baru" aria-label="Nama kota/kabupaten baru"><button class="primary small" type="button" id="save-kota">Simpan</button><button class="secondary small" type="button" id="cancel-kota">Batal</button></div><div class="wilayah-add full" id="add-kec-box" hidden><input id="kec-baru-nama" maxlength="100" placeholder="Nama kecamatan baru" aria-label="Nama kecamatan baru"><button class="primary small" type="button" id="save-kec">Simpan</button><button class="secondary small" type="button" id="cancel-kec">Batal</button></div><label class="full">Alamat Lengkap<input name="alamat" maxlength="255" placeholder="Nama jalan, nomor, RT/RW, patokan"></label><h3 class="form-section full">Harga</h3><label>Harga / Harga Mulai (Rp)<input name="harga" type="number" min="1" step="1" required></label><label><span>Harga Maksimum (Rp) <small>(opsional, untuk kisaran)</small></span><input name="hargaMaks" type="number" min="0" step="1"></label><label>Tingkat Harga<select name="tingkat"><option value="otomatis">Otomatis (dari harga)</option><option value="hemat">Hemat</option><option value="menengah">Menengah</option><option value="premium">Premium</option></select></label><h3 class="form-section full">Foto</h3><label class="full">Foto Vendor (opsional)<input name="foto" type="file" accept="image/jpeg,image/png,image/webp,image/gif"></label><div class="vendor-form-photo full"><img id="vendor-form-preview" alt="Pratinjau foto vendor" hidden><small class="muted">JPG, PNG, WEBP, atau GIF, maksimal 2 MB. Kosongkan untuk memakai gambar bawaan kategori.</small></div></div><div style="margin-top:18px;display:flex;gap:10px"><button class="primary" type="submit" id="vendor-form-submit">Tambah Vendor</button><button class="secondary" type="button" id="vendor-form-cancel" hidden>Batal Ubah</button></div></form></section><div class="panel-heading" style="margin-top:24px"><h2>Katalog Vendor</h2><span class="pill">${vendors.length} vendor</span></div>${table(["Foto", "Nama Vendor", "Kategori", "Tingkat", "Lokasi", "Harga", "Dipakai", "Aksi"], vendorRows)}<p class="muted" style="margin-top:10px">Foto: JPG, PNG, WEBP, atau GIF, maksimal 2 MB. Tanpa foto, vendor memakai gambar bawaan kategorinya.</p><div class="panel-heading" style="margin-top:24px"><h2>Batas Tingkat Harga</h2><span class="pill">Per kategori</span></div><p class="muted">Harga sampai batas Hemat = Hemat, sampai batas Menengah = Menengah, di atasnya = Premium. Tingkat vendor otomatis ikut berubah, kecuali yang ditimpa manual.</p>${table(["Kategori", "Batas Hemat (Rp)", "Batas Menengah (Rp)", "Aksi"], batasRows)}`;
  },
  settings: async () => {
    const user = currentUser || {};
    return `<section class="card"><div class="panel-heading"><h2>Account Settings</h2><span class="pill">${h(user.role || "user")}</span></div><form id="profile-form"><div class="fields"><label>Nama Lengkap<input name="nama" required maxlength="100" value="${h(user.nama || "")}"></label><label>Email<input value="${h(user.email || "")}" readonly></label></div><div class="form-actions"><button class="primary">Simpan Nama</button></div></form></section><section class="card" style="margin-top:20px"><div class="panel-heading"><h2>Ubah Password</h2></div><form id="password-form"><div class="fields"><label class="full">Password Lama<input name="passwordLama" type="password" required autocomplete="current-password"></label><label>Password Baru<input name="passwordBaru" type="password" required minlength="8" maxlength="128" autocomplete="new-password"></label><label>Konfirmasi Password Baru<input name="konfirmasi" type="password" required minlength="8" maxlength="128" autocomplete="new-password"></label></div><div class="form-actions"><button class="primary">Simpan Password</button></div></form><button class="danger" id="settings-logout" style="margin-top:18px">Keluar dari akun</button></section><section class="card" style="margin-top:20px"><h2>About WEDORA</h2><p>Wedding Organizer — satu tempat untuk mengatur vendor, checklist, timeline, dan anggaran pernikahan.</p></section>`;
  },
};
const vendorImages = {
  WO: "https://images.unsplash.com/photo-1519741497674-611481863552?w=400&h=250&fit=crop",
  Venue: "https://images.unsplash.com/photo-1519167758481-83f550bb49b3?w=400&h=250&fit=crop",
  Catering: "https://images.unsplash.com/photo-1555244162-803834f70033?w=400&h=250&fit=crop",
  Decoration: "https://images.unsplash.com/photo-1478146059778-26028b07395a?w=400&h=250&fit=crop",
  MUA: "https://images.unsplash.com/photo-1487412947147-5cebf100ffc2?w=400&h=250&fit=crop",
  "Bridal Attire": "https://images.unsplash.com/photo-1594552072238-b8a33785b261?w=400&h=250&fit=crop",
  Documentation: "https://images.unsplash.com/photo-1537633552985-df8429e8048b?w=400&h=250&fit=crop",
  Entertainment: "https://images.unsplash.com/photo-1470225620780-dba8ba36b745?w=400&h=250&fit=crop",
  Invitation: "https://images.unsplash.com/photo-1607344645866-009c320b63e0?w=400&h=250&fit=crop",
};
const vendorPhoto = (v) => v.foto || vendorImages[v.kategori] || vendorImages.WO;

// ---------- Wilayah bertingkat: Provinsi -> Kota/Kabupaten -> Kecamatan ----------
async function loadWilayah() {
  if (wilayahCache) return wilayahCache;
  const [provinsi, kota] = await Promise.all([
    api("/wilayah/provinsi"),
    api("/wilayah/kota"),
  ]);
  wilayahCache = { provinsi, kota };
  return wilayahCache;
}
async function kecamatanDi(idKota) {
  if (!idKota) return [];
  if (!kecamatanCache[idKota])
    kecamatanCache[idKota] = await api("/wilayah/kecamatan?kota=" + encodeURIComponent(idKota));
  return kecamatanCache[idKota];
}
const sama = (a, b) => String(a ?? "") === String(b ?? "");
const namaProvinsi = (id) =>
  (wilayahCache?.provinsi || []).find((p) => sama(p.id, id))?.nama || "";
const cariKota = (id) => (wilayahCache?.kota || []).find((k) => sama(k.id, id));
function opsiHtml(list, terpilih, placeholder, label = "nama") {
  return (
    `<option value="">${h(placeholder)}</option>` +
    list
      .map(
        (x) =>
          `<option value="${h(x.id)}" ${sama(x.id, terpilih) ? "selected" : ""}>${h(typeof label === "function" ? label(x) : x[label])}</option>`,
      )
      .join("")
  );
}
// Tanpa provinsi dipilih, daftar kota menampilkan semua kota + nama provinsinya,
// sehingga pengguna boleh memilih kota lebih dulu.
function kotaOpsiHtml(idProvinsi, terpilih, placeholder) {
  const list = (wilayahCache?.kota || []).filter(
    (k) => !idProvinsi || sama(k.provinsiId, idProvinsi),
  );
  return opsiHtml(list, terpilih, placeholder, (k) =>
    idProvinsi ? k.label : `${k.label} — ${namaProvinsi(k.provinsiId)}`,
  );
}

// ---------- Tampilan vendor ----------
const hargaTeks = (v) =>
  Number(v.hargaMaks) > Number(v.harga)
    ? `${rupiah(v.harga)} – ${rupiah(v.hargaMaks)}`
    : rupiah(v.harga);
const lokasiTeks = (v) =>
  [v.kecamatanNama, v.kotaLabel].filter(Boolean).join(", ");
// Nomor WhatsApp internasional: 0812... -> 62812...
function waLink(telepon) {
  let digit = String(telepon || "").replace(/\D/g, "");
  if (!digit) return "";
  if (digit.startsWith("0")) digit = "62" + digit.slice(1);
  return "https://wa.me/" + digit;
}
const PIN_ICON =
  '<svg viewBox="0 0 24 24" width="13" height="13" aria-hidden="true"><path fill="currentColor" d="M12 2a7 7 0 0 0-7 7c0 5.2 7 13 7 13s7-7.8 7-13a7 7 0 0 0-7-7Zm0 9.5A2.5 2.5 0 1 1 12 6.5a2.5 2.5 0 0 1 0 5Z"/></svg>';
// Tombol aksi untuk item timeline: langsung membuka halaman yang perlu dikerjakan
function timelineAksi(e) {
  const tombol = (attr, teks) => `<button type="button" class="chip-button" ${attr}>${teks}</button>`;
  let isi = "";
  if (e.sumber === "checklist" && e.idTerkait) {
    if (e.status !== "selesai") isi = tombol(`data-selesaikan-tugas="${e.idTerkait}"`, "✓ Tandai selesai");
  } else if (e.sumber === "jadwal") {
    if (KATEGORI.includes(e.label)) {
      isi =
        e.status === "selesai"
          ? tombol('data-goto="paket"', "Lihat vendor terpilih")
          : tombol(`data-goto-vendor="${h(e.label)}"`, `Pilih vendor ${h(e.label)} →`) +
            tombol('data-goto="paket"', "Lihat paket");
    } else if (e.label === "Perencanaan") {
      isi = tombol('data-goto="plan"', "Isi konsep →") + tombol('data-goto="budget"', "Atur budget →");
    } else if (e.label === "Vendor") {
      isi = tombol('data-goto="paket"', "Lihat vendor terpilih →");
    } else if (e.label === "Hari H") {
      isi = tombol('data-goto="reports"', "Lihat laporan →");
    }
  }
  return isi ? `<div class="timeline-aksi">${isi}</div>` : "";
}
function vendorCards(list) {
  const kosong = Object.values(vendorFilter).some(Boolean) || vendorCategory !== "All" || vendorTingkat.size
    ? "Belum ada vendor yang cocok dengan filter ini. Coba ubah lokasi, kategori, harga, atau kata pencarian."
    : "Belum ada vendor.";
  return (
    list
      .map((v) => {
        const wa = waLink(v.telepon);
        const lokasi = lokasiTeks(v);
        return `<article class="card vendor-card"><div class="vendor-image"><img src="${h(vendorPhoto(v))}" alt="${h(v.nama)}" loading="lazy"></div><div class="vendor-body"><h3>${h(v.nama)}</h3><div class="vendor-category">${h(v.kategori)} <span class="tier-badge tier-${h(v.tingkat)}">${h(TIER_LABEL[v.tingkat] || v.tingkat)}</span></div>${lokasi ? `<div class="vendor-loc" title="${h([v.alamat, v.kecamatanNama, v.kotaLabel, v.provinsiNama].filter(Boolean).join(", "))}">${PIN_ICON}<span>${h(lokasi)}</span></div>` : '<div class="vendor-loc muted-loc">Lokasi belum diatur</div>'}${v.alamat ? `<div class="vendor-address">${h(v.alamat)}</div>` : ""}${v.deskripsi ? `<p class="vendor-desc">${h(v.deskripsi)}</p>` : ""}<div class="vendor-bottom"><strong class="vendor-price">${h(hargaTeks(v))}</strong><div class="vendor-actions">${wa ? `<a class="wa-link" href="${h(wa)}" target="_blank" rel="noopener noreferrer" title="${h(v.telepon)}">WhatsApp</a>` : ""}<button class="${v.dipilih ? "secondary" : "primary"} small" data-vendor="${v.id}" data-action="${v.dipilih ? "batal" : "pilih"}">${v.dipilih ? "✓ Dipilih" : "Pilih"}</button></div></div></div></article>`;
      })
      .join("") || emptyState(kosong)
  );
}
function vendorQuery() {
  const p = new URLSearchParams();
  if (vendorFilter.provinsi) p.set("provinsi", vendorFilter.provinsi);
  if (vendorFilter.kota) p.set("kota", vendorFilter.kota);
  if (vendorFilter.kecamatan) p.set("kecamatan", vendorFilter.kecamatan);
  if (vendorCategory !== "All") p.set("kategori", vendorCategory);
  if (vendorFilter.q.trim()) p.set("q", vendorFilter.q.trim());
  const q = p.toString();
  return q ? "?" + q : "";
}
// Filter tingkat harga (klien): digabung dengan filter kategori/lokasi/pencarian dari server
function filteredVendors() {
  return vendorsCache.filter(
    (v) => vendorTingkat.size === 0 || vendorTingkat.has(v.tingkat),
  );
}
// Keterangan batas harga untuk kategori yang sedang dipilih
function batasText(kategori) {
  const b = batasCache.find((x) => x.kategori === kategori);
  if (!b) return "";
  return `<p class="muted tingkat-info">Batas harga ${h(kategori)}: Hemat sampai ${rupiah(b.batasHemat)}, Menengah sampai ${rupiah(b.batasMenengah)}, Premium di atasnya.</p>`;
}
function vendorRingkasan() {
  const kota = cariKota(vendorFilter.kota);
  const prov = namaProvinsi(vendorFilter.provinsi);
  const kec = vendorFilter.kecamatan
    ? (kecamatanCache[vendorFilter.kota] || []).find((c) => sama(c.id, vendorFilter.kecamatan))?.nama
    : "";
  const lokasi = [kec && "Kec. " + kec, kota?.label, prov].filter(Boolean).join(", ");
  return `${vendorsCache.length} vendor ditemukan${lokasi ? " di " + lokasi : ""}`;
}
function vendorFilterPanel(kecamatan) {
  const f = vendorFilter;
  return `<section class="card vendor-filter" id="vendor-filter"><div class="filter-grid"><label>Provinsi<select id="f-provinsi">${opsiHtml((wilayahCache?.provinsi || []), f.provinsi, "Semua provinsi")}</select></label><label>Kota / Kabupaten<select id="f-kota">${kotaOpsiHtml(f.provinsi, f.kota, "Semua kota/kabupaten")}</select></label><label><span>Kecamatan <small>(opsional)</small></span><select id="f-kec" ${f.kota ? "" : "disabled"}>${opsiHtml(kecamatan, f.kecamatan, f.kota ? "Semua kecamatan" : "Pilih kota dulu")}</select></label><label>Cari nama vendor<input id="vendor-search" type="search" maxlength="100" value="${h(f.q)}" placeholder="Contoh: Royal"></label></div><div class="filter-foot"><span class="muted" id="vendor-count">${h(vendorRingkasan())}</span><button class="link-button" type="button" id="filter-reset">Reset filter</button></div></section>`;
}
// Mengambil ulang daftar vendor sesuai filter tanpa memuat ulang seluruh halaman
async function terapkanFilter(bangunUlangPilihan) {
  const nomor = ++filterSeq;
  try {
    const kecamatan = await kecamatanDi(vendorFilter.kota);
    const data = await api("/vendors" + vendorQuery());
    if (nomor !== filterSeq || page !== "vendors") return; // hasil usang
    vendorsCache = data;
    if (bangunUlangPilihan) {
      $("#f-provinsi").innerHTML = opsiHtml(wilayahCache.provinsi, vendorFilter.provinsi, "Semua provinsi");
      $("#f-kota").innerHTML = kotaOpsiHtml(vendorFilter.provinsi, vendorFilter.kota, "Semua kota/kabupaten");
      const kec = $("#f-kec");
      kec.innerHTML = opsiHtml(kecamatan, vendorFilter.kecamatan, vendorFilter.kota ? "Semua kecamatan" : "Pilih kota dulu");
      kec.disabled = !vendorFilter.kota;
    }
    $("#vendor-grid").innerHTML = vendorCards(filteredVendors());
    $("#vendor-count").textContent = vendorRingkasan();
    const batasInfo = $("#batas-info");
    if (batasInfo) batasInfo.innerHTML = batasText(vendorCategory);
    $("#content").querySelectorAll("[data-category]").forEach((b) =>
      b.classList.toggle("active", b.dataset.category === vendorCategory),
    );
    bindVendorButtons();
  } catch (e) {
    notify(e.message);
  }
}
function bindVendorFilters() {
  if (!$("#vendor-filter")) return;
  const f = vendorFilter;
  $("#f-provinsi").onchange = (e) => {
    f.provinsi = e.target.value;
    const kota = cariKota(f.kota);
    if (kota && f.provinsi && !sama(kota.provinsiId, f.provinsi)) {
      f.kota = "";
      f.kecamatan = "";
    }
    terapkanFilter(true);
  };
  $("#f-kota").onchange = (e) => {
    f.kota = e.target.value;
    f.kecamatan = "";
    const kota = cariKota(f.kota);
    if (kota) f.provinsi = String(kota.provinsiId); // memilih kota otomatis mengisi provinsinya
    terapkanFilter(true);
  };
  $("#f-kec").onchange = (e) => {
    f.kecamatan = e.target.value;
    terapkanFilter(false);
  };
  const cari = $("#vendor-search");
  cari.oninput = () => {
    clearTimeout(cari._timer);
    cari._timer = setTimeout(() => {
      f.q = cari.value;
      terapkanFilter(false);
    }, 250);
  };
  $("#filter-reset").onclick = () => {
    Object.assign(f, { provinsi: "", kota: "", kecamatan: "", q: "" });
    vendorCategory = "All";
    $("#vendor-search").value = "";
    terapkanFilter(true);
  };
}
function taskRows(tasks) {
  return (
    tasks
      .map(
        (t) =>
          `<div class="task-item"><input class="task-check" type="checkbox" ${t.selesai ? "checked" : ""} data-complete="${t.id}" data-status="${t.selesai ? "selesai" : "pending"}" aria-label="Tandai ${h(t.judul)} selesai"><div class="task-copy"><strong>${h(t.judul)}</strong><small>${h(t.kategori)}${t.tenggat ? " • Due " + h(dateText(t.tenggat)) : ""}</small></div><button class="link-button" data-delete-task="${t.id}" aria-label="Hapus tugas ${h(t.judul)}">Hapus</button></div>`,
      )
      .join("") || emptyState("Tidak ada tugas tambahan pada filter ini.")
  );
}
async function runAction(action, success = "Perubahan berhasil disimpan.") {
  try {
    await action();
    notify(success);
    await render();
  } catch (e) {
    notify("Gagal: " + e.message);
  }
}
function bindPage() {
  $("#plan-form")?.addEventListener("submit", (e) => {
    e.preventDefault();
    const d = Object.fromEntries(new FormData(e.currentTarget));
    d.jumlahTamu = Number(d.jumlahTamu);
    runAction(
      () => api("/wedding-plan", "PUT", d),
      "Wedding Plan berhasil disimpan.",
    );
  });
  $("#budget-form")?.addEventListener("submit", (e) => {
    e.preventDefault();
    const d = Object.fromEntries(new FormData(e.currentTarget));
    runAction(
      () => api("/budget", "PUT", { total: Number(d.total) }),
      "Anggaran berhasil disimpan.",
    );
  });
  $("#content")
    .querySelectorAll("[data-vendor]")
    .forEach(
      (b) =>
        (b.onclick = () =>
          runAction(
            () =>
              api(`/vendors/${b.dataset.vendor}/${b.dataset.action}`, "POST"),
            b.dataset.action === "pilih"
              ? "Vendor berhasil dipilih."
              : "Vendor berhasil dibatalkan.",
          )),
    );
  bindVendorFilters();
  $("#content")
    .querySelectorAll("[data-category]")
    .forEach(
      (b) =>
        (b.onclick = () => {
          vendorCategory = b.dataset.category;
          terapkanFilter(false);
        }),
    );
  $("#content")
    .querySelectorAll("[data-tingkat]")
    .forEach(
      (b) =>
        (b.onclick = () => {
          const k = b.dataset.tingkat;
          if (vendorTingkat.has(k)) vendorTingkat.delete(k);
          else vendorTingkat.add(k);
          renderVendorGrid();
        }),
    );
  $("#content")
    .querySelector("[data-tingkat-reset]")
    ?.addEventListener("click", () => {
      vendorTingkat.clear();
      renderVendorGrid();
    });
  $("#content")
    .querySelectorAll("[data-save-batas]")
    .forEach(
      (btn) =>
        (btn.onclick = () => {
          const k = btn.dataset.saveBatas;
          const hemat = Number($(`[data-batas-hemat="${k}"]`).value);
          const menengah = Number($(`[data-batas-menengah="${k}"]`).value);
          runAction(
            () =>
              api("/admin/batas-harga", "PUT", {
                kategori: k,
                batasHemat: hemat,
                batasMenengah: menengah,
              }),
            "Batas harga " + k + " disimpan.",
          );
        }),
    );
  $("#show-task-form")?.addEventListener("click", () => {
    $("#task-form").hidden = false;
    $("#show-task-form").hidden = true;
  });
  $("#cancel-task")?.addEventListener("click", () => {
    $("#task-form").hidden = true;
    $("#show-task-form").hidden = false;
  });
  $("#task-form")?.addEventListener("submit", (e) => {
    e.preventDefault();
    const d = Object.fromEntries(new FormData(e.currentTarget));
    runAction(
      () => api("/checklist", "POST", d),
      "Tugas berhasil ditambahkan.",
    );
  });
  $("#content")
    .querySelectorAll(".task-tab")
    .forEach((tab) => {
      tab.onclick = async () => {
        $("#content").querySelectorAll(".task-tab").forEach((t) => t.classList.remove("active"));
        tab.classList.add("active");
        try {
          const d = await api(
            "/checklist?status=" + encodeURIComponent(tab.dataset.filter),
          );
          $("#task-auto").innerHTML = tugasOtomatisRows(d.otomatis || []);
          $("#task-list").innerHTML = taskRows(d.tugas || []);
          bindTaskButtons();
        } catch (err) {
          notify(err.message);
        }
      };
    });
  $("#content")
    .querySelectorAll("[data-complete]")
    .forEach((b) => {
      b.onchange = () => {
        if (b.checked) {
          runAction(
            () => api(`/checklist/${b.dataset.complete}/selesai`, "POST"),
            "Tugas ditandai selesai.",
          );
        } else {
          runAction(
            () => api(`/checklist/${b.dataset.complete}/batal-selesai`, "POST"),
            "Tugas ditandai belum selesai.",
          );
        }
      };
    });
  $("#print-report")?.addEventListener("click", () => window.print());
  $("#export-excel")?.addEventListener("click", () =>
    unduh("/reports/excel", "laporan_wedora.xlsx"),
  );
  $("#rekap-excel")?.addEventListener("click", () =>
    unduh("/admin/rekap/excel", "rekap_vendor_wedora.xlsx"),
  );
  // Rekap admin: buka/tutup rekap lengkap satu pengguna
  $("#content")
    .querySelectorAll("tr.rekap-user")
    .forEach((tr) => {
      const id = Number(tr.dataset.rekapUser);
      tr.onclick = () => aturRekapTerbuka(rekapTerbuka === id ? null : id);
    });
  if (rekapTerbuka !== null) {
    if ($(`#rekap-detail-${rekapTerbuka}`)) muatRekapPengguna(rekapTerbuka);
    else rekapTerbuka = null; // pengguna sudah tidak ada
  }
  // Cetak rekap saja (bagian lain halaman Admin disembunyikan saat mencetak)
  $("#rekap-print")?.addEventListener("click", () => {
    const statistik = $("#rekap-statistik");
    const tadinyaTerbuka = statistik?.open;
    if (statistik) statistik.open = true;
    document.body.classList.add("print-rekap");
    window.print();
    document.body.classList.remove("print-rekap");
    if (statistik) statistik.open = tadinyaTerbuka;
  });
  $("#content")
    .querySelectorAll("[data-paket]")
    .forEach((b) => (b.onclick = () => gantiPaket(b.dataset.paket)));
  bindPaketEditor();
  $("#content")
    .querySelectorAll("[data-tingkat-saran]")
    .forEach(
      (b) =>
        (b.onclick = () => {
          vendorTingkat.clear();
          vendorTingkat.add(b.dataset.tingkatSaran);
          renderVendorGrid();
        }),
    );
  const totalInput = $("#budget-form")?.elements.total;
  if (totalInput)
    totalInput.oninput = () => {
      $("#tier-meter").innerHTML = tierMeter(Number(totalInput.value), batasAnggaranCache);
    };
  $("#content")
    .querySelectorAll("[data-delete-task]")
    .forEach(
      (b) =>
        (b.onclick = () => {
          if (confirm("Hapus tugas ini?"))
            runAction(
              () => api("/checklist/" + b.dataset.deleteTask, "DELETE"),
              "Tugas dihapus.",
            );
        }),
    );
  $("#show-expense-form")?.addEventListener("click", () => {
    $("#expense-form").hidden = false;
    $("#show-expense-form").hidden = true;
  });
  $("#cancel-expense")?.addEventListener("click", () => {
    $("#expense-form").hidden = true;
    $("#show-expense-form").hidden = false;
  });
  $("#expense-form")?.addEventListener("submit", (e) => {
    e.preventDefault();
    const d = Object.fromEntries(new FormData(e.currentTarget));
    d.jumlah = Number(d.jumlah);
    runAction(
      () => api("/budget/pengeluaran", "POST", d),
      "Pengeluaran berhasil ditambahkan.",
    );
  });
  $("#content")
    .querySelectorAll("[data-delete-expense]")
    .forEach(
      (b) =>
        (b.onclick = () =>
          runAction(
            () => api("/budget/pengeluaran/" + b.dataset.deleteExpense, "DELETE"),
            "Pengeluaran dihapus.",
          )),
    );
  $("#profile-form")?.addEventListener("submit", (e) => {
    e.preventDefault();
    const d = Object.fromEntries(new FormData(e.currentTarget));
    runAction(async () => {
      await api("/me", "PUT", d);
      await refreshMe();
    }, "Nama berhasil diperbarui.");
  });
  $("#password-form")?.addEventListener("submit", (e) => {
    e.preventDefault();
    const d = Object.fromEntries(new FormData(e.currentTarget));
    if (d.passwordBaru !== d.konfirmasi) {
      notify("Konfirmasi password baru belum sama.");
      return;
    }
    if (d.passwordBaru.length < 8 || !/[a-zA-Z]/.test(d.passwordBaru) || !/[0-9]/.test(d.passwordBaru)) {
      notify("Password minimal 8 karakter dan harus mengandung huruf dan angka.");
      return;
    }
    runAction(() => api("/me/password", "PUT", d), "Password berhasil diubah.");
  });
  $("#show-event-form")?.addEventListener("click", () => {
    $("#event-form").hidden = false;
    $("#show-event-form").hidden = true;
  });
  $("#cancel-event")?.addEventListener("click", () => {
    $("#event-form").hidden = true;
    $("#show-event-form").hidden = false;
  });
  $("#event-form")?.addEventListener("submit", (e) => {
    e.preventDefault();
    const d = Object.fromEntries(new FormData(e.currentTarget));
    runAction(() => api("/timeline", "POST", d), "Event berhasil ditambahkan.");
  });
  $("#content")
    .querySelectorAll("[data-delete-event]")
    .forEach(
      (b) =>
        (b.onclick = () =>
          runAction(
            () => api("/timeline/" + b.dataset.deleteEvent, "DELETE"),
            "Event dihapus.",
          )),
    );
  $("#content")
    .querySelectorAll("[data-photo-vendor]")
    .forEach(
      (input) =>
        (input.onchange = () => {
          const file = input.files[0];
          if (!file) return;
          if (file.size > 2 * 1024 * 1024) {
            notify("Ukuran foto maksimal 2 MB.");
            input.value = "";
            return;
          }
          const form = new FormData();
          form.append("foto", file);
          runAction(
            () => api(`/vendors/${input.dataset.photoVendor}/foto`, "POST", form),
            "Foto vendor berhasil diperbarui.",
          );
        }),
    );
  $("#content")
    .querySelectorAll("[data-reset-photo]")
    .forEach(
      (b) =>
        (b.onclick = () =>
          runAction(
            () => api(`/vendors/${b.dataset.resetPhoto}/foto`, "DELETE"),
            "Foto vendor dikembalikan ke gambar bawaan.",
          )),
    );
  $("#settings-logout")?.addEventListener("click", logout);

  $("#content")
    .querySelectorAll("[data-selesaikan-tugas]")
    .forEach(
      (b) =>
        (b.onclick = () =>
          runAction(
            () => api(`/checklist/${b.dataset.selesaikanTugas}/selesai`, "POST"),
            "Tugas ditandai selesai.",
          )),
    );
  $("#content")
    .querySelectorAll("[data-role-user]")
    .forEach(
      (sel) =>
        (sel.onchange = async () => {
          try {
            await api(`/admin/users/${sel.dataset.roleUser}/role`, "PUT", {
              role: sel.value,
            });
            notify("Role pengguna diperbarui.");
            if (
              currentUser &&
              String(currentUser.id) === sel.dataset.roleUser
            ) {
              await refreshMe();
              if (currentUser.role !== "admin") {
                navigate("dashboard");
                return;
              }
            }
          } catch (e) {
            notify("Gagal: " + e.message);
          }
          await render();
        }),
    );
  const vForm = $("#vendor-admin-form");
  if (vForm) {
    const fotoInput = vForm.elements.foto;
    const preview = $("#vendor-form-preview");
    let previewUrl = "";
    const tampilkanPreview = (src) => {
      preview.src = src || "";
      preview.hidden = !src;
    };
    const lepasPreview = () => {
      if (previewUrl) URL.revokeObjectURL(previewUrl);
      previewUrl = "";
    };
    fotoInput.onchange = () => {
      lepasPreview();
      const file = fotoInput.files[0];
      if (file && file.size > 2 * 1024 * 1024) {
        notify("Ukuran foto maksimal 2 MB.");
        fotoInput.value = "";
      } else if (file) {
        previewUrl = URL.createObjectURL(file);
        tampilkanPreview(previewUrl);
        return;
      }
      tampilkanPreview(vForm.dataset.fotoLama || "");
    };

    // ---- Lokasi bertingkat di form: Provinsi -> Kota/Kabupaten -> Kecamatan ----
    const selProv = vForm.elements.provinsiId;
    const selKota = vForm.elements.kotaId;
    const selKec = vForm.elements.kecamatanId;
    async function isiPilihanLokasi(nilai = {}) {
      const { provinsiId = "", kotaId = "", kecamatanId = "" } = nilai;
      selProv.innerHTML = opsiHtml(wilayahCache.provinsi, provinsiId, "Pilih provinsi");
      selKota.innerHTML = provinsiId
        ? kotaOpsiHtml(provinsiId, kotaId, "Pilih kota/kabupaten")
        : '<option value="">Pilih provinsi dulu</option>';
      selKota.disabled = !provinsiId;
      const kecamatan = kotaId ? await kecamatanDi(kotaId) : [];
      selKec.innerHTML = opsiHtml(kecamatan, kecamatanId, kotaId ? "Tanpa kecamatan" : "Pilih kota dulu");
      selKec.disabled = !kotaId;
    }
    selProv.onchange = () => isiPilihanLokasi({ provinsiId: selProv.value });
    selKota.onchange = () =>
      isiPilihanLokasi({ provinsiId: selProv.value, kotaId: selKota.value });
    isiPilihanLokasi();

    // ---- Tambah kota/kabupaten atau kecamatan yang belum ada di daftar ----
    const boxKota = $("#add-kota-box");
    const boxKec = $("#add-kec-box");
    const tutupKotaBox = () => {
      boxKota.hidden = true;
      $("#kota-baru-nama").value = "";
    };
    const tutupKecBox = () => {
      boxKec.hidden = true;
      $("#kec-baru-nama").value = "";
    };
    $("#show-add-kota").onclick = () => {
      if (!selProv.value) return notify("Pilih provinsi terlebih dahulu.");
      tutupKecBox();
      boxKota.hidden = false;
      $("#kota-baru-nama").focus();
    };
    $("#show-add-kec").onclick = () => {
      if (!selKota.value) return notify("Pilih kota/kabupaten terlebih dahulu.");
      tutupKotaBox();
      boxKec.hidden = false;
      $("#kec-baru-nama").focus();
    };
    $("#cancel-kota").onclick = tutupKotaBox;
    $("#cancel-kec").onclick = tutupKecBox;
    const simpanKota = async () => {
      const nama = $("#kota-baru-nama").value.trim();
      if (!nama) return notify("Nama kota/kabupaten wajib diisi.");
      try {
        const baru = await api("/wilayah/kota", "POST", {
          provinsiId: Number(selProv.value),
          nama,
          tipe: $("#kota-baru-tipe").value,
        });
        wilayahCache.kota.push({
          id: baru.id, provinsiId: baru.provinsiId, nama: baru.nama, tipe: baru.tipe, label: baru.label,
        });
        wilayahCache.kota.sort((a, b) => a.nama.localeCompare(b.nama, "id"));
        tutupKotaBox();
        await isiPilihanLokasi({ provinsiId: selProv.value, kotaId: baru.id });
        notify(`${baru.label} ditambahkan.`);
      } catch (e) {
        notify("Gagal: " + e.message);
      }
    };
    const simpanKec = async () => {
      const nama = $("#kec-baru-nama").value.trim();
      if (!nama) return notify("Nama kecamatan wajib diisi.");
      try {
        const baru = await api("/wilayah/kecamatan", "POST", { kotaId: Number(selKota.value), nama });
        delete kecamatanCache[selKota.value]; // muat ulang dari server (urut abjad)
        tutupKecBox();
        await isiPilihanLokasi({ provinsiId: selProv.value, kotaId: selKota.value, kecamatanId: baru.id });
        notify(`Kecamatan ${baru.nama} ditambahkan.`);
      } catch (e) {
        notify("Gagal: " + e.message);
      }
    };
    $("#save-kota").onclick = simpanKota;
    $("#save-kec").onclick = simpanKec;
    // Enter di kolom ini menyimpan wilayah, bukan mengirim seluruh form vendor
    for (const [id, aksi] of [["#kota-baru-nama", simpanKota], ["#kec-baru-nama", simpanKec]])
      $(id).addEventListener("keydown", (e) => {
        if (e.key !== "Enter") return;
        e.preventDefault();
        aksi();
      });

    const reset = () => {
      vForm.reset();
      lepasPreview();
      delete vForm.dataset.editId;
      delete vForm.dataset.fotoLama;
      tampilkanPreview("");
      tutupKotaBox();
      tutupKecBox();
      isiPilihanLokasi();
      $("#vendor-form-title").textContent = "Tambah Vendor";
      $("#vendor-form-submit").textContent = "Tambah Vendor";
      $("#vendor-form-cancel").hidden = true;
    };
    vForm.addEventListener("submit", async (e) => {
      e.preventDefault();
      const tombol = $("#vendor-form-submit");
      const file = fotoInput.files[0];
      const el = vForm.elements;
      const d = {
        nama: el.nama.value,
        kategori: el.kategori.value,
        deskripsi: el.deskripsi.value,
        telepon: el.telepon.value,
        provinsiId: Number(el.provinsiId.value) || 0,
        kotaId: Number(el.kotaId.value) || 0,
        kecamatanId: Number(el.kecamatanId.value) || 0,
        alamat: el.alamat.value,
        harga: Number(el.harga.value),
        hargaMaks: Number(el.hargaMaks.value) || 0,
        tingkat: el.tingkat.value,
      };
      if (!d.provinsiId || !d.kotaId) {
        notify("Pilih provinsi dan kota/kabupaten vendor.");
        return;
      }
      if (d.hargaMaks && d.hargaMaks < d.harga) {
        notify("Harga maksimum tidak boleh lebih kecil dari harga mulai.");
        return;
      }
      const id = vForm.dataset.editId;
      const lama = id ? adminVendors.find((x) => String(x.id) === id) : null;
      const dataBerubah =
        !lama ||
        lama.nama !== d.nama.trim() ||
        lama.kategori !== d.kategori ||
        Number(lama.harga) !== d.harga ||
        Number(lama.hargaMaks || 0) !== d.hargaMaks ||
        (lama.deskripsi || "") !== d.deskripsi.trim() ||
        (lama.telepon || "") !== d.telepon.trim() ||
        (lama.alamat || "") !== d.alamat.trim() ||
        Number(lama.provinsiId || 0) !== d.provinsiId ||
        Number(lama.kotaId || 0) !== d.kotaId ||
        Number(lama.kecamatanId || 0) !== d.kecamatanId ||
        (lama.tingkatManual || "otomatis") !== (d.tingkat || "otomatis");
      tombol.disabled = true;
      let idVendor = id;
      try {
        if (!id) idVendor = (await api("/vendors", "POST", d)).id;
        else if (dataBerubah) await api("/vendors/" + id, "PUT", d);
      } catch (err) {
        notify("Gagal: " + err.message);
        tombol.disabled = false;
        return;
      }
      let pesan = id ? "Vendor berhasil diubah." : "Vendor berhasil ditambahkan.";
      if (file) {
        const form = new FormData();
        form.append("foto", file);
        try {
          await api(`/vendors/${idVendor}/foto`, "POST", form);
          pesan = id
            ? "Vendor dan foto berhasil diperbarui."
            : "Vendor dan foto berhasil ditambahkan.";
        } catch (err) {
          pesan =
            (id ? "Data vendor tersimpan" : "Vendor ditambahkan") +
            ", tetapi foto gagal diunggah: " +
            err.message;
        }
      } else if (id && !dataBerubah) {
        pesan = "Tidak ada perubahan.";
      }
      lepasPreview();
      notify(pesan);
      await render();
    });
    $("#vendor-form-cancel").addEventListener("click", reset);
    $("#content")
      .querySelectorAll("[data-edit-vendor]")
      .forEach(
        (b) =>
          (b.onclick = async () => {
            const v = adminVendors.find(
              (x) => String(x.id) === b.dataset.editVendor,
            );
            if (!v) return;
            const el = vForm.elements;
            vForm.dataset.editId = v.id;
            el.nama.value = v.nama;
            el.kategori.value = v.kategori;
            el.deskripsi.value = v.deskripsi || "";
            el.telepon.value = v.telepon || "";
            el.alamat.value = v.alamat || "";
            el.harga.value = v.harga;
            el.hargaMaks.value = Number(v.hargaMaks) > 0 ? v.hargaMaks : "";
            el.tingkat.value = v.tingkatManual || "otomatis";
            fotoInput.value = "";
            lepasPreview();
            tutupKotaBox();
            tutupKecBox();
            vForm.dataset.fotoLama = vendorPhoto(v);
            tampilkanPreview(vForm.dataset.fotoLama);
            $("#vendor-form-title").textContent = "Ubah Vendor";
            $("#vendor-form-submit").textContent = "Simpan Perubahan";
            $("#vendor-form-cancel").hidden = false;
            vForm.scrollIntoView({ behavior: "smooth" });
            try {
              await isiPilihanLokasi({
                provinsiId: v.provinsiId || "",
                kotaId: v.kotaId || "",
                kecamatanId: v.kecamatanId || "",
              });
            } catch (err) {
              notify("Gagal memuat lokasi vendor: " + err.message);
            }
          }),
      );
    $("#content")
      .querySelectorAll("[data-delete-vendor]")
      .forEach(
        (b) =>
          (b.onclick = () => {
            if (confirm("Hapus vendor ini dari katalog?"))
              runAction(
                () => api("/vendors/" + b.dataset.deleteVendor, "DELETE"),
                "Vendor dihapus.",
              );
          }),
      );
  }
}
// ---------- Rekap lengkap satu pengguna (halaman Admin) ----------
function rekapPenggunaHtml(d) {
  const b = d.budget;
  const persen = Math.min(100, Number(b.persenTerpakai) || 0);
  const info = (label, isi) =>
    `<div><span class="muted">${label}</span><strong>${isi ? h(isi) : '<span class="muted">Belum diisi</span>'}</strong></div>`;
  const vendorRows = d.vendorDipilih
    .map(
      (v) =>
        `<tr><td>${h(v.kategori)}</td><td>${h(v.nama)}${v.waktuPilih ? `<small class="muted" style="display:block">Dipilih ${h(v.waktuPilih)}</small>` : ""}</td><td>${tierBadge(v.tingkat)}</td><td class="money">${rupiah(v.harga)}</td></tr>`,
    )
    .join("");
  const vendorTabel = vendorRows
    ? `<div class="tablewrap"><table class="rekap-mini"><thead><tr><th>Kategori</th><th>Vendor</th><th>Tingkat</th><th class="th-money">Harga</th></tr></thead><tbody>${vendorRows}<tr class="total-row"><td colspan="3">Total harga vendor</td><td class="money">${rupiah(d.totalHargaVendor)}</td></tr></tbody></table></div>`
    : emptyState("Belum memilih vendor.");
  const kosong = d.kategoriKosong.length
    ? `<p class="rekap-kosong"><strong>Belum ada vendor:</strong> ${d.kategoriKosong.map(h).join(", ")}</p>`
    : `<p class="rekap-kosong paket-ok">✓ Semua kategori sudah punya vendor.</p>`;
  const anggaranRows = d.perKategori
    .map(
      (x) =>
        `<tr><td>${h(x.kategori)}</td><td class="money">${rupiah(x.jumlah)}</td><td class="money">${percent(b.total ? (100 * x.jumlah) / b.total : 0)}</td></tr>`,
    )
    .join("");
  const anggaranTabel = anggaranRows
    ? `<div class="tablewrap"><table class="rekap-mini"><thead><tr><th>Kategori</th><th class="th-money">Terpakai</th><th class="th-money">% Budget</th></tr></thead><tbody>${anggaranRows}<tr class="total-row"><td>Total terpakai</td><td class="money">${rupiah(b.terpakai)}</td><td class="money">${percent(b.persenTerpakai)}</td></tr></tbody></table></div>`
    : emptyState("Belum ada pengeluaran.");
  const manual = d.pengeluaran.filter((e) => !e.vendorId);
  const manualHtml = manual.length
    ? `<h4 class="rekap-sub">Pengeluaran lain (di luar vendor)</h4>${manual.map((e) => `<div class="category-row"><span>${h(e.deskripsi)}<small class="expense-meta">${h(e.kategori)}</small></span><strong>${rupiah(e.jumlah)}</strong></div>`).join("")}`
    : "";
  const tanggal = d.tanggal ? dateText(d.tanggal) : "";
  return `<div class="rekap-head"><div><h3>${h(d.pengguna.nama)}</h3><span class="muted">${h(d.pengguna.email)} · ${h(d.pengguna.role)}</span></div><button type="button" class="primary small" data-rekap-excel="${d.pengguna.id}" data-rekap-nama="${h(d.pengguna.nama)}">⬇ Excel pengguna ini</button></div><div class="rekap-info">${info("Pasangan", d.pasangan)}${info("Tanggal Pernikahan", tanggal)}${info("Lokasi", d.lokasi)}${info("Jumlah Tamu", d.jumlahTamu ? `${d.jumlahTamu} orang` : "")}${info("Konsep", d.konsep)}</div><div class="rekap-budget"><div><span class="muted">Total Budget</span><strong>${rupiah(b.total)}</strong></div><div><span class="muted">Terpakai</span><strong>${rupiah(b.terpakai)}</strong></div><div><span class="muted">Sisa Budget</span><strong>${rupiah(b.sisa)}</strong></div><div><span class="muted">Tingkat Anggaran</span><strong>${d.tingkatAnggaran ? tierBadge(d.tingkatAnggaran) : '<span class="muted">Belum diatur</span>'}</strong></div><div class="rekap-budget-bar"><span class="muted">Penggunaan budget ${percent(persen)}</span><div class="progress"><span style="width:${persen}%"></span></div></div></div><div class="rekap-kolom"><section><h4 class="rekap-sub">Vendor Dipilih <span class="pill">${d.kategoriTerisi} / ${d.jumlahKategori} kategori</span></h4>${vendorTabel}${kosong}</section><section><h4 class="rekap-sub">Rincian Anggaran</h4>${anggaranTabel}${manualHtml}<div class="rekap-progres"><div class="progress-row"><span>Checklist selesai</span><strong>${d.checklist.selesai} / ${d.checklist.total}</strong></div><div class="progress"><span style="width:${d.checklist.total ? (100 * d.checklist.selesai) / d.checklist.total : 0}%"></span></div><div class="progress-row"><span>Persiapan keseluruhan</span><strong>${percent(d.persiapanPersen)}</strong></div><div class="progress"><span style="width:${Math.min(100, Number(d.persiapanPersen) || 0)}%"></span></div></div></section></div>`;
}
async function muatRekapPengguna(id) {
  const box = $(`#rekap-detail-${id} .rekap-detail-box`);
  if (!box) return;
  box.innerHTML = emptyState("Memuat rekap...");
  try {
    box.innerHTML = rekapPenggunaHtml(await api(`/admin/rekap/pengguna/${id}`));
    box.querySelector("[data-rekap-excel]")?.addEventListener("click", (e) => {
      const b = e.currentTarget;
      const nama = (b.dataset.rekapNama || "pengguna").replace(/[^\w-]+/g, "_");
      unduh(`/admin/rekap/pengguna/${b.dataset.rekapExcel}/excel`, `rekap_${nama}.xlsx`);
    });
  } catch (e) {
    box.innerHTML = emptyState("Rekap gagal dimuat: " + e.message);
  }
}
// Hanya satu pengguna yang terbuka: membuka pengguna lain menutup yang sebelumnya
function aturRekapTerbuka(id) {
  rekapTerbuka = id;
  $("#content")
    .querySelectorAll("tr.rekap-user")
    .forEach((tr) => {
      const buka = Number(tr.dataset.rekapUser) === id;
      tr.classList.toggle("open", buka);
      $(`#rekap-detail-${tr.dataset.rekapUser}`).hidden = !buka;
      const tombol = tr.querySelector(".rekap-toggle");
      tombol.setAttribute("aria-expanded", buka);
      tombol.firstChild.textContent = buka ? "Tutup " : "Lihat Rekap ";
    });
  if (id !== null) muatRekapPengguna(id);
}
// ---------- Paket vendor: disesuaikan pengguna sebelum dipilih sekaligus ----------
const paketAktif = () => paketData?.paket.find((p) => p.tingkat === paketTingkat);
function pilihanPaket(item) {
  if (!paketPilihan[item.kategori])
    paketPilihan[item.kategori] = { pakai: !!item.vendor, vendorId: item.vendor ? item.vendor.id : 0 };
  return paketPilihan[item.kategori];
}
function opsiVendorPaket(kategori, terpilih) {
  return paketVendors
    .filter((v) => v.kategori === kategori && !v.dipilih)
    .sort((a, b) => TIER_URUT.indexOf(a.tingkat) - TIER_URUT.indexOf(b.tingkat) || a.harga - b.harga)
    .map(
      (v) =>
        `<option value="${v.id}" ${v.id === terpilih ? "selected" : ""}>${h(v.nama)} · ${h(TIER_LABEL[v.tingkat] || v.tingkat)} · ${h(rupiah(v.harga))}</option>`,
    )
    .join("");
}
// Tombol ✕ di ujung kanan baris untuk membatalkan vendor yang sudah dipilih
const tombolBatal = (v) =>
  `<button type="button" class="batal-x" data-batal-vendor="${v.id}" data-batal-nama="${h(v.nama)}" title="Batalkan ${h(v.nama)}" aria-label="Batalkan ${h(v.nama)}">✕</button>`;
function paketEditorHtml() {
  const p = paketAktif();
  if (!p) return emptyState("Paket tidak tersedia.");
  const bisaDipilih = p.item.filter(
    (it) => !it.sudahDipilih && paketVendors.some((v) => v.kategori === it.kategori && !v.dipilih),
  ).length; // baris yang masih bisa dipilih dari paket
  const lengkap = !bisaDipilih; // semua kategori sudah terisi: kolom "Pakai" tidak diperlukan
  const kolomPakai = (isi) => (lengkap ? "" : `<td class="num">${isi}</td>`);
  const rows = p.item
    .map((it) => {
      if (it.sudahDipilih) {
        // Satu kategori bisa berisi lebih dari satu vendor (dipilih satu per satu): tampilkan semuanya
        const dipilih = paketVendors.filter((v) => v.kategori === it.kategori && v.dipilih);
        return (dipilih.length ? dipilih : [it.vendor])
          .map(
            (v) =>
              `<tr class="paket-sudah">${kolomPakai("")}<td>${h(it.kategori)}</td><td>${h(v.nama)} <small class="muted">sudah kamu pilih</small></td><td>${tierBadge(v.tingkat)}</td><td class="money">${rupiah(v.harga)}</td><td class="aksi-x">${tombolBatal(v)}</td></tr>`,
          )
          .join("");
      }
      if (!paketVendors.some((v) => v.kategori === it.kategori && !v.dipilih))
        return `<tr class="paket-kosong">${kolomPakai("–")}<td>${h(it.kategori)}</td><td colspan="4" class="muted">Belum ada vendor di kategori ini.</td></tr>`;
      const pil = pilihanPaket(it);
      const v = paketVendors.find((x) => x.id === pil.vendorId);
      const catatan =
        it.pengganti && it.vendor && pil.vendorId === it.vendor.id
          ? `<small class="paket-note">Belum ada vendor ${TIER_LABEL[p.tingkat]} di kategori ini, diganti tingkat terdekat.</small>`
          : "";
      return `<tr class="${pil.pakai ? "" : "paket-lewati"}"><td class="num"><input type="checkbox" class="task-check" data-paket-pakai="${h(it.kategori)}" ${pil.pakai ? "checked" : ""} aria-label="Pakai vendor ${h(it.kategori)}"></td><td>${h(it.kategori)}</td><td><select data-paket-vendor="${h(it.kategori)}" aria-label="Vendor ${h(it.kategori)}">${opsiVendorPaket(it.kategori, pil.vendorId)}</select>${catatan}</td><td data-paket-tingkat>${v ? tierBadge(v.tingkat) : ""}</td><td class="money" data-paket-harga>${v ? rupiah(v.harga) : "-"}</td><td class="aksi-x"></td></tr>`;
    })
    .join("");
  const tabel = `<div class="tablewrap"><table class="paket-table"><thead><tr>${lengkap ? "" : "<th>Pakai</th>"}<th>Kategori</th><th>Vendor</th><th>Tingkat</th><th class="th-money">Harga</th><th class="aksi-x"><span class="sr-only">Batalkan</span></th></tr></thead><tbody>${rows}</tbody></table></div>`;
  if (lengkap)
    return `<div class="panel-heading"><div><h2>Vendor Terpilih per Kategori</h2><p style="margin:5px 0 0">Semua kategori sudah terisi. Tekan ✕ di ujung kanan untuk membatalkan vendor bila ingin menggantinya.</p></div><span class="pill">Lengkap</span></div>${tabel}`;
  return `<div class="panel-heading"><div><h2>Sesuaikan Paket ${TIER_LABEL[p.tingkat]}</h2><p style="margin:5px 0 0">Centang vendor yang ingin dipakai, ganti lewat pilihan bila perlu, lalu pilih semuanya sekaligus.</p></div><span class="pill">Bisa custom</span></div>${tabel}<div class="paket-summary" id="paket-summary">${paketRingkasan()}</div><div class="form-actions"><button class="secondary" type="button" data-goto="vendors">Pilih satu per satu</button><button class="primary" type="button" id="paket-terapkan">Pilih vendor paket</button></div>`;
}
function paketTerpilih() {
  const p = paketAktif();
  if (!p) return [];
  return p.item
    .filter((it) => !it.sudahDipilih && paketPilihan[it.kategori]?.pakai)
    .map((it) => paketVendors.find((v) => v.id === paketPilihan[it.kategori].vendorId))
    .filter(Boolean);
}
function paketRingkasan() {
  const dipilih = paketTerpilih();
  const total = dipilih.reduce((sum, v) => sum + Number(v.harga || 0), 0);
  const sisa = Number(paketData?.budget.sisa) || 0;
  const lebih = total > sisa;
  const pesan = lebih
    ? `Melebihi sisa budget sebesar ${rupiah(total - sisa)}. Lewati beberapa vendor, pilih yang lebih murah, atau <button type="button" class="link-button" data-goto="budget">naikkan budget</button>.`
    : dipilih.length
      ? `Setelah dipilih, sisa budget menjadi ${rupiah(sisa - total)}.`
      : "Belum ada vendor yang dicentang.";
  return `<div><span class="muted">Vendor dicentang</span><strong>${dipilih.length}</strong></div><div><span class="muted">Total paket</span><strong>${rupiah(total)}</strong></div><div><span class="muted">Sisa budget</span><strong>${rupiah(sisa)}</strong></div><p class="${lebih ? "paket-over" : "paket-ok"}">${pesan}</p>`;
}
function perbaruiRingkasanPaket() {
  const ringkas = $("#paket-summary");
  if (ringkas) ringkas.innerHTML = paketRingkasan();
  const tombol = $("#paket-terapkan");
  if (!tombol) return;
  const n = paketTerpilih().length;
  tombol.disabled = n === 0;
  tombol.textContent = n ? `Pilih ${n} vendor dari paket ini` : "Pilih vendor paket";
}
function gantiPaket(tingkat) {
  paketTingkat = tingkat;
  paketPilihan = {};
  $("#content").querySelectorAll("[data-paket]").forEach((b) => {
    b.classList.toggle("active", b.dataset.paket === tingkat);
    b.setAttribute("aria-pressed", b.dataset.paket === tingkat);
  });
  $("#paket-editor").innerHTML = paketEditorHtml();
  bindPaketEditor();
}
function bindPaketEditor() {
  const editor = $("#paket-editor");
  if (!editor) return;
  editor.querySelectorAll("[data-paket-pakai]").forEach(
    (cb) =>
      (cb.onchange = () => {
        paketPilihan[cb.dataset.paketPakai].pakai = cb.checked;
        cb.closest("tr").classList.toggle("paket-lewati", !cb.checked);
        perbaruiRingkasanPaket();
      }),
  );
  editor.querySelectorAll("[data-paket-vendor]").forEach(
    (sel) =>
      (sel.onchange = () => {
        const pil = paketPilihan[sel.dataset.paketVendor];
        pil.vendorId = Number(sel.value);
        pil.pakai = true;
        const v = paketVendors.find((x) => x.id === pil.vendorId);
        const tr = sel.closest("tr");
        tr.querySelector("[data-paket-tingkat]").innerHTML = v ? tierBadge(v.tingkat) : "";
        tr.querySelector("[data-paket-harga]").textContent = v ? rupiah(v.harga) : "-";
        tr.querySelector("[data-paket-pakai]").checked = true;
        tr.classList.remove("paket-lewati");
        tr.querySelector(".paket-note")?.remove();
        perbaruiRingkasanPaket();
      }),
  );
  editor.querySelectorAll("[data-batal-vendor]").forEach(
    (b) =>
      (b.onclick = () => {
        if (!confirm(`Batalkan ${b.dataset.batalNama}? Pengeluarannya ikut dihapus dari budget.`)) return;
        runAction(
          () => api(`/vendors/${b.dataset.batalVendor}/batal`, "POST"),
          "Pilihan vendor dibatalkan. Kategori ini bisa dipilih lagi dari paket.",
        );
      }),
  );
  const tombol = $("#paket-terapkan");
  if (!tombol) return; // semua kategori sudah terisi: tidak ada yang bisa dipilih dari paket
  tombol.onclick = async () => {
    const dipilih = paketTerpilih();
    if (!dipilih.length) return notify("Centang minimal satu vendor.");
    tombol.disabled = true;
    try {
      await api("/paket/terapkan", "POST", { vendorIds: dipilih.map((v) => v.id) });
      paketPilihan = {};
      notify(`${dipilih.length} vendor dari Paket ${TIER_LABEL[paketTingkat]} berhasil dipilih.`);
      await render();
    } catch (e) {
      notify("Gagal: " + e.message);
      tombol.disabled = false;
    }
  };
  perbaruiRingkasanPaket();
}
function renderVendorGrid() {
  const grid = $("#vendor-grid");
  if (!grid) return;
  grid.innerHTML = vendorCards(filteredVendors());
  $("#content").querySelectorAll("[data-tingkat]").forEach((b) => {
    b.classList.toggle("active", vendorTingkat.has(b.dataset.tingkat));
    b.setAttribute("aria-pressed", vendorTingkat.has(b.dataset.tingkat));
  });
  const resetBtn = $("#content").querySelector("[data-tingkat-reset]");
  if (resetBtn) resetBtn.hidden = vendorTingkat.size === 0;
  bindVendorButtons();
}
function bindVendorButtons() {
  $("#vendor-grid")
    ?.querySelectorAll("[data-vendor]")
    .forEach(
      (b) =>
        (b.onclick = () =>
          runAction(
            () =>
              api(`/vendors/${b.dataset.vendor}/${b.dataset.action}`, "POST"),
            b.dataset.action === "pilih"
              ? "Vendor berhasil dipilih."
              : "Vendor berhasil dibatalkan.",
          )),
    );
}
function bindTaskButtons() {
  $("#task-list")
    ?.querySelectorAll("[data-complete]")
    .forEach((b) => {
      b.onchange = () => {
        if (b.checked) {
          runAction(
            () => api(`/checklist/${b.dataset.complete}/selesai`, "POST"),
            "Tugas ditandai selesai.",
          );
        } else {
          runAction(
            () => api(`/checklist/${b.dataset.complete}/batal-selesai`, "POST"),
            "Tugas ditandai belum selesai.",
          );
        }
      };
    });
  $("#task-list")
    ?.querySelectorAll("[data-delete-task]")
    .forEach(
      (b) =>
        (b.onclick = () => {
          if (confirm("Hapus tugas ini?"))
            runAction(
              () => api("/checklist/" + b.dataset.deleteTask, "DELETE"),
              "Tugas dihapus.",
            );
        }),
    );
}
function navigate(next) {
  if (!pageInfo[next]) return;
  if (next === "admin" && (!currentUser || currentUser.role !== "admin")) next = "dashboard";
  page = next;
  $("#menu")
    .querySelectorAll("[data-page]")
    .forEach((b) =>
      b.classList.toggle("active", b.dataset.page === (next === "vendors" ? "paket" : next)),
    );
  render();
  window.scrollTo({ top: 0, behavior: "smooth" });
}
// Semua tombol data-goto di konten (termasuk yang dibuat ulang tanpa render) membuka halamannya
$("#content").addEventListener("click", (e) => {
  const b = e.target.closest("[data-goto]");
  if (b) return navigate(b.dataset.goto);
  const v = e.target.closest("[data-goto-vendor]");
  if (v) {
    vendorCategory = v.dataset.gotoVendor;
    vendorTingkat.clear();
    navigate("vendors");
  }
});
$("#menu").addEventListener("click", (e) => {
  const b = e.target.closest("[data-page]");
  if (b) navigate(b.dataset.page);
});
function setAuthTab(tab) {
  const register = tab === "register";
  $("#auth-login-view").hidden = register;
  $("#auth-register-view").hidden = !register;
  $("#auth-message").textContent = "";
  $("#auth-message").classList.remove("success");
}
document.addEventListener("click", (e) => {
  const b = e.target.closest("[data-auth-tab]");
  if (b) setAuthTab(b.dataset.authTab);
});
function authNotice(message, success = false) {
  const el = $("#auth-message");
  el.textContent = message;
  el.classList.toggle("success", success);
}
function applyRole() {
  const admin = !!currentUser && currentUser.role === "admin";
  $("#menu-admin").hidden = !admin;
  $("#sidebar-role").textContent = admin ? "Admin" : "Pengguna";
}
async function refreshMe() {
  currentUser = await api("/me");
  $("#sidebar-user").textContent = currentUser.nama || "Wedding Planner";
  applyRole();
}
async function showApp(user) {
  currentUser = user || {};
  $("#auth-screen").hidden = true;
  $("#app-root").hidden = false;
  $("#sidebar-user").textContent = currentUser.nama || "Wedding Planner";
  applyRole();
  try {
    await api("/dashboard");
    $("#connection").textContent = "Server terhubung";
    $("#connection").classList.add("online");
    $("#connection").classList.remove("offline");
  } catch (e) {
    $("#connection").textContent = "Server tidak terhubung";
    $("#connection").classList.add("offline");
    $("#connection").classList.remove("online");
  }
  navigate("dashboard");
}
$("#gate-login-form").addEventListener("submit", async (e) => {
  e.preventDefault();
  const button = e.currentTarget.querySelector('button[type="submit"]');
  const data = Object.fromEntries(new FormData(e.currentTarget));
  button.disabled = true;
  button.textContent = "MEMERIKSA...";
  try {
    const result = await api("/login", "POST", data);
    token = result.token;
    localStorage.setItem("wedoraToken", token);
    localStorage.removeItem("wedoraUser");
    authNotice("", true);
    await showApp(result.user);
  } catch (err) {
    authNotice(err.message || "Login gagal. Periksa email dan password.");
  } finally {
    button.disabled = false;
    button.textContent = "MASUK";
  }
});
$("#gate-register-form").addEventListener("submit", async (e) => {
  e.preventDefault();
  const data = Object.fromEntries(new FormData(e.currentTarget));
  if (data.password !== data.konfirmasi) {
    authNotice("Konfirmasi password belum sama.");
    return;
  }
  if (data.password.length < 8 || !/[a-zA-Z]/.test(data.password) || !/[0-9]/.test(data.password)) {
    authNotice("Password minimal 8 karakter dan harus mengandung huruf dan angka.");
    return;
  }
  const button = e.currentTarget.querySelector('button[type="submit"]');
  button.disabled = true;
  button.textContent = "MEMBUAT AKUN...";
  try {
    await api("/register", "POST", data);
    $("#gate-login-form").elements.email.value = data.email;
    document.getElementById("gate-register-form").reset();
    setAuthTab("login");
    authNotice(
      "Akun berhasil dibuat. Silakan masuk dengan email dan password kamu.",
      true,
    );
  } catch (err) {
    authNotice(err.message || "Pendaftaran gagal.");
  } finally {
    button.disabled = false;
    button.textContent = "DAFTAR";
  }
});
async function logout() {
  try {
    await api("/logout", "POST");
  } catch (_) {}
  forceLogout("Kamu sudah keluar dari akun.", true);
}
function forceLogout(message, success = false) {
  token = "";
  localStorage.removeItem("wedoraToken");
  localStorage.removeItem("wedoraUser");
  currentUser = null;
  $("#app-root").hidden = true;
  $("#auth-screen").hidden = false;
  $("#gate-login-form").reset();
  setAuthTab("login");
  authNotice(message, success);
}
$("#logout-button").addEventListener("click", logout);
(async () => {
  localStorage.removeItem("wedoraUser");
  if (token) {
    try {
      const me = await api("/me");
      await showApp(me);
      return;
    } catch (_) {
      token = "";
      localStorage.removeItem("wedoraToken");
      if (!$("#auth-screen").hidden) return;
    }
  }
  $("#auth-screen").hidden = false;
  $("#app-root").hidden = true;
  setAuthTab("login");
})();
