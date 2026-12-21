// Dashboard Pos Ronda Kak Alvin (function node)
// Input 1: topik desa/alvin/kejadian (JSON)  -> tambah ke riwayat
// Input 2: topik desa/alvin/foto (biner JPEG, MQTT-in output "a Buffer") -> foto terakhir
let riwayat = flow.get("riwayat") || [];

if (msg.topic === "desa/alvin/foto") {
    flow.set("fotoTerakhir", "data:image/jpeg;base64," + msg.payload.toString("base64"));
    if (riwayat.length) riwayat[0].foto = flow.get("fotoTerakhir");
} else {
    const d = msg.payload;    // {"jam":"22/12 02:14:05","rawan":true}
    riwayat.unshift({ jam: d.jam, status: d.rawan ? "Sirene + Telegram" : "Dicatat (siang)", foto: "" });
    riwayat = riwayat.slice(0, 20);   // simpan 20 kejadian terakhir
}
flow.set("riwayat", riwayat);
msg.payload = riwayat;        // kirim ke ui_template (tabel jam, status, foto)
return msg;
