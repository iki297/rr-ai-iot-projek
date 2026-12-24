# Prediksi hujan 1 jam ke depan dengan Random Forest
# Random Forest = banyak pohon keputusan, lalu hasilnya di-voting
# Data: hujan.csv (kolom: suhu, kelembapan, hujan_1jam), sama dengan video Decision Tree
import pandas as pd
from sklearn.ensemble import RandomForestClassifier

data = pd.read_csv("hujan.csv")
x = data[["suhu", "kelembapan"]]
y = data["hujan_1jam"]                    # "ya" atau "tidak"

# 100 pohon. Tiap pohon belajar dari sampel data acak yang berbeda
hutan = RandomForestClassifier(n_estimators=100, max_depth=3, random_state=0)
hutan.fit(x, y)

sekarang = pd.DataFrame({"suhu": [25.8], "kelembapan": [88]})

# hitung suara tiap pohon
suara_ya = sum(hutan.classes_[int(p.predict(sekarang.values)[0])] == "ya" for p in hutan.estimators_)
print(f"Pohon yang bilang hujan : {suara_ya} dari {len(hutan.estimators_)}")

hasil = hutan.predict(sekarang)[0]
print(f"Suhu 25.8 C, lembap 88% -> hujan 1 jam lagi? {hasil}")
print(f"Peluang hujan: {hutan.predict_proba(sekarang)[0][list(hutan.classes_).index('ya')]:.0%}")
