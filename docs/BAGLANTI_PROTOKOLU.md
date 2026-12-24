# S3 – C6 bağlantı protokolü (tasarım taslağı)

Durum (2026-12-18): **aşama 1 ve 2 kartta çalışıyor (5.53.0); aşama 3 (C6'nın bu hattan güncellenmesi) yazıldı (5.54.0, C6 0.2.0) ve kartta aynı sürümün yeniden yazılmasıyla denendi; geri dönüş kartta henüz denenmedi.** Çerçeve kodu, tanışma,
nabız ve günlük çalışıyor (simülatörde gerçek C6 mantığıyla sınandı). Kalan aşamalar plandır; kart başında
sınanıp kesinleştirilecek.

| Ne | Nerede |
|---|---|
| Ortak protokol kodu | `EVBoard_AirRadar/src/link_proto.h` ve `HamDeckC6/src/link_proto.h` (birebir aynı) |
| S3 tarafı | `EVBoard_AirRadar/58_yardimci_kart.ino` (SETTINGS > C6 BOARD) |
| C6 mantığı (donanımdan bağımsız) | `HamDeckC6/src/c6_core.h` |
| C6 yazılımı | `HamDeckC6/HamDeckC6.ino` (ESP32-C6-DevKitC-1, sürüm 0.1.0) |

## 1. Amaç ve iş bölümü

Kutunun içinde iki işlemci olacak:

| | ESP32-S3 (bu kart) | ESP32-C6 (yardımcı kart) |
|---|---|---|
| Görevi | Ekran, dokunmatik, WiFi, web paneli, kayıt | Modüller: telsiz (SA868S / SA818), GPS, sensörler, ölçüm |
| Kural | **Gösterir** | **Hesaplar** |

- C6 ham veri değil **hazır sonuç** yollar ("SWR 1,32 @ 145,350 MHz"); S3 yalnızca çizer ve saklar.
- **Ses bunun istisnasıdır (karar 2026-12-12):** telsiz sesi C6'da sayısallaştırılıp hattan S3'e gider; sesin
  işlenmesi (hoparlör, mikrofon, AFSK / SSTV / DTMF çözücüleri ve üreteçleri) EV-Board'da yapılır. C6 sesi
  yalnızca örnekler ve çalar, içeriğine bakmaz. Ayrıntı bölüm 5.1.
- Kutu kapandıktan sonra dışarıya **yalnızca S3'ün USB'si** açık olacak. Bu yüzden C6'nın yazılımı da S3
  üzerinden yüklenebilmelidir (bölüm 8).
- Protokol taşıyıcıdan bağımsızdır: önce tek bir UART üzerinde çalışır, aynı çerçeveler ileride ESP-NOW ya da
  TCP üzerinden de taşınabilir.

## 2. Fiziksel bağlantı

- **UART, 921600 baud, 8N1, akış denetimi yok.**

  | S3 (ESP32-S3-LCD-EV-Board) | | C6 (ESP32-C6-DevKitC-1) |
  |---|---|---|
  | GPIO19 (RX, UART2) | ← | GPIO22 (TX, UART1) |
  | GPIO20 (TX, UART2) | → | GPIO23 (RX, UART1) |
  | GND | — | GND |

- **Uçlar neden bunlar (iki kartın Espressif belgelerinden, 2026-12-18):** EV kartta modülün bütün uçları ekran,
  ses, I2C ve LED'e gidiyor; boşta yalnızca GPIO19/20 (USB veri uçları) ve seri konsolun uçları (UART0) var.
  GPIO35 - 37 "bağlı değil" görünür ama sekizli bellekli modülde içeride kullanılır. Konsol geliştirme için
  gerektiğinden GPIO19/20 seçildi. C6'da GPIO0 - 6 analog girişlerdir (telsiz sesi, sinyal seviyesi, ölçüm için
  ayrıldı), GPIO16/17 C6'nın kendi seri konsoludur (kartın USB-UART köprüsüne bağlı), GPIO4, 5, 8, 9, 15 açılış
  (strapping) uçlarıdır, GPIO8 kart LED'i, GPIO12/13 USB. Bağlantı için bunların dışında kalan GPIO22/23 alındı.
- I/O genişleticinin (TCA9554) P4 - P7 uçları boştur: I2C üzerinden yavaş olduğu için veri hattına uymaz ama
  kurtarma katmanının EN ve BOOT hatları için adaydır (bölüm 8.2).
- GPIO19 şu an GPS girişidir (`PIN_GPS_RX`). GPS C6'ya taşınır; S3'te GPS verisi protokolden gelir.
- Kurtarma katmanı (bölüm 8.2) kullanılacaksa hat C6'nın UART0'ına bağlanır ve S3'ten C6'nın EN ve BOOT
  uçlarına iki hat daha gider.
- Seviye: iki taraf da 3,3 V; ortak toprak.

## 3. Çerçeve

Her mesaj ikili bir çerçevedir.

```
ham çerçeve :  TÜR  MODÜL  MESAJ  SIRA  [yük: TLV alanları ...]  CRC_L  CRC_H
hatta giden :  COBS(ham çerçeve)  0x00
```

- **COBS** kodlaması yükteki bütün sıfırları kaldırır; `0x00` yalnızca çerçeve sonudur. Hat bozulursa alıcı
  bir sonraki `0x00`'da yeniden eşitlenir.
- **CRC16-CCITT** (çokterimli 0x1021, başlangıç 0xFFFF; "123456789" için 0x29B1), başlık ve yük üzerinden,
  küçük bayt önce.
- Ham çerçeve en çok 1100 bayt (1024 bayt veri + başlık ve alan başlıkları).
- Çok baytlı sayılar küçük bayt önce (little-endian).

### Başlık

| Bayt | Alan | Anlamı |
|---|---|---|
| 0 | TÜR | 1 istek, 2 yanıt, 3 olay (kendiliğinden), 4 akış parçası, 5 ret |
| 1 | MODÜL | 0 sistem, 1 telsiz, 2 GPS, 3 VNA / ölçüm, 4 sensörler |
| 2 | MESAJ | Modüle özgü mesaj numarası (bölüm 5) |
| 3 | SIRA | İsteği gönderen artırır; yanıt aynı numarayı taşır. Olaylarda gönderenin kendi sayacı |

### Yük: etiket – uzunluk – değer (TLV)

```
ETİKET (1 bayt)  UZUNLUK (1 bayt)  DEĞER (UZUNLUK bayt)
```

- Alıcı tanımadığı etiketi **atlar**. Yeni alan eklemek eski yazılımı bozmaz.
- Büyük veriler paketlenmiş dizi olarak tek alanda gider (ör. SWR eğrisi: 101 nokta x 2 bayt). 255 bayttan
  uzun veri "akış parçası" çerçeveleriyle (TÜR 4) bölünür: her parçada konum (offset) ve veri alanı.
- JSON seçilmedi (ayrıştırması ağır, ondalık sayılarda yuvarlama); Protobuf seçilmedi (ek araç zinciri).

### Örnek çerçeveler (hesaplanmış)

Tanışma isteği: TÜR 1, MODÜL 0, MESAJ 0x01, SIRA 7, alan 1 = protokol sürümü 1

```
ham  : 01 00 01 07 01 01 01 F3 A6          (CRC 0xA6F3)
hatta: 02 01 08 01 07 01 01 01 F3 A6 00
```

Telsiz frekansı 439,400 MHz: TÜR 1, MODÜL 1, MESAJ 0x10, SIRA 8, alan 1 = 439400000 Hz

```
ham  : 01 01 10 08 01 04 40 B6 30 1A CD 93  (CRC 0x93CD)
hatta: 0D 01 01 10 08 01 04 40 B6 30 1A CD 93 00
```

## 4. Güvenilirlik

- **İstek – yanıt:** yanıt 200 ms içinde gelmezse istek aynı SIRA ile en çok 3 kez yinelenir. Alıcı aynı
  SIRA'yı ikinci kez görürse işi yeniden yapmaz, önceki yanıtı yineler.
- **Olaylar** (GPS konumu, sinyal seviyesi, PTT durumu) onaysızdır; kaybolan bir sonrakinde yenilenir.
- **Ret** (TÜR 5) bir neden kodu taşır: bilinmeyen mesaj, sınır dışı değer, modül yok, meşgul, sürüm uyuşmuyor.
- **Nabız:** C6 saniyede bir durum olayı yollar (çalışma süresi, PTT, hata bayrakları, besleme). S3 saniyede
  bir "buradayım" isteği yollar.

