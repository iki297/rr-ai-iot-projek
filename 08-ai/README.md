# AI: Regresi Linear, Decision Tree, dan Random Forest

Regresi linear untuk prediksi suhu, decision tree untuk prediksi hujan 1 jam ke depan, dan random forest (100 pohon keputusan yang voting) untuk prediksi hujan yang sama. Data CSV adalah data contoh (dummy).

> **Catatan:** kode ini belum diuji di alat asli. Uji dulu sebelum dipakai, dan isi sendiri nama WiFi, password, token bot, serta alamat server.

## File
- `regresi-linear/prediksi_suhu.py`
- `regresi-linear/suhu.csv`
- `regresi-linear/flow_simpan_suhu.json`
- `prediksi-hujan/prediksi_hujan.py`
- `prediksi-hujan/hujan.csv`
- `prediksi-hujan/flow_simpan_hujan.json`
- `random-forest/prediksi_hujan_rf.py`
- `random-forest/hujan.csv` (sama dengan data decision tree)

## Bahan
- Python 3
- Data dari Node-RED (flow simpan ke CSV)

## Library
- pandas
- scikit-learn

## Catatan tambahan
- Jalankan: python prediksi_suhu.py, python prediksi_hujan.py, atau python prediksi_hujan_rf.py
- Random forest dengan data contoh ini: 66 dari 100 pohon memilih hujan untuk suhu 25,8 °C dan kelembapan 88% (peluang hujan 69%).
