// Dashboard surya Kak Rizqi (function node, 3 output: watt, % aki, Rp hemat)
// Input: topik desa/rizqi/surya, payload JSON dari ESP32
const d = msg.payload;
const TARIF_PER_KWH = 1444.70;   // sesuaikan dengan tarif golongan rumahmu

// Perkiraan % aki (aki asam timbal 12V). Paling akurat saat aki tidak dibebani.
let persen = (d.aki_v - 11.8) / (12.7 - 11.8) * 100;
persen = Math.max(0, Math.min(100, Math.round(persen)));

// Perkiraan hemat = energi dari panel x tarif (rugi inverter belum dihitung)
const hemat = Math.round(d.panel_wh / 1000 * TARIF_PER_KWH);

return [
  { topic: "watt",  payload: d.panel_w },
  { topic: "aki",   payload: persen },
  { topic: "hemat", payload: "Rp " + hemat.toLocaleString("id-ID") }
];