## 5. Mesajlar (ilk liste)

### Sistem (MODÜL 0)

| MESAJ | Ad | Yön | İçerik |
|---|---|---|---|
| 0x01 | TANIŞMA | S3 → C6 | Protokol sürümü. Yanıt: protokol sürümü, yazılım sürümü, takılı modüller, özellik bayrakları |
| 0x02 | NABIZ | iki yön | Bölüm 4 |
| 0x03 | YENİDEN BAŞLAT | S3 → C6 | Olağan / önyükleyiciye |
| 0x10 | GÜNCELLEME BAŞLA | S3 → C6 | Boyut, SHA-256 |
| 0x11 | GÜNCELLEME VERİ | S3 → C6 | Konum, 1024 bayta kadar veri |
| 0x12 | GÜNCELLEME BİTİR | S3 → C6 | Yanıt: özet doğru / yanlış |
| 0x13 | GÜNCELLEME DURUM | C6 → S3 | Yazılan bayt, hata |
| 0x20 | GÜNLÜK | C6 → S3 | Hata ayıklama satırı (S3 seri porta aktarır) |

### Telsiz (MODÜL 1)

| MESAJ | Ad | İçerik |
|---|---|---|
| 0x10 | FREKANS | RX Hz, TX Hz, bant genişliği |
| 0x11 | TON | CTCSS / DCS gönderme ve alma |
| 0x12 | SUSTURUCU, SES | Düzeyler |
| 0x13 | PTT | Aç / kapat (bölüm 6) |
| 0x17 | KANAL | Telsizin kanalı 1-16 (bölüm 5.3; 5.65.0) |
| 0x20 | DURUM (olay) | PTT, kalan gönderme süresi (ms), kanal, bitiş nedeni (bölüm 5.3); susturucu ve RSSI ileride |
| 0x30 | SES ALINAN (akış) | C6 → S3: telsizin sesi, PCM (bölüm 5.1) |
| 0x31 | SES GİDEN (akış) | S3 → C6: gönderilecek ses, PCM (bölüm 5.1) |

### GPS (MODÜL 2)

| MESAJ | Ad | İçerik |
|---|---|---|
| 0x10 | KONUM (olay) | Enlem, boylam (1e-7 derece), yükseklik, hız, yön, HDOP, uydu sayısı, UTC |
| 0x11 | UYDULAR (olay) | Gökyüzü haritası için dizi: numara, yükseklik, yön, sinyal |
| 0x20 | NMEA (akış) | Alan 1: sağlama toplamı C6'da doğrulanmış cümle ("$...*hh") |
| 0x21 | DURUM (olay, 2 saniyede bir) | Alan 1 hız, 2 geçerli cümle, 3 bozuk cümle, 4 hız bulundu mu, 5 bayt |

**5.55.0 / C6 0.3.0'da uygulanan:** yalnızca 0x20 ve 0x21. C6 konumu hesaplamaz; cümleleri aktarır, S3 kendi
çözücüsüyle okur (S3'teki GPS kodu değişmeden kalsın diye). 0x10 ve 0x11 ileride. Alıcı C6 GPIO10'a bağlanır;
C6'da yalnızca iki tam UART olduğundan (UART1 bağlantıda) GPS UART0'ı dinler ve C6'nın konsolu GPS'in hızıyla yazar.

### VNA / ölçüm (MODÜL 3) ve sensörler (MODÜL 4)

Modül ve bağlantı biçimi belli olunca yazılacak. Taslak: TARAMA (başlangıç, bitiş, nokta sayısı) isteği,
yanıtı akış parçalarıyla SWR x1000 ve R, X dizileri.

### 5.1 Ses akışı (karar 2026-12-12: sayısal, işleme EV-Board'da)

**Durum (5.57.0 / C6 0.4.0):** akışın kendisi yazıldı ve bir sınama sayfasıyla ölçülüyor (SETTINGS > C6 BOARD >
TEST): C6 → S3 ve S3 → C6 yönlerinde 1000 Hz sınama tonu, iki tarafta aynı ölçüm kodu (`src/link_audio.h`).
Ek mesajlar: 0x3E SINAMA (istek: alan 1 kip 0 dur / 1 C6 ton yollasın, alan 2 frekans, alan 3 süre) ve 0x3F
C6'nın aldığı sesin dökümü (olay, saniyede bir: parça, kayıp, kesinti, en uzun boşluk, tamponun en dar anı, tepe,
frekans, bitti). Ses çıkışı (DAC / PWM) henüz yok.

**Canlı alım (5.61.0 / C6 0.5.0):** SINAMA kip 2: C6 ses girişini (GPIO0, ADC1 kanal 0; 48 kHz çevrim, üçlü ortalama
ile 16 kHz, orta gerilim çıkarılır, tam ölçek +-1,65 V) 0x30 parçalarıyla yollar. Alan 3 (süre, 1 - 60 s) bir
kiradır: S3 isteği yineledikçe uzar (S3 4 saniyede bir, 10 s'lik kirayla yineler), yinelenmezse C6 kendiliğinden
durur. Yanıt alan 1: 0 tamam, 1 geçersiz ya da güncelleme sürüyor, 2 ses girişi yok, 3 çevirici açılmadı. C6 ses
girişini TANIŞMA'da özellik biti 2 (`FEAT_AUDIO_IN`) ile duyurur. Yalnızca alımdır, verici hiçbir zaman istenmez.
Devre: telsiz hoparlör çıkışı > ayırıcı trafo > 1,65 V orta gerilim > 1 kΩ > GPIO0, girişte 3V3 ve GND'ye birer
koruma diyodu (BAT85 / 1N4148).

- **Biçim (öneri):** 16 kHz, 16 bit, tek kanal. S3'ün ses hattı ve çözücüleri (AFSK, SSTV, DTMF, Mors) zaten
  16 kHz çalışıyor; yeniden örnekleme gerekmez. Hat yetmezse 8 kHz'e inilir (S3'te `audio_dsp.h`'deki 8→16 kHz
  süzgeci var).
- **Çerçeve:** TÜR 4 (akış), 5 ms'lik parça = 80 örnek = 160 bayt. Alanlar: 1 = örnek sayacı (uint32, kayıp
  parçayı anlamak için), 2 = PCM (küçük bayt önce). Bir alan 255 baytı geçmediği için 10 ms'lik parça (320 bayt)
  seçilmedi.
- **Hat yükü:** saniyede 200 parça, başlık + CRC + COBS ile parça başına ~176 bayt: ~35 KB/s. 921600 baud
  (~92 KB/s) hattın yaklaşık %38'i. FM telsiz yarı çift yönlüdür: aynı anda tek yön akar (susturucu açıkken
  alınan, PTT'deyken giden).
- **Onay yok:** kaybolan parça yinelenmez; S3 yerine sessizlik ya da önceki parçayı koyar. S3'te ~60 ms'lik
  titreşim tamponu.
- **C6 tarafı:** alma: SA868 ses çıkışı → C6 ADC (sürekli kip) → süzgeç / seyreltme → 16 kHz. Gönderme: C6'da DAC
  yok; I2S PDM TX (C6'da olup olmadığı doğrulanacak) ya da LEDC PWM + RC süzgeç, ardından modül girişine
  zayıflatıcı (giriş seviyesi yüksekse APRS paketleri bozuluyor: bölüm 12.1).
- **Güvenlik:** giden ses akışı 500 ms kesilirse C6 PTT'yi bırakır (bölüm 6'daki kurallara ek).
- **PTT her parçada:** giden her ses parçasında bir PTT bayrağı (alan 3, 0 / 1) taşınır; C6 vericiyi sesin
  genliğine göre değil bu bayrağa göre açar. Her gönderimin başında ~50 ms sessiz parça (verici otursun diye).
  esp32-tnc (bölüm 12.7) aynı düzeni kullanıyor.
