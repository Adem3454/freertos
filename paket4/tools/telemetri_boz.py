"""telemetri_temiz.txt -> telemetri.txt: Qt arayuzunun hata sayacini sinamak icin
3 satiri bilerek bozar. Calistirma: python3 telemetri_boz.py  (c/ klasorunde)"""
satirlar = open("telemetri_temiz.txt").read().splitlines()

# 1) 41. satir: irtifa alani degisti, eski checksum kaldi  -> checksum hatasi
s = satirlar[40]
i = s.index(",", 7) + 1
satirlar[40] = s[:i] + "9" + s[i:]

# 2) 78. satir: checksum'in kendisi yanlis                  -> checksum hatasi
satirlar[77] = satirlar[77][:-2] + "00"

# 3) 112. satir: satirin yarisi kesilmis (UART'ta bayt kaybi) -> bicim hatasi
satirlar[111] = satirlar[111][: len(satirlar[111]) // 2]

open("telemetri.txt", "w").write("\n".join(satirlar) + "\n")
print("telemetri.txt yazildi: 150 satirin 3'u bozuldu (41, 78, 112)")
