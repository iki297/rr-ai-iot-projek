// Dashboard Lemari Berbagi Kak Geo (function node, 3 output)
// Input: topik desa/geo/lemari (JSON) dan desa/geo/pintu (BUKA/TUTUP)
// Output 1: berat (gauge kg)  Output 2: status (teks)  Output 3: riwayat pintu (tabel)
let riwayat = flow.get("riwayatPintu") || [];

if (msg.topic === "desa/geo/pintu") {
    const jam = new Date().toLocaleString("id-ID", { timeZone: "Asia/Jakarta" });
    riwayat.unshift({ jam: jam, pintu: msg.payload });
    riwayat = riwayat.slice(0, 20);          // 20 kejadian terakhir
    flow.set("riwayatPintu", riwayat);
    return [null, null, { payload: riwayat }];
}

const d = msg.payload;                        // {"berat":2350,"status":"ADA ISI","pintu":"TUTUP"}
return [
    { payload: (d.berat / 1000).toFixed(1) },  // kg
    { payload: d.status },
    null
];