- **Açık:** C6'nın ADC'si ve çıkış yolu kart başında ölçülecek (gürültü, seviye, gecikme).
- **C6'da doğrulanacaklar (ESPRI'den, bölüm 12.4):**
  - ESP-IDF'nin sürekli ADC sürücüsü klasik ESP32'de istenen hızın ~%80'iyle örnekliyor (esp-idf #10586);
    ESPRI hızı 1,25 katı isteyerek düzeltiyor. C6'da gerçek örnekleme hızı ölçülmeli (ör. 1 kHz sınama tonu
    → S3'te ölçülen frekans); sapma AFSK / SSTV / DTMF çözücülerini doğrudan bozar.
  - Sıfır noktası (girişin orta değeri) açılışta, **ses yokken** ölçülür. SA868 kartta sabit bağlı olduğundan
    bu ölçüm susturucu kapalıyken yapılır ve kaydedilir; ölçüm sırasında susturucu açılırsa yinelenir.
  - Her örnek iki ADC ölçümünün ortalaması (ESPRI: 32 kHz × 2). C6'da 16 kHz × 2–4 denenebilir.
  - Çıkış için Espressif'in `pwm_audio` bileşeni (LEDC, 10 bit) hazır bir örnek; C6 desteği doğrulanacak.
  - Üçüncü çıkış seçeneği: sigma-delta birimi (`driver/sdm.h`) + RC süzgeç. ESP32APRS Audio (bölüm 12.8) DAC'ı olmayan
    S3 / C3 / C6'da AFSK'yı böyle üretiyor; çalışan bir örnek olduğu için C6'da ilk denenecek yol bu.
  - Susturucu için SA868'in kendi susturucu ucu kullanılır (yazılımla genlik saymak yerine); ESPRI'nin
    gecikmeleri yol gösterir: açılma 10 ms, kapanma 2 s. PTT basıldıktan sonra sese başlamadan ve sesten
    sonra PTT bırakılmadan önce bekleme ayarlanabilir olmalı (ESPRI: 500 ms / 500 ms; APRS'te TXDELAY).

### 5.2 Hafızalı keyer (plan, 2026-12-17; (a) 5.68.0 / C6 0.7.0 ile yapıldı ve kartta denendi)

S3 tarafı 5.50.0'da yazıldı (`56_keyer.ino`): beş CW metni, beş ses kaydı, çıkış şimdilik hoparlör. C6 gelince
çıkış buraya döner. İki ayrı durum var:

**a) C6'daki VHF / UHF modülle (FM).** Yeni mesaj gerekmez. Ses hafızası ve ton olarak CW (MCW), bölüm 5.1'deki
giden ses akışıyla (0x31) gider; her parçadaki PTT bayrağı vericiyi açar, akış bitince kapanır. S3'teki
`kyService` örnekleri hoparlör halkası yerine bu akışa yazar. Bölüm 6'daki kurallar (500 ms kesinti, 120 s
üst sınır, tek kaynak) aynen geçerlidir; S3 ayrıca kendi sınırlarını uygular (CW 120 s, ses 30 s).
PTT'den sonra sese başlamadan önceki bekleme 5.1'deki ayarlanabilir değerdir (TA3OPS'un keyer'inde 120 ms).

**b) Harici HF telsiz (gerçek CW anahtarlama).** C6'da modülün PTT'sinden ayrı uçlar ister: KEY çıkışı
(optokuplör), harici PTT çıkışı, maniple için iki giriş (nokta, çizgi). **Zamanlama C6'da üretilir:** S3 her
öğeyi hattan yollarsa gecikme oynaklığı Mors'u bozar; maniple de aynı nedenle C6'da okunur. Taslak mesajlar
(MODÜL 1; numaralar kesin değil):

| MESAJ | Ad | Yön | İçerik |
|---|---|---|---|
| 0x14 | KEYER GÖNDER | S3 → C6 | Hız (WPM), metin (en çok 60 karakter; `[AR]` biçiminde prosign) |
| 0x15 | KEYER DURDUR | S3 → C6 | Anahtarı ve PTT'yi hemen bırak |
| 0x16 | KEYER AYAR | S3 → C6 | Hız, maniple modu (straight / iambic) |
| 0x21 | KEYER DURUM (olay) | C6 → S3 | Gönderiyor / bitti / manipleyle kesildi / süre doldu |

Kurallar: manipleye dokunmak hafıza gönderimini keser; hat koparsa ya da S3 nabzı kesilirse C6 anahtarı ve
PTT'yi bırakır; tek gönderim için üst süre C6'da da uygulanır.

**Açık:** C6'da bu dört uç için yer var mı (modül listesi kesinleşince sayılacak; sığmazsa önce maniple girişi
bırakılır). Kullanıcının elinde şu an HF telsiz yok; önce (a) yapılacak.

### 5.3 Kanal, PTT ve giden ses (5.65.0 / C6 0.6.0; TYT-5000)

C6 `FEAT_RADIO_TX` (özellik biti 3) ile duyurur. Kartta denendi: kanal ve bas-konuş çalışıyor, mikrofon sesinde parazit var (yeni devre kartını bekliyor).

