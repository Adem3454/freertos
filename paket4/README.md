# Paket 4 (Ders 7-8): Telemetri paketi ve Qt ile canlı görselleştirme

Uçuş verisi (sahte/SIL) → irtifa ve filtre (Paket 1) → uçuş FSM'i (Paket 2) →
telemetri paketi → seri port / terminal → Qt yer istasyonu (grafik).

## Paket biçimi

```
$SAERO,<zaman_ms>,<irtifa_m>,<ivme_g>,<durum>*<CS>
$SAERO,6900,838.9,1.00,1*4F
```

- `durum`: 0 RAMPA, 1 YUKSELME, 2 APOGEE, 3 INIS, 4 INDI
- `CS`: `$` ile `*` arasındaki karakterlerin XOR'u, 2 haneli büyük HEX
- Satır sonu: STM32'de `\r\n`, PC çıktısında `\n` (Qt ikisini de kabul eder)

## Klasörler

| Yol | İçerik |
|---|---|
| `c/telemetry.c/.h` | paket oluşturma (`paket_olustur`) ve doğrulama (`paket_ayristir`) |
| `c/main.c` | ana program: sim veri → işleme → FSM → paket → USART2 (PC'de stdout) |
| `c/sensor_proc.c/.h` | Paket 1: basınçtan irtifa, hareketli ortalama |
| `c/flight_fsm.c/.h` | Paket 2: uçuş durum makinesi, apogee tespiti |
| `c/sim_flight.c/.h` | sahte uçuş verisi (150 örnek, 100 ms) |
| `c/test_telemetry.c` | `telemetry.c` birim testi |
| `c/telemetri.txt` | 150 paket, **3 satırı bilerek bozuk** (41, 78, 112) |
| `c/telemetri_temiz.txt` | aynı akışın bozulmamış hali |
| `tools/telemetri_boz.py` | temiz dosyadan bozuk dosyayı üreten betik |
| `qt/SaeroYer/` | Qt 6 Widgets yer istasyonu (CMake) |
| `grafik.png` | arayüzün ekran görüntüsü |
| `ozet_paket4.pdf` | yarım sayfa özet |

## C tarafını derleme ve çalıştırma (VS Code + GCC)

```
cd paket4/c
make                       # saero_fc üretir
./saero_fc > telemetri_temiz.txt   # paketler stdout'a, bilgi mesajları stderr'e gider
make test                  # telemetry.c birim testi
python3 ../tools/telemetri_boz.py  # telemetri.txt'yi (3 bozuk satır) üretir
```

STM32'de `-DUSE_HAL` ile derlenir; paketler `huart2` üzerinden 115200 baud gider,
`pyro_atesle()` PB0'ı (`PYRO_D5`) sürer.

## Qt arayüzü

Gereksinim: Qt 6 (Widgets, **SerialPort**, **Charts** bileşenleri kurulumda işaretli olmalı).

```
cd paket4/qt/SaeroYer
cmake -S . -B build
cmake --build build
./build/SaeroYer                                   # elle kullanım
./build/SaeroYer --replay ../../c/telemetri.txt    # dosyadan oynat (SIL, 100 ms)
```

Qt Creator'da `CMakeLists.txt` dosyasını açmak yeterlidir.

- **Gerçek seri port:** portu seçin, "Bağlan". Aynı portu terminal programı da
  açıksa bağlanamazsınız; önce terminali kapatın.
- **Kart yokken:** "Dosyadan Oynat (SIL)…" ile `telemetri.txt` seçin (100 ms/satır).
- Hatalı satırlar sayılır ve atılır; durum göstergesi renk değiştirir
  (RAMPA gri, YUKSELME yeşil, APOGEE kırmızı); apogee kararı grafikte işaretlenir.
- "Ekran Görüntüsü Kaydet" düğmesi `grafik.png` üretir.
