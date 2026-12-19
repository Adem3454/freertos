# SaeroTech_FC - Paket 3 (Ders 6): FreeRTOS mantigi ve Git/GitHub

## Ne yapiyor?

Bu proje, ucus bilgisayarinda calismasi planlanan iki bagimsiz "task"in
(gorev) FreeRTOS'taki mantigini benzetir:

- **Sensor/FSM task'i** - 10 Hz (her 100 ms) calisir, sahte (simule) bir
  irtifa/ivme degeri uretir, Paket 2'deki ucus durum makinesini (FSM)
  bir adim ilerletir ve sonucu **kuyruga** yazar.
- **Telemetri task'i** - 1 Hz (her 1000 ms) calisir, kuyruktaki **en
  guncel** veriyi okuyup ekrana
  `Telemetri: irtifa=... m, ivme=... g, durum=...` seklinde yazdirir.

## Neden "gercek" FreeRTOS/STM32CubeIDE degil? (Secenek B)

Odevde sunulan iki secenekten (A: STM32CubeIDE ile gercek FreeRTOS
projesi, B: kart yoksa bilgisayarda FreeRTOS POSIX simulatoru veya ayni
mantigin pthread/benzer bir yontemle benzetimi) bu teslimde
**Secenek B** kullanildi: elimde STM32 karti/CubeIDE kurulu bir ortam
olmadigi icin, FreeRTOS'un `xTaskCreate`, `vTaskDelay`, `xQueueSend` /
`xQueueReceive` kavramlarinin **mantigini**, tek bir C dosyasinda,
deterministik bir "tick" dongusuyle (1 ms adim) ve basit bir kuyruk
yapisiyla birebir ayni sirayla calisacak sekilde modelledim. Boylece
VS Code + GCC ile, donanim veya ekstra kutuphane (FreeRTOS SDK,
pthread vb.) gerekmeden calisir ve test edilebilir.

## Oncelik (priority) secimi

Sensor/FSM task'ina telemetri task'indan **daha yuksek oncelik**
verildi: kodda (`freertos_demo.c` icinde `ana_dongu` fonksiyonu) her
tick'te once sensor/FSM task'inin calisip calismayacagi kontrol
edilip calistiriliyor, ancak ondan SONRA telemetri task'i kontrol
ediliyor. Boylece ikisi de ayni anda (orn. t=1000 ms'de 10. ve 1.
periyotlarin cakistigi an) "hazir" olsa bile, zaman kritik olan
sensor/FSM verisi her zaman once islenir; telemetri sadece ekrana
yazdirma amacli oldugu icin birkac ms gecikmesi ucus guvenligini
etkilemez. Gercek FreeRTOS'ta bu, sensor/FSM task'ina daha yuksek bir
`uxPriority` degeri vererek saglanir (yuksek oncelikli task hazir
oldugu an, dusuk oncelikliyi keser).

## Derleme ve calistirma

Ekstra kutuphane gerekmez (sadece standart C):

```
gcc freertos_demo.c -o freertos_demo
./freertos_demo
```

(Windows'ta: `gcc freertos_demo.c -o freertos_demo.exe` ve
`.\freertos_demo.exe`)

## Dosyalar

- `freertos_demo.c` - sensor/FSM task'i + telemetri task'i + kuyruk + ana dongu
- `rapor_paket3.pdf` - 1 sayfalik rapor (priority inversion, Mars Pathfinder, FreeRTOS'ta onlenmesi)
- `.gitignore` - derleme ciktilarini (`.o`, `.exe`, `Debug/` vb.) disarida birakir

## Bonus sorusu (yarim sayfa, raporun sonunda)

Kuyruk yerine iki task arasinda paylasilan tek bir global struct
kullanilsaydi neden sorun cikabilecegi (yaris durumu / torn read)
raporun son bolumunde aciklandi.