- **KANAL (0x17, istek):** alan 1 = kanal 1-16. Yanıt: alan 1 = 0 tamam / 1 sınır dışı / 2 gönderme sürüyor, alan 2 = şimdiki kanal. S3 her tanışmadan sonra kanalı yeniden yollar.
- **Gönderme:** ayrı PTT isteği yok; 0x31 parçasındaki PTT bayrağı (alan 3) 1 ise verici basılır. İlk 50 ms sessizdir, C6 80 ms biriktirip çalar. Bırakma: PCM'siz, bayrağı 0 olan parça (üç kez); C6 kuyrukta kalan sesi çalıp vericiyi bırakır.
- **Hafızalı keyer (C6 0.7.0, `FEAT_RADIO_KEYER`, özellik biti 4):** aynı akış, PTT bayrağı 2. Süre sınırı 30 s olur (`RADIO_KEYER_TOT_MS`); gönderim sırasında bayrağı 1 olan tek bir parça bile gelirse sınır 10 s'ye iner, geri çıkmaz.
- **DURUM (0x20, olay):** değişince ve gönderirken 250 ms'de bir: 1 PTT, 2 kalan ms, 3 kanal, 4 bitiş nedeni (0 bırakıldı, 1 süre doldu, 2 ses kesildi, 3 bağlantı, 4 güncelleme).
- Süre dolduktan sonra S3 bayrağı bırakmadan ya da 500 ms susmadan verici yeniden basılmaz.
- **Uçlar:** 74HC595 SER GPIO19, SRCLK GPIO20, RCLK GPIO21, OE GPIO11 (3V3'e 10 kΩ şart), Q0-Q3 kanal (Gray), Q4 PTT; her çıkış bir PC817. 595 beslemesi 3V3.
- **Ses çıkışı (0.6.1: yalnızca PTT basılıyken açık, öteki zamanlarda uç 0 V):** GPIO18, I2S PDM (DAC kipi) > 1 kΩ / 47 nF iki kademe > 10 µF > 600:600 trafo > 10 kΩ / 470 Ω > 1 µF > MIC (+).

## 6. Güvenlik kuralları

Bunlar projenin değişmez kurallarının C6 tarafındaki karşılığıdır; **C6 kendisi uygular**, S3'e güvenmez.

- S3'ten 2 saniye "buradayım" gelmezse C6 **göndermeyi keser** (ekran donsa bile verici açık kalmaz).
- Giden ses akışı 500 ms kesilirse C6 PTT'yi bırakır.
- Gönderme süre sınırı (TOT) C6'dadır; **10 s** (kullanıcı kararı, 2026-12-23; `RADIO_TOT_MS`); hafızalı keyer'de **30 s** (kullanıcı kararı, 2026-12-24; `RADIO_KEYER_TOT_MS`). Aynı anda yalnızca bir kaynak (ekran, web, ağ) gönderebilir.
- Frekans sınırı (SA868S: 430 – 440 MHz; Türkiye band planı) C6'da da denetlenir; sınır dışı istek reddedilir.
- Denetim sinyalin **kapladığı aralıkla** yapılır (merkez ± yarım bant genişliği; FM 12,5 / 25 kHz), yalnızca merkez frekansla değil; aralığın tamamı lisans sınıfına açık bölümde olmalı (bölüm 12.6).
- Güncelleme sırasında telsiz kapalıdır.

## 7. Tanışma ve sürüm uyumu

1. S3 açılışta TANIŞMA yollar.
2. C6 yanıt verirse: protokol sürümü aynıysa modül sayfaları açılır; farklıysa S3 yalnızca sistem
   mesajlarını kullanır ve güncelleme önerir.
3. Yanıt yoksa S3 "yardımcı kart yok" durumunda çalışır: bugünkü bütün özellikler etkilenmez.

## 8. C6'nın S3 üzerinden programlanması

### 8.1 Olağan güncelleme (aynı hattan, ek pin gerekmez)

1. S3, GÜNCELLEME BAŞLA ile boyutu ve SHA-256 özetini bildirir.
2. Yazılım 1024 baytlık parçalarla gider; C6 yedek bölümüne yazar.
3. GÜNCELLEME BİTİR: C6 özeti doğrular, yeniden başlar.
4. **Geri dönüş:** yeni yazılım açılıp S3 ile tanışmayı başaramazsa C6 eski sürüme döner. Yeni sürüm ancak
   başarılı tanışmadan sonra "geçerli" işaretlenir.
5. Kural: güncelleme cihaz ekranından onaylanır (Web OTA ile aynı).

Yaklaşık 1,2 MB yazılım 921600 baud'da kabaca 20 saniye (hesap; ölçülmedi).

**Uygulandığı biçim (5.54.0 / C6 0.2.0):**

| Mesaj | İstek (S3 → C6) | Yanıt |
|---|---|---|
| 0x10 BAŞLA | alan 1 boyut (u32), alan 2 SHA-256 (32 bayt), alan 3 sürüm metni | alan 1 durum, alan 3 en büyük parça (1024) |
| 0x11 VERİ | **alan yapısı yok:** konum (u32, küçük bayt önce) + en çok 1024 bayt | alan 1 durum, alan 2 C6'nın beklediği konum |
| 0x12 BİTİR | boş | alan 1 durum; 0 ise C6 yanıttan sonra yeniden başlar |
| 0x13 DURUM | boş | alan 4 alıyor mu, alan 2 yazılan, alan 5 toplam, alan 1 son hata |

Durum kodları: 0 tamam, 1 boyut hatalı, 2 yer yok, 3 başlatılmamış, 4 yazılamadı, 5 eksik, 6 özet tutmadı, 7 bölüm
değiştirilemedi, 8 süre doldu.

- VERİ alan yapısı kullanmaz, çünkü bir alan en çok 255 bayt taşır.
- C6 yalnızca beklediği konumdaki parçayı yazar; başka konum gelirse yazmaz, yanıtta beklediğini söyler. S3 her
  yanıttaki konuma uyar.
- Yanıt gelmezse S3 isteği **aynı SIRA** ile yineler (veri 0,5 s, başla 4 s, bitir 6 s; 6 kez). C6 son yanıtını
  saklar ve yinelenen isteğe onu yollar; parça iki kez yazılmaz.
- C6 15 saniye veri almazsa yarım dosyayı atar (durum 8). Yeni bir BAŞLA da yarım dosyayı atar.
- Tanışma yanıtındaki özellik biti 0 "bu hattan güncellenebilir" demektir. 0.1.0'da bu bit yoktur ve güncelleme
  mesajları "bilinmeyen mesaj" diye reddedilir.
- **Geri dönüş (adım 4) önyükleyiciye dayanmaz:** C6, BİTİR'den sonra kalıcı belleğe "onay bekliyor" yazar. Yeni
  yazılım 90 saniye içinde tanışamazsa ya da üç açılışta onaylanmazsa `Update.rollBack()` ile önceki bölüme döner.
  Yeni yazılım daha `setup()`'a varamadan çöküyorsa bu yol çalışmaz; o durumda C6'nın USB'si gerekir (bölüm 8.2).
- S3 sonucu C6'nın yeniden tanışmada bildirdiği sürümden okur: gömülü sürümle aynıysa "bitti", değilse "başarısız".

### 8.2 Kurtarma (C6 boş ya da açılmıyorken; 2 ek hat ister)

- S3, C6'yı EN ve BOOT uçlarıyla fabrika önyükleyicisine sokar ve seri önyükleyici protokolüyle yazar
  (esptool'un yaptığı iş). Aday kitaplık: Espressif `esp-serial-flasher` (Apache-2.0; eklemeden önce
  lisans uyumu doğrulanacak).
- **Kutu kapalıyken C6'nın USB'sine erişilemeyeceği için bu katman önemlidir.** Olmazsa, geri dönüşün de
  kurtaramadığı bir durumda kutuyu açmak gerekir.
- İlk yükleme de bu yolla yapılabilir; böylece C6'nın USB'si hiç kullanılmaz.

### 8.0 Karar (2026-12-18, kullanıcı)

C6'ya **bir kez, kendi USB'sinden temel yazılım** yüklenir (`HamDeckC6`, sürüm 0.1.0: yalnızca bağlantı).
Bundan sonra C6, **S3 üzerinden** güncellenir: S3'e yeni yazılım yüklenince C6'nın sürümüne bakar, eskiyse onu
programlar (8.1 ve 8.3'teki öneri). Kurtarma katmanı (8.2) ilk sürümde yok; C6 açılmaz hale gelirse kendi
USB'sinden yeniden yüklenir.

### 8.3 Yazılım nereden gelir

- **Uygulandı (5.54.0):** `scripts/c6_embed.py` derlenmiş `HamDeckC6.ino.bin` dosyasını
  `EVBoard_AirRadar/src/c6_fw.h` içine gömer (sürüm, boyut, SHA-256, veri). S3 yazılımı 5.52.1'de 1,94 MB / 3 MB;
  290 KB'lik C6 yazılımı sığar.
- **Öneri:** C6 yazılımı S3 yazılımının içine gömülür. Tek dosya yüklenir; S3 tanışmada sürümü karşılaştırır,
  uyuşmuyorsa "C6 güncellensin mi?" diye sorar. S3'ün yazılım bölümünde yaklaşık 1 MB ek yer gerekir;
  sığıp sığmadığı denetlenecek.
- Alternatif: web panelinden ayrı C6 dosyası; S3 saklamadan aktarır.

## 9. Geliştirme düzeni

- Protokol tek bir ortak başlık dosyasında durur (`src/link_proto.h`); iki yazılım da onu kullanır.
- Bayt düzeyinde olduğu için host simülatörü C6'yı taklit edebilir; protokol kartsız sınanır.
- C6 yazılımı ayrı bir klasörde, aynı depoda ve aynı lisansla (GPL-3.0-or-later) tutulur.

## 10. Açık kararlar

1. ~~Ses yolu~~ **Karar (2026-12-12, kullanıcı):** ses C6'dan S3'e sayısal gider, işleme EV-Board'da (bölüm 5.1).
1b. ~~Bağlantı uçları~~ **Karar (2026-12-18):** S3 GPIO19/20, C6 GPIO22/23 (bölüm 2).
1c. ~~C6 kartı~~ **ESP32-C6-DevKitC-1** (8 MB bellek).
2. **C6'ya bağlanacak modüllerin tam listesi.** Şimdilik bilinen: iki telsiz modülü geliyor (VHF ve UHF), GPS. VHF modülün çalışacağı aralık için kural yazılacak (APRS 144.800 MHz; BTK band planı).
3. **Kurtarma için iki ek hat** S3'te ayrılabiliyor mu (doğrudan uç ya da G/Ç genişleticisi)?
4. **NanoVNA:** C6 USB host olamaz. S3'ün USB'sine bağlanırsa GPIO19/20 ile çakışır; NanoVNA'nın UART
   uçlarından C6'ya bağlamak seçenek. Model belli olunca.
5. ~~C6 yazılımını S3'e gömme: bölüm boyutu yetiyor mu?~~ **Yetiyor (5.54.0):** S3 1,94 MB + C6 0,29 MB, bölüm 3 MB. C6 büyüdükçe izlenecek.
6. Kablosuz taşıma (ESP-NOW) şimdilik kapsam dışı; kutu içinde kablolu.

## 11. Aşamalar

1. ~~Ortak başlık dosyası, çerçeve kodlayıcı / çözücü ve simülatörde sahte C6; birim testleri.~~ **Yapıldı (5.53.0).**
2. ~~C6'da tanışma, nabız, günlük. S3'te "yardımcı kart" durum satırı.~~ **Yapıldı (5.53.0); kartta çalışıyor.**
3. ~~Olağan güncelleme (8.1) ve geri dönüş.~~ **Yapıldı (5.54.0, C6 0.2.0); kartta çalışıyor; geri dönüş de çalışıyor (kullanıcı bildirdi, 2026-12-19).**
4. ~~GPS'in C6'ya taşınması (ilk gerçek modül).~~ **Yapıldı (5.55.0, C6 0.3.0; NMEA aktarımı); kartta çalışıyor.**
4b. ~~Bağlantıdan ses (5.1) ve ses yolunun kayıpsız çalışması.~~ **Yapıldı (5.57.0 – 5.59.6, C6 0.4.0); kartta 10 s'lik tonda kayıp 0, kesinti 0.**
5. Telsiz modülü ve güvenlik kuralları.
6. Kurtarma katmanı (8.2), donanım elveriyorsa.
7. Ölçüm modülleri.

## 12. Telsiz arayüzü ve APRS RF için kaynak notları

Bu bölüm C6'nın telsiz aşamasına (bölüm 11, adım 5) başlarken okunacak notlardır. İncelenen üç kaynak:

### 12.1 Esp32AprsAIO (TA1AYH / TA2PLT) — github.com/TA1AYH/Esp32AprsAIO

- Tracker, aktarıcı, iGate tek kartta. HS5TQA'nın ESP32IGate projesi ve `LibAPRS_ESP32` modem kitaplığı
  üzerine kurulu. Depo **GPL-3.0** (LICENSE dosyası GPL v3 metni; kaynak dosyalarda "or later" ibaresi
  görmedim). Lisansımızla (GPL-3.0-or-later) birlikte kullanılabilir görünüyor; kod alınırsa kaynak ve yazar
  dosya başına yazılır ve o dosyalar GPL-3.0 olarak işaretlenir. Almadan önce dosya başlıkları yeniden okunacak.
- **Modem doğrudan taşınamaz:** gönderme klasik ESP32'nin iç DAC'ını (I2S üzerinden, GPIO26), alma iç ADC'nin
  I2S kipini (GPIO36) kullanıyor; örnekleme 38400 Hz. **C6'da ve S3'te iç DAC yok.** Taşınabilir olan
  mantık: 512 girişli sinüs tablosuyla ton üretimi (1200 / 2200 Hz faz artışları), HDLC bit doldurma, NRZI,
  AX.25 çerçeve ve CRC, ayarlanabilir ön ek (preamble) ve kuyruk (tail). Çıkış bizde direnç merdiveni,
  PWM + süzgeç ya da ses kodeği olacak.
- **Bu kartta SA818 yok.** TA1AYH'nin v1.0 kodunda `SA818` seçeneği kapalı (`main.h` içinde yorum satırı) ve parça
  listesinde modül bulunmuyor: kart harici bir telsize 6 uçlu bağlantıyla (ses giriş / çıkış, PTT) bağlanıyor,
  ikinci seri port GPS'e verilmiş. SA818 kodu, temel alınan ESP32IGate'in `ESP32DR_SA818` kartından kalma;
  seçenek açılınca derlenir.
- **Bilinen risk: modülle APRS gönderme.** TA1AYH forumda (telsizciler.org, Şubat 2023) SA818-V'yi denediğini,
  alıcı olarak iyi çalıştığını, APRS vericisi olarak beklediği sonucu alamadığını yazıyor. Aynı konuda
  `#define SA818` satırı açılınca modülün web sayfasındaki Radio sekmesinden ayarlanabildiğini gösteriyor:
  TX / RX 144.8000, TX ve RX için küçük frekans düzeltmeleri (ekran görüntüsünde -200 ve -100), CTCSS kapalı,
  25 kHz, güç LOW, ses 7, susturucu 0. Bir sonraki iletide SQL bağlantısı için şemada düzeltme yaptığını söylüyor.
  Aynı konuda başka bir amatör (Haziran 2023) SA818'i alma ve göndermede sorunsuz kullandığını, **modüle giren ses
  seviyesi yüksekse paketlerin bozulduğunu** yazıyor; TA1AYH bunu deneyeceğini söylemiş, sonucu yazılmamış.
  Yani ilk bakılacak şey mikrofon girişindeki seviye: ayarlı dirençle düşükten başlanır.
  **Kural:** gönderme işine başlamadan önce her iki modülle (VHF ve UHF) birer deneme paketi gönderilip bağımsız
  bir alıcıda çözülüp çözülmediğine bakılır; olmazsa harici telsiz yoluna (12.3) geçilir. Olası nedenler
  (tahmin; doğrulanmadı): modülün ses süzgeçleri ve ön vurgusu, PTT sonrası oturma süresi (kısa ön ek),
  mikrofon girişinde kırpılma, frekans kayması.
- **SA818 / SA868 denetimi** (o kalan koddan; UART 9600 baud): `AT+DMOCONNECT`, `AT+DMOSETGROUP=bw,tx,rx,ctcss,sql,ctcss`,
  `AT+DMOSETVOX=0`, `AT+DMOSETMIC`, `AT+SETTAIL=0`, `AT+SETFILTER=1,1,1` (veri için vurgulama ve süzgeçler
  kapalı), `AT+DMOAUTOPOWCONTR`. PTT ayrı bir uç. Komutlar modülün kendi belgesinden doğrulanacak.
- **Aktarıcı kuralları:** WIDEn-N azaltma, TRACEn-N'de kendi çağrı işaretini yola ekleme, yolunda kendi
  çağrı işareti zaten kullanılmışsa yinelememe, `qA` ve `TCP` öğelerinde durma, NOCALL / MYCALL kaynaklı
  paketleri atma.
- **iGate kuralları:** yolunda `RFONLY` ya da `TCPIP` olan paket internete geçirilmez (`NOGATE` de eklenecek);
  başlık TNC2 biçiminde kurulur.
- **Fikirler:** internet yokken kendiliğinden aktarıcıya dönme; seçilen bir arkadaşın işareti duyulunca
  sesli uyarı (bizde hoparlör var, APRS tarafına hemen eklenebilir).
- Projenin ölçütü: WA8LMF TNC sınama kaydının 1. parçasında 800'den çok paket. Kendi AFSK çözücümüzü
  (`57_aprs_rf.ino`) aynı kayıtla ölçebiliriz; kaydın kullanım koşullarına önce bakılacak.

### 12.1b ESP32s3APRS (F4JMZ, Marc Capdeville) — github.com/mcapdeville/esp32s3aprs

- APRS işaret / tracker / kayıt cihazı, **USB KISS TNC**, USB ses FM alıcı-verici, MicroPython kabuğu.
  **ESP32-S3 üzerinde** (bizimkiyle aynı çip; iç DAC yok), ESP-IDF ile C dilinde. Ekran SSD1680 (e-kâğıt), GPS.
- Yazılım **GPL v3 (or later)**: bizim lisansımızla aynı. Donanım CERN-OHL-S v2; OSHWA sertifikalı (FR000031,
  Nisan 2026). Sürüm 0.0.1.
- **Neden önemli:** S3'te AFSK modemin (alma ve gönderme) nasıl yapıldığının çalışan örneği; Esp32AprsAIO'daki
  modem klasik ESP32'ye bağlıyken bu doğrudan bizim çipte. Telsiz aşamasına başlarken **ilk okunacak kaynak.**
- **Depo okundu (2026-12-12; çalıştırılmadı).** Her kaynak dosyada `SPDX-License-Identifier: GPL-3.0-or-later`
  ve yazar başlığı var; kod alınırsa bu başlıklar korunur. Tek sürüm notu: "25/04/2025 Initial release".
- **Telsiz modülü SA868** (bizimkiyle aynı aile); sürücüsü ayrı bir bileşen (`SA8x8/`: uart, receiver,
  transmiter, gpio).
- **Gönderme (DAC'sız):** I2S **PDM TX** kipi, tek uçtan ("DAC" yuvası; saat ucu yok). Çıkış bir RC süzgeçle
  modülün mikrofon girişine gider. Göndermiyorken uç yüksek empedansa alınıyor. **Bizim için anahtar teknik:**
  direnç merdiveni ya da PWM yerine tek uç + RC yeter. (C6'da da I2S PDM TX olduğunu sanıyorum; çipin
  belgesinden doğrulanacak.)
- **Alma:** `adc_continuous` (DMA ile sürekli ADC), kesme içinden kuyruğa. Örnekleme **52800 Hz**
  (1200 baud'un 44 katı), çerçeve 24 örnek.
- **Modem:** `afsk_demod.c` / `afsk_mod.c` / `modem_afsk1200.c`, FIR süzgeç, NRZI, HDLC kodlayıcı ve çözücü
  ayrı dosyalarda; AX.25 bağlantı ve fiziksel katmanı (`ax25_lm.c`, `ax25_phy_simplex.c`), KISS (`kiss.c`).
- **Zamanlama varsayılanları** (`ax25_phy_simplex.c`): **TXDELAY 900 ms** (verici açılışı), dilim 100 ms,
  p-persistence 0,63, 10 dakikalık gönderme sınırı, 10 saniyelik "hattı tutmama" sınırı. Modülün vericisi geç
  oturduğu için ön ek uzun tutulmuş; TA1AYH'nin gönderme sorununun bir nedeni kısa ön ek olabilir (tahmin).
- **Modül komutları** (`SA8x8/uart.c`, 9600 baud): `AT+DMOCONNECT`, `AT+DMOSETGROUP`, `AT+DMOSETVOLUME`,
  `AT+SETFILTER`, `AT+SETTAIL`, `AT+VERSION:`, `AT+RSSI?:`. Ayrıca SQ (susturucu girişi), HL (güç), PD (uyku),
  PTT uçları.
- **Kartın uçları** (Kconfig varsayılanları; yalnızca örnek, bizim kartta farklı olacak): telsiz UART TX 42 /
  RX 41, ADC 8, PDM çıkış 40, SQ 3, HL 48, PD 45, PTT 37; GPS TX 47 / RX 21.
- **USB:** iki CDC-ACM port (KISS TNC ve MicroPython konsolu) ve UAC2 ses (telsiz sesini bilgisayara verip
  almak). Kutudan tek USB çıkacağı için bize uyan bir fikir; S3'ün USB'si bizde GPIO19/20 ile çakışıyor (bölüm 2).
- **Taşıma notu:** ESP-IDF 5 sürücüleri (`driver/i2s_pdm.h`, `esp_adc/adc_continuous.h`) kullanıyor; Arduino
  çekirdeğimiz bunları içeriyor olmalı, derleyerek doğrulanacak. Modem dosyaları donanımdan bağımsız görünüyor.

### 12.2 BravoDIGI (Arduino Nano aktarıcı; yalnızca derlenmiş yazılım ve Windows ayar programı)

- Kaynak ve lisans yok; kod alınmaz. `APBK20` kimliğiyle bölgedeki bazı aktarıcılarda çalışıyor.
- Ayar listesi örnek alınabilir: SSID 0–15 için ayrı süzgeç, paket türü süzgeci (nesne, telemetri),
  önek / sonek süzgeci, dört ayrı işaret (her biri kendi aralığı ve yoluyla), ön ek süresi.
- Aynı kart **KISS TNC** olarak da çalışıyor. KISS desteği (seri hattan harici bir TNC) bizde ayrı bir modül
  olabilir: SA868 gelmeden radyodan APRS alıp göndermenin en kısa yolu.

### 12.3 Harici telsiz arayüzü (klasik Arduino APRS şeması)

Elde bir el / araç telsizi varsa modül yerine ya da yanında kullanılır; 144.800 MHz APRS için gerekli
(SA868S 430–440 MHz ile sınırlı).

- **Alış:** telsiz hoparlörü → 100 nF → besleme ortasına oturtan iki eşit dirençli bölücü → analog giriş.
- **Gönderme:** dört sayısal çıkış + ağırlıklı dirençler (yaklaşık 1K, 2K2, 3K9, 8K2) = 4 bitlik çevirici →
  100 nF süzgeç → seviye ayarlı direnç → 10 µF → mikrofon girişi.
- **PTT:** çıkış → 1K → NPN transistör → telsizin PTT hattı.
- **ESP'ye uyarlama:** besleme 3,3 V (bölücü 3,3 V'a bağlanır, giriş 1,65 V çevresinde); telsizin ses
  düzeyi girişi taşırmamalı (gerekirse seri direnç); PTT için bölüm 6'daki kurallar aynen geçerli.
- Değerler bir ekran görüntüsünden okundu; kurmadan önce özgün şemayla karşılaştırılacak.

### 12.4 ESPRI (kamilsss655) — github.com/kamilsss655/ESPRI

İncelendi 2026-12-12 (son değişiklik 2025-03-21, ESP-IDF 5.2.1, klasik ESP32, Apache-2.0: GPLv3 projeye
alınabilir). Bir el telsizine (UV-K5) Kenwood soketinden bağlanan küçük kart: sesi ESP'de örnekler, işler,
kaydeder, ses / Mors / AFSK / WAV gönderir; web paneli (Vue) ve WebSocket bildirimleri.

- **Alınacaklar:** 5.1'deki "C6'da doğrulanacaklar" (ADC hız hatası, sıfır noktası, ortalama, `pwm_audio`,
  PTT bekleme süreleri). Kart şeması ve parça listesi açık (`hardware/v2/`: schematic.pdf, bom.csv): PTT için
  MOSFET (SI2301 / 2N7002), ses yolunda 4,7 nF + 100k RC süzgeç, HT7333 düzenleyici. SA868 arayüz kartı
  çizilirken karşılaştırılacak; değerler kurmadan önce özgün şemadan okunacak.
- **Almayacaklar:** AFSK'sı AX.25 değil (HDLC çerçevesi, NRZI, CRC yok; APRS olarak çözülemez). Gönderme
  süre sınırı yok. Açılışta kendi Wi-Fi ağını açıyor (ad bir Nokia modemi taklit ediyor, parola
  `mypassword`) ve web paneli / API girişsiz: yakındaki herkes vericiyi çalıştırabilir. Küçük hatalar: AFSK
  giriş denetiminde alt sınırlar üstüne yazılıyor; beacon görevine ömrü biten yerel değişken veriliyor.

### 12.5 rot13labs fox (c0ldbru) — github.com/c0ldbru/fox

İncelendi 2026-12-12 (son değişiklik 2024-08-03, GPLv3). XIAO ESP32-C3 + SA868 ile tilki avı vericisi; KN4CK'nin
YAFB projesinden (github.com/N8HR/YAFB) sadeleştirilmiş.

- **Alınacaklar:** SA868 AT komutlarının (`AT+DMOCONNECT`, `AT+DMOSETGROUP=bw,tx,rx,ctcss,sql,ctcss`,
  `AT+DMOSETVOLUME`, 9600 baud) bir örneği daha; uçlar: PTT (LOW = gönder), PD (LOW = uyku), H/L (LOW = düşük
  güç; yazar HIGH'ın sorun çıkardığını not etmiş, güç kaynağı yetersizliği olabilir: kart başında bakılacak).
  Ses, kartın ucundan LEDC kare dalgayla mikrofon girişine veriliyor (5.1'deki PWM seçeneğiyle aynı yön;
  burada süzgeç ve seviye ayarı yok).
- **Almayacaklar:** Mors tonu yanlışlıkla 8 kHz (`morsetone * 10`), ses bandının dışında. Mors ile çağrı
  işareti değil "Fox Hunt" veriliyor; tanınmış bir şarkı çalıyor (amatör bantta müzik birçok ülkede yasak).
  Modül yanıtları okunmuyor; bant genişliği ve susturucu ayarı kullanılmıyor. Arduino-ESP32 3.x'te
  kaldırılan `ledcSetup` / `ledcAttachPin` ile yazılmış.
- **Fikir (planlanmadı):** SA868 kartı gelince HamDeck'te tilki avı kipi: kurallara uygun verici (çağrı
  işareti Mors ile, müzik yok, süre ve aralık ayarlı, bölüm 6'daki sınırlar) ya da avcı tarafında sinyal gücü
  (RSSI) izleme. SA868'in RSSI okuma komutu doğrulanacak.

### 12.6 HAM Operator Toolbox (DO6SJR, sjunger) — github.com/sjunger/ham-operator-toolbox

İncelendi 2026-12-12 (0.19.0-beta.3, 2026-12-09; GPLv3: kod alınabilir). Bilgisayar programı (Python + WSJT-X
kodekleri): FT8'den DATV'ye çok kip, HackRF / ESP32-C5 / CAT telsiz. HamDeck'e doğrudan değil, şu parçalarıyla
yararlı:

- **Gönderme izni** (`src/hamtoolbox/geraete/sicherheit.py`, `bandplan.py`): her gönderimden önce kaplanan
  aralık (alt–üst Hz, bant genişliği, kip) lisans sınıfı ve IARU bant planıyla denetlenir; uymazsa gönderme
  kilitlenir. C6'daki frekans sınırı için örnek (bölüm 6).
- **Laboratuvar / tezgâh kipi:** yalnızca kabloyla, zayıflatıcı ya da yapay yük üzerinden gönderme; onaylanan
  bir uyarıyla açılır, program kapanınca biter; başlıkta sürekli yazar. SA868 kartı ilk kez denenirken aynı
  düzen kullanılacak.
- **AX.25 / APRS** (`src/hamtoolbox/modi/packet/`: ax25, afsk, aprs, g3ruh 9600; ~1000 satır) ve sınamaları
  (`tests/test_packet*.py`, `test_aprs_bestaetigung.py`): radyodan APRS gönderici yazılırken başvuru (HDLC
  çerçeve, bit doldurma, NRZI, FCS, onaylı mesaj). Python; C'ye aktarılırken GPLv3 kaynak gösterilir.
- **Ölçüm düzeni:** iki HackRF arasında kabloyla bütün kiplerin canlı sınaması ve ölçüm kaydı
  (`docs/messprotokoll-zwei-hackrf.md`): bizim AFSK çözücüyü ölçme işi için yöntem örneği.

### 12.7 esp32-tnc (W0SIG, Tim Vetter) — github.com/finitor/esp32-tnc

İncelendi 2026-12-12 (son değişiklik 2026-12-07; Artistic License 2.0 + Data2G arayüz istisnası; GPLv3 ile
birlikte kullanımı ayrıca incelenmeli, kod almayı düşünmüyoruz). Sıradan bir ESP32-S3-DevKitC-1 (N16R8) üstünde
tam bir HF veri modemi (SC-FDE + CPM, LDPC, ARQ); bilgisayara USB'den sürücüsüz ağ kartı (CDC-NCM) olarak
görünür, VARA / Data2G / KISS / rigctld sunar. Bizim ses tasarımımızı (5.1) aynı işlemcide doğrulayan bir örnek:

- **Çekirdek ayrımı:** Çekirdek 0'da hiç beklemeyen 10 ms'lik ses zamanlayıcısı, USB ve ağ; Çekirdek 1'de
  modem. Aralarında kilitsiz tek üretici / tek tüketici halka tamponlar (~1,28 s). S3'te ses çözücülerimiz
  (AFSK, SSTV, DTMF) çoğaldığında aynı ayrım düşünülecek.
- **Ses taşıma:** 8 kHz 16 bit PCM, 10 ms'de bir 168 baytlık paket, 60 ms titreşim tamponu, yarı çift yönlü
  (gönderirken alma susar). Bizim 5.1'deki parça boyu ve tamponla neredeyse aynı.
- **PTT bayrağı her ses bloğunda**, genlikten değil; gönderimin başında 50 ms sessiz bölüm (5.1'e eklendi).
- **Ağır işi parçalama:** uzun süren çözme (LDPC) her 10 ms'de sınırlı bir dilim yapılarak bölünür; işlemci
  saniyelerce donmaz. AFSK / SSTV çözücülerinde de ilke bu.
- **Ağ üzerinden TNC:** KISS (TCP), rigctld ve canlı ses izleme portları. HamDeck'in AFSK modemi de ağdan
  KISS TNC olarak sunulabilir (README planlananlar).

### 12.8 ESP32APRS Audio, esp32_loraprs, TBTracker-ESP32, LightGateway

İncelendi 2026-12-12; dördü de GPLv3 (kod alınabilir, kaynak gösterilir).

- **ESP32APRS Audio** (nakhonthai, HS5TQA) — github.com/nakhonthai/ESP32APRS_Audio (2026-07-12): ESP32,
  ESP32-S3, C3 ve **C6** için iGate / aktarıcı / izleyici / WX / telemetri; **SA8x8 desteği** ve açık donanım
  `ESP32DR_SA868` (şema ve Gerber `doc/ESP32DR_SA868/`; oshwlab.com/APRSTH/esp32sa818). Modem kodu `lib/LibAPRS_ESP32/`
  (vp-digi'den: 1200 AFSK, 300 AFSK HF, S3'te 9600 G3RUH, V.23; FX.25; analog + sayısal kanal meşgul algılama;
  BPF / HPF süzgeçleri). ADC sürekli kip 38,4 kHz; çıkış DAC'ı olmayan çiplerde **sigma-delta** (`driver/sdm.h`).
  HamDeck için en yakın örnek: C6 + SA868 kartımızın şeması bununla karşılaştırılacak; radyodan APRS göndericisi
  için C ile yazılmış, mikrodenetleyiciye uygun başvuru (HAM Operator Toolbox'ın Python koduna ek). Web panelinde
  giriş, WireGuard, MQTT, BLE KISS de var.
- **vp-digi** (sq8vps) — github.com/sq8vps/vp-digi: ESP32APRS Audio'nun modem kaynağı (STM32 için yazılmış
  aktarıcı); ayrıca okunacak.
- **esp32_loraprs** (sh123) — github.com/sh123/esp32_loraprs (2026-04-01): LoRa / FSK KISS modem (Bluetooth,
  BLE, USB, TCP), APRS-IS iGate, aktarıcı, Codec2 sayısal ses. SX126X öneriyor (SX127X sıcaklıkla kayıyor, dar
  bantta sorunlu); 1 W modüllerde gücü 20–22 dBm ile sınırlamayı öğütlüyor. AX.25 ile metin (TNC2) paket
  biçimleri arasında seçim: LoRa APRS ağlarıyla uyum için önemli.
- **TBTracker-ESP32** (RoelKroes, PD7BOR'un donanım örneğiyle) — github.com/RoelKroes/TBTracker-ESP32 (0.5.3,
  2026-04-10): yüksek irtifa balonu izleyicisi (LoRa, LoRa-APRS, AFSK APRS, RTTY, Horus 4FSK, SSDV resim).
  Not: AFSK APRS'i yalnızca DAC'lı klasik ESP32'de çalıştırabiliyor; S / C serisinde çalışmıyor — DAC'sız
  çipte ses üretiminin ayrıca çözülmesi gerektiğinin bir kanıtı (yukarıdaki sigma-delta yolu).
- **LightGateway 1.0** (lightaprs) — github.com/lightaprs/LightGateway-1.0: ESP32-S3 Mini + EBYTE E22-400M22S
  (SX1268, 22 dBm) hazır LoRa APRS iGate kartı (QRP Labs satıyor). Örnek kodlar ve veri sayfaları; 433 MHz LoRa
  için modül seçiminde başvuru.

### 12.9 Toplu inceleme (2026-12-12, ikinci liste)

- **PA2RDK ESP32 144 MHz APRS Transceiver** — github.com/pa2rdk/ESP32-144MHz-APRS-Transceiver (V2.9, 2024-08-15,
  **MIT**): ESP32 + DRA818V (SA818 ailesi) + dokunmatik ekranlı tam 2 m telsiz: APRS (LibAPRS), ses, tarama,
  röle listesi, kayma, SWR ölçer, gönderim sonrası beacon, web sayfaları. İki kartın şeması
  (`SchemaMainBoard.jpg`, `SchemaDRABoard.jpg`) ve baskı devre dosyaları depoda. SA868 kartımız ve telsiz
  sayfamız için en yakın, kodu alınabilir örnek.
- **OK5TVR LoRa APRS & Radiosonde Terminal** — github.com/ok5tvr/esp32-lora-aprs-terminal (v2.13.3-dev,
  2026-12-11; depoda lisans dosyası görünmüyor, kod alınmaz): tek SX1278 ile LoRa APRS, **RS41 radyosonda**
  (tarama, geçmiş, pusulayla yön) ve **433,92 MHz OOK termometreler** (19 protokol grubu, Temp433'ten, Apache 2.0;
  bu tablolar ayrıca alınabilir). Üçü aynı radyoyu sırayla kullanır. RA-02 410 MHz altında deneysel.
- **SSTV-and-Beyond** (Tysonpower, GPLv3) — ESP32-CAM + SA818: kamera resmine çağrı işareti / telemetri
  yazıp **PD120 SSTV** olarak 144,500'de, APRS'i 144,800'de gönderen balon vericisi (iki uçuşta denenmiş).
  `sstv.ino`: PD120 zamanlaması; SA818 ile SSTV gönderme işinde başvuru.
- **ESP32-satellite-aprs-bot** (rberaldo, GPLv3) — APRS-IS süzgeciyle (`b/RS0ISS/DP0SNX*/YB0X*`) uydu
  aktarıcılarından geçen paketleri Telegram'a bildiriyor. Fikir README'ye alındı.
- **SoftRF** (lyusupov, GPLv3) — FLARM uyumlu yakınlık uyarı sistemi (ISM bandı, ADS-B alıcılı sürümler).
  Kendisi kapsam dışı; OGN akışını uçak radarına ekleme fikri README'ye alındı.
- **Micro Radar APRS** (rodrigoux) — kaynak kapalı; yalnızca derlenmiş dosya ve esp-web-tools kurulum sayfası
  (NVS korunur). Kurulum sayfamız için örnek.
- **walker6253/ESP32APRS_Audio** — nakhonthai'nin projesinin çatalı (günlük çıktısı eklenmiş); yeni bir şey yok.
- **qxdo/esp32-aprs** — yalnızca yapılacaklar listesi olan taslak; yeni bir şey yok.
- **Tom50505050/esp32-ham-clock** ve **mcapdeville/esp32s3aprs** daha önce incelendi (YOL_HARITASI, 12.1b).

### 12.10 Telsiz İstasyonu Panosu (TA1KE), CA2RXU LoRa APRS iGate, RadioLib

İncelendi 2026-12-12.

- **Telsiz İstasyonu Panosu** (TA1KE, Kemal Kula) — github.com/kemalkula/esp32-ham-dashboard (2026-12-08, **MIT**,
  Türkçe belgeler; Waveshare ESP32-S3-Touch-LCD-4.3, LVGL): saat, yayılım, gri çizgi, DX cluster, IARU R1 + Türkiye
  bant planı, uydu geçişleri ve Türksat çanak açıları, APRS-IS (yalnızca dinleme) ve yaklaşma alarmı, web paneli.
  Alınabilecekler: `lib/cat480` (TS-480 CAT, **komut izin listesi** "tek kapı", akış çözücü, QSY onayı, bant dışı
  uyarısı; Hamlib yalnızca okunarak), `lib/ctydb` + `tools/gen_cty.py` (AD1C cty.dat'tan önek → ülke),
  `lib/notify` (gece sessizliği, tekrar bekleme), `lib/satpass` (GEO açıları). Bilgisayarda Unity birim sınamaları
  ve `tools/secscan.py` (göndermeden önce gizli bilgi taraması). Türk bir amatörün benzer projesi: iş birliği
  ya da karşılıklı bağlantı düşünülebilir.
- **CA2RXU LoRa APRS iGate** (richonguzman) — github.com/richonguzman/LoRa_APRS_iGate (2026-11-24, GPLv3): LoRa
  APRS ağının yaygın iGate / aktarıcı yazılımı; web kurulum sayfası. Dikkat çekenler: kanal etkinliği algılama
  (CAD) + DIFS ile kanala erişim, meşgul kanalda 10 s sonra paketi bırakma, gönderimde aşırı ısınma koruması,
  mDNS ile KISS TNC duyurusu, TNC2 çıktısı. **2026-10-05'te gelen paketlerdeki saklı XSS açığını kapatmışlar:**
  HamDeck web panelinde dışarıdan gelen metin `esc()` ile kaçırılıyor (deftere giden spot alanları dahil; 2026-12-12'de
  bakıldı); yeni panel alanlarında da aynı kural.
- **RadioLib** (jgromes) — github.com/jgromes/RadioLib (8.0.0, 2026-12-11, **MIT**): SX126x / SX127x / LR11x ve
  diğer modüller için sürücü; ayrıca AFSK, AX.25, APRS, Morse, RTTY, SSTV, SSDV, Pager, FSK4 katmanları ve
  "ExternalRadio" (harici telsizi bir uçtan sürme). 433 MHz LoRa işinde sürücü olarak kullanılacak.

### 12.11 Toplu inceleme (2026-12-12, üçüncü liste)

- **rdio** (loopmasta) — github.com/loopmasta/rdio: iPhone'u SA818S / DRA818'li bir ESP32 üzerinden VHF/UHF
  telsize çeviriyor. Depoda yalnızca donanım (KiCad 10, betikle üretilmiş) ve ekran görüntüleri var; **yazılım ve
  lisans yok**, yalnızca fikir alınır. Bizim kararımızla örtüşenler: alınan ses telefona **16 kHz mono PCM**, giden ses
  PTT basılıyken ters yönde (bölüm 5.1 ile aynı); PTT bağlantı kopunca, ses gelmeyince ve 120 s sonra bırakılır; aynı
  anda tek gönderen. Donanım: UART GPIO16/17, PTT GPIO21 (10 k yukarı çekme, düşük = gönder), susturucu girişi, H/L güç
  ucu **yalnızca open drain** (0,5 W için aşağı çekilir, 1 W için bırakılır, asla yukarı sürülmez), alınan ses ADC'ye
  kuplaj kondansatörü + 1,65 V bölücüyle, giden ses DAC'tan ~1/100 zayıflatıcıyla, modül beslemesinin yanında
  220 µF + 100 nF (gönderirken 0,75 A'e kadar). 2 m / 70 cm için 7. dereceden Chebyshev alçak geçiren süzgeç (benzetimde
  2. harmonik 52 / 63 dB bastırma; yapılıp ölçülmemiş). Birden çok telsiz Bonjour `_rdio._tcp` ile duyuruluyor; bizim
  KISS TNC için düşündüğümüz mDNS duyurusuyla aynı yol.
- **Esp32-KiwiSDR-client** (Edunts5962, MIT) — ES3C28P (2,8" ESP32-S3) üzerinde KiwiSDR dinleme. Protokol (kiwiclient'a
  göre): aynı numarayla iki WebSocket, `/SND` (ses + S-metre) ve `/W/F` (şelale); `SET auth t=kiwi p=`, `SET AR OK in=12000
  out=48000`, `SET mod=lsb low_cut=-2700 high_cut=-300 freq=7074.000`, `SET zoom=.. cf=..`, 2 s'de bir `SET keepalive`.
  Ses IMA-ADPCM (4 bit, ~6 kB/s), PSRAM'de 5 s tampon; şelale satırı 1024 nokta, ekran genişliğine en büyük değerle
  indirgeniyor, gürültü tabanı satırın 25. yüzdeliği. Yanıtlar: `too_busy`, `badp`, `down`. Ayrıca CW / RTTY / FAX ve
  ft8_lib (MIT) ile FT8 çözücü, "en iyi alıcı" ölçümü, OpenWebRX ile VHF/UHF alıcılar. **Kendi belgesine göre gerçek
  kartta ve gerçek KiwiSDR'da henüz denenmemiş.** Bizde ses yolu DMR LISTEN ile ortak olur; iç bellek nedeniyle DMR
  moduyla aynı anda çalışmaz.
- **esp32_loradv** (sh123, GPL-2) — SX1268 E22-400M30S/M33S ile LoRa ya da FSK üzerinden Codec2 / OPUS sayısal ses telsizi
  (I2S mikrofon INMP441, I2S hoparlör MAX98357A, uykuda 30–40 mA). Protokolsüz, yalnızca kodek çerçeveleri. LoRa modülü
  SX1268 seçilirse aynı kipte uyumlu çalışma düşünülebilir; Codec2'yi (LGPL) S3 kaldırır. Lisans GPL-2 olduğu için kod
  alınmaz, parametreler belgelenirse uyum yeter.
- **SkyWave SDR** (olegantonov, MIT) — DRA818V + DRA818U + Si5351/TLV320AIC3204 I/Q HF karma tasarım; hiçbir kart
  üretilmemiş, yazılım yalnızca arayüz. Alınacak tek ders: RF sürücüleri doğrulanana kadar yazılım **gönderme kilitli**
  açılıyor (`PREVIEW - NO RF`, PTT'de `TX BLOQUEADO`) ve PTT 30 s zaman aşımı; bizim tezgâh kipiyle aynı fikir.
- **Portable ESP32-S3 SSTV generator** (mat1112, ZS6EG; lisans yok) — kamera ve DAC olmadan SSTV: sinüs tablosuyla DDS,
  GPIO4 PWM doğrudan telsizin mikrofon girişine, GPIO5 PTT. Telsizin RF'i karta karışıyormuş; blendajlı kablo çözmüş.
  Bizde SSTV gönderme C6 üzerinden sayısal ses olarak gider (bölüm 5.1), ama DDS yöntemi C6'da da aynı.
- **esp32_loraprs** (sh123): bölüm 12.8'de incelendi.

