# HamDeck ESP32

*(eski adı: EVBoard AirRadar)*

[ESP32-S3-LCD-EV-Board](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-lcd-ev-board/index.html) için çok modlu bir amatör telsiz ve havacılık ekranı: canlı uçak radarı, APRS haritası, BrandMeister DMR izleme, amatör uydu geçişleri, Meshtastic (MESH) ağı ve HAM RADIO araçları (istasyon saati, işaret vericiler, bant planı, röleler, yayılım). Tek bir Arduino dosyası; bilgisayar ya da ek sunucu gerektirmez.

<p align="center">
  <a href="https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-lcd-ev-board/index.html"><img src="docs/img/board.png" width="220" alt="ESP32-S3-LCD-EV-Board"></a><br>
  <sub><a href="https://www.e-komponent.com/esp32-s3-lcd-ev-board">Türkiye'de satış: e-komponent</a></sub>
</p>

**v5.68.0** · [English](README.en.md) · [Kullanım kılavuzu](docs/KULLANIM.md) · [Sürüm geçmişi](CHANGELOG.md)

## Tarayıcıda deneyin

**▶ [HamDeck ESP32 web simülatörü](https://hamdeck.serkantan.com.tr/)**. Kart olmadan dokunmatik arayüzü kullanabilirsiniz: uçak radarı, APRS haritası, DMR, uydular, MESH, HAM RADIO araçları, KiwiSDR dinleme ve telsiz sayfası. Örnek verilerle ve sessiz çalışır; BOOT düğmesi radar ile uçak listesi arasında geçiş yapar.

## Ekran görüntüleri

<table>
  <tr>
    <td align="center"><img src="docs/img/radar.png" width="250" alt="Radar"><br>Radar</td>
    <td align="center"><img src="docs/img/aircraft-detail.png" width="250" alt="Uçak ayrıntısı"><br>Uçak ayrıntısı</td>
    <td align="center"><img src="docs/img/aircraft-list.png" width="250" alt="Uçak listesi"><br>Uçak listesi</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/aprs-station-list.png" width="250" alt="APRS istasyon listesi"><br>APRS istasyon listesi</td>
    <td align="center"><img src="docs/img/aprs-weather-station.png" width="250" alt="Hava istasyonu"><br>Hava istasyonu</td>
    <td align="center"><img src="docs/img/aprs-messages.png" width="250" alt="APRS mesajları"><br>APRS mesajları</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/dmr-monitor.png" width="250" alt="DMR izleme"><br>DMR izleme</td>
    <td align="center"><img src="docs/img/aprs-beacon.png" width="250" alt="Konum bildirme ayarları"><br>Konum bildirme ayarları</td>
    <td align="center"><img src="docs/img/manual/home.png" width="250" alt="Açılış ekranı"><br>Açılış ekranı (HOME)</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/radar-settings.png" width="250" alt="Radar ayarları"><br>Radar ayarları</td>
    <td align="center"><img src="docs/img/aprs-settings.png" width="250" alt="APRS ayarları"><br>APRS ayarları</td>
    <td align="center"><img src="docs/img/wifi-keyboard.png" width="250" alt="Ekran klavyesi"><br>Ekran klavyesi</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/sat-passes.png" width="250" alt="Uydu geçişleri"><br>Uydu geçişleri</td>
    <td align="center"><img src="docs/img/sat-satellite.png" width="250" alt="Uydu sayfası"><br>Uydu sayfası</td>
    <td align="center"><img src="docs/img/sat-pass.png" width="250" alt="Geçiş sayfası"><br>Geçiş sayfası</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/ham-clock.png" width="250" alt="İstasyon saati"><br>İstasyon saati</td>
    <td align="center"><img src="docs/img/ham-beacons.png" width="250" alt="İşaret istasyonları"><br>İşaret istasyonları</td>
    <td align="center"><img src="docs/img/ham-band-plan.png" width="250" alt="Bant planı"><br>Bant planı</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/ham-repeaters.png" width="250" alt="Röle listesi"><br>Röle listesi</td>
    <td align="center"><img src="docs/img/ham-repeater-detail.png" width="250" alt="Röle ayrıntısı"><br>Röle ayrıntısı</td>
    <td align="center"><img src="docs/img/ham-repeater-map.png" width="250" alt="Röle haritası"><br>Röle haritası</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/manual/ham-menu.png" width="250" alt="HAM RADIO menüsü"><br>HAM RADIO</td>
    <td align="center"><img src="docs/img/manual/pota-list.png" width="250" alt="POTA spotları"><br>POTA spotları</td>
    <td align="center"><img src="docs/img/manual/log-list.png" width="250" alt="Görüşme defteri"><br>Görüşme defteri</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/manual/ham-openings.png" width="250" alt="VHF/UHF açılışları"><br>VHF/UHF açılışları</td>
    <td align="center"><img src="docs/img/manual/radar-metar-list.png" width="250" alt="Çevredeki meydanlar"><br>Çevredeki meydanlar</td>
    <td align="center"><img src="docs/img/manual/ham-cw-decoder.png" width="250" alt="Mors çözücü"><br>Mors çözücü</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/manual/ham-dtmf.png" width="250" alt="DTMF"><br>DTMF</td>
    <td align="center"><img src="docs/img/manual/gps-fix.png" width="250" alt="GPS"><br>GPS</td>
    <td align="center"><img src="docs/img/manual/aprs-map.png" width="250" alt="APRS haritası (kartta)"><br>APRS haritası (kartta çekildi)</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/manual/dxc-list.png" width="250" alt="DX CLUSTER"><br>DX CLUSTER</td>
    <td align="center"><img src="docs/img/manual/rpt-path.png" width="250" alt="Röleye görüş hattı"><br>Röleye görüş hattı</td>
    <td align="center"><img src="docs/img/manual/ham-aurora.png" width="250" alt="Aurora"><br>Aurora</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/manual/ham-sstv.png" width="250" alt="SSTV alıcı"><br>SSTV alıcı</td>
    <td align="center"><img src="docs/img/manual/ham-sstv-gallery.png" width="250" alt="SSTV galeri"><br>SSTV galeri</td>
    <td align="center"><img src="docs/img/manual/ham-sstv-send.png" width="250" alt="SSTV gönderme"><br>SSTV gönderme</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/manual/radio.png" width="250" alt="Telsizle konuşma (RADIO)"><br>Telsizle konuşma (RADIO)</td>
    <td align="center"><img src="docs/img/manual/radio-log.png" width="250" alt="Telsiz kaydı"><br>Telsiz kaydı</td>
    <td align="center"><img src="docs/img/manual/kiwi-listen.png" width="250" alt="KiwiSDR ile HF dinleme"><br>KiwiSDR ile HF dinleme</td>
  </tr>
</table>

APRS haritası dışındaki görüntüler bilgisayardaki simülasyondan alındı: cihazdaki çizim kodunun aynısı, örnek verilerle çalıştırıldı. Görünen çağrı işaretleri, mesajlar ve uydu geçiş saatleri deneme verisidir. APRS haritası kartın ekranından çekildi (simülasyon gerçek harita karolarını indirmez).

## Ne yapar

**Uçak radarı**
- Seçtiğiniz konumun çevresindeki uçakları dönen tarama çizgili bir radar ekranında gösterir.
- Veriyi gönüllü ADS-B ağlarından (adsb.fi ve adsb.lol) ya da yerel ağınızdaki `dump1090` / `readsb` alıcısından (`LOCAL ADS-B`) akışlı JSON ayrıştırıcıyla alıp birleştirir.
- Hızlı süzgeçler (`ALL / MIL / EMG / LOW<10k / HI>10k`) ve uzaklığa göre sıralı uçak listesi.
- Uçağa dokununca ayrıntı sayfası açılır: tip, tescil, irtifa, hız, rota, squawk, rüzgâr ve güzergâh.
- 7500 / 7600 / 7700 yayınlayan uçak için sesli ve LED'li acil durum uyarısı.
- **Planörler ve balonlar:** Open Glider Network'ten planör, yamaç paraşütü ve hafif hava araçları (varsayılan kapalı; cihaz sahiplerinin gizlilik seçimlerine uyulur) ve SondeHub'dan yakındaki meteoroloji / amatör balonları (yalnızca UPDATE'e basınca sorulur); listede ve uçak radarında. Seçilen tek balon canlı izlenir: radarda uçuş izi, yükseklik grafiği, balonun kendi ölçtüğü rüzgârlarla iniş tahmini, istenince SondeHub'ın kendi tahmini, patlama ve iniş uyarısı, telefonda haritayı açan QR kod; sondanın ölçümlerinden hava profili ve VHF/UHF kanallaşma notu; ana ekranda ve radarda durum satırı. APRS'ten duyulan balonlar da aynı listeye girer.
- Meydan hava raporu: çevredeki (400 km) meydanların listesi, METAR / TAF çözümü, pist yan/karşı rüzgâr hesabı (`RWY`) ve uçuş kategorisi (NOAA Aviation Weather Center).
- İzler, güncellemeler arasında akıcı hareket ve veriden düşen uçağı 90 saniye tahmini konumla sürdürme.

**APRS**
- OpenStreetMap haritası üzerinde çevredeki APRS istasyonları (yapılandırılabilir APRS-IS sunucusu/portu üzerinden, canlı); dokunmatik harita kaydırma (`^ v < >`, `CENTER`).
- İstasyon ayrıntısı: son duyulma, uzaklık, hız, yorum; hava istasyonlarında sıcaklık, rüzgâr, nem, basınç, 1 saatlik / 24 saatlik / gece yarısı yağış ve konumsuz `_` WX paketleri.
- Uzaklığa ya da son duyulma zamanına göre sıralı istasyon listesi.
- İsteğe bağlı konum bildirme (beacon) ve durum yazısı. Varsayılan olarak kapalıdır.
- Mesajlaşma: gönderme, alma, alındı onayları ve yeniden deneme; hızlı alıcılar (WTSAPP ön ek boşluğu korunur) ve hızlı metinler; son 35 mesaj NVS'te saklanır.
- Hava istasyonları için sıcaklık, basınç ve rüzgâr grafiği (son 24 saat, atomik kayıtla cihazda saklanır).
- Acil durum alarmı: Mic-E "Emergency" durumlu bir paket gelince ekran açılır, LED kırmızı yanıp söner, hoparlörden uyarı çalar.

**DMR izleme**
- BrandMeister ağında, seçtiğiniz konuşma gruplarında o an kimin konuştuğunu ve son konuşanları gösterir.
- Görüşmeleri sesli olarak dinleyebilirsiniz (LISTEN; DMR numarası ve hotspot şifresi gerekir, ses cihazda `mbelib-neo` Golay C0+C1 hata gizleme ve 11-tap half-band FIR yükseltmeyle çözülür).
- Son duyulan konuşmayı tekrar dinlemek için 12 saniyelik **REPLAY** tamponu.

**Uydular**
- Sekiz yerleşik amatör uydu (ISS, SO-50, AO-91, PO-101, AO-123, CAS-3H, RS-44, FO-29) ve 2 özel NORAD `CATNR` yuvasının konumunuzdan görülen 48 saatlik geçişleri, zamana göre tek listede.
- Uydu sayfası: dinleme ve gönderme frekansı, ton, uydunun şu anki yönü ve sıradaki geçişleri.
- Geçiş sayfası: gökyüzündeki yol, doğuş / en yüksek nokta / batış saatleri ve yönleri, Güneş/Gölge (`SUN` / `ECL`) durumu, Doppler'e göre ayarlanacak frekanslar.
- Geçişten önce hoparlörden sesli uyarı (isteğe bağlı; en çok 6 uyarı NVS'te kalıcı saklanır).
- Doppler tablosu: seçilebilir `5 / 2.5 / 1 kHz` adımlar ve RS-44 / FO-29 gibi doğrusal transponder'lar için 100 Hz `LINEAR` kipi.
- Yörünge hesabı (SGP4) cihazda yapılır; yörünge verisi 12 saatte bir yenilenir (ve `REF TLE` ile elle indirilebilir) ve cihazda saklanır.

**MESH (Meshtastic)**
- Meshtastic ağını MQTT sunucusu üzerinden izler: kanal mesajları, düğümler (liste ve harita), konum, pil ve sinyal bilgisi; yanıtlar, emoji tepkileri ve atlama sayısı (5.63). Aynı yoldan mesaj gönderir. Ek donanım gerektirmez.
- AES-128/256-CTR kanal PSK şifreleme/çözme (`NONE`, varsayılan `AQ==` ya da özel Base64 anahtar), isteğe bağlı TLS (`8883`), özel port; kendi seçtiğiniz bir sunucuya hesapsız (anonim) bağlanma (TA Mesh sunucusu üyelik ister). Kanal anahtarı (PSK) yalnızca cihazda girilir; web panelinde gösterilmez, yedeğe girmez.
- Varsayılan sunucu TA Mesh topluluk sunucusudur; standart Meshtastic sunucularıyla da (`mqtt.meshtastic.org`) çalışır. Türkiye dışındaki kullanıcılar için bölgesel koordinat haritasına otomatik geçer.
- İsteğe bağlı konum paylaşımı (yaklaşık ya da tam), paket günlüğü; mesajlar ve düğümler atomik kayıtla cihazda saklanır.
- Özel mesajlarda teslim durumu (DELIVERED / NO ACK).
- STAY CONNECTED ayarıyla APRS ve MESH başka modlarda da bağlı kalır; yeni mesajlar ekranda, LED ile ve seçilen tonla bildirilir.

**HAM RADIO**
- İstasyon saati: UTC ve yerel saat, locator, gün doğumu ve batımı, gece-gündüz dünya haritası.
- NCDXF/IARU işaret istasyonları: o an hangisinin hangi bantta yayında olduğu, uzaklık ve yön.
- Bant planı: 2200 m – 10 m ve 6 m için IARU Bölge 1 planı (QRP, FT8, acil durum merkezleri); Türkiye VHF ve UHF planı bölümler, röle ve simplex kanalları, çağrı frekanslarıyla.
- Röleler: konuma en yakından başlayan liste (`Code/repeaters.csv`, 637 doğrulanmış kayıt) ya da web panelinden yüklenen özel bölge CSV'si; bant ve mod süzgeçleri (`CROSS` dahil), il haritası, frekans / kayma / ton ayrıntısı, 12 kayda kadar kendi röleniz (`MY LIST`), röleye görüş hattı (arazi profili, Fresnel bölgesi, röle yüksekliği, FSPL dB ve tahmini RX dBm).
- Yayılım göstergeleri: güneş akısı, Kp, güneş rüzgârı (NOAA SWPC) ve **80m–10m Gece/Gündüz HF Bant Koşul Matrisi**; birleştirilmiş 2 kareli VHF/UHF açılışları ve sesli uyarı (APRS-Agent, TA3HX); aurora ovali, Güney Yarımküre desteği, VHF aurora ve `VHF -> SEEN` görülebilir aurora uyarısı.
- Site verisi (5.62; varsayılan kapalı): APRS haritası projenin sitesindeki toplayıcıdan hemen dolar, bir istasyonun son 24 saatlik izi haritada çizilir, sizi radyodan duyanlar ve en uzak doğrudan duyuş gösterilir. Site yanıt vermezse cihaz eskisi gibi çalışır.
- Arkadaş uyarısı (5.31): seçtiğiniz en çok 8 çağrı işaretinden biri APRS'te duyulunca ses, uzaklık ve yön; haritada işaretli. Her SSID ya da tek SSID.
- X-ışını patlaması (5.34): INDICES sayfasında GOES X-ışını sınıfı ve son patlama; M5 ve üstünde "gündüz tarafında HF zayıflaması" uyarısı.
- İyonosonda ve NVIS (5.34): yakındaki iyonosondalardan foF2 ve MUF, NVIS için en uygun bant, 160 m–10 m bantlarının kaba durumu.
- Yaklaşma alarmı (5.33): herhangi bir APRS istasyonu ayarladığınız uzaklığın (1-50 km) içine girince ses ve uyarı; yalnızca hareket edenler seçeneği, kendi çağrınız ve nesneler sayılmaz.
- Hava durumu ve yıldırım uyarısı (5.32): ev konumu için şimdiki hava, 24 saat ve 4 gün tahmini (Open-Meteo); HOME ve STATION CLOCK'ta kısa hava yazısı. Tahminde bir saat içinde gök gürültülü fırtına varsa ekranda ve isteğe bağlı sesle "anteni ayırın" uyarısı.
- APRS ağı (5.29): aktarıcı ve geçit istatistikleri (susanlar işaretli), kendi paketinizin yolu, APRS'te bildirilen frekanslar, bültenler, telemetri grafikleri, PHG'den menzil ve haritada kapsama dairesi.
- APRS RF bağlantıları (5.28): APRS paketlerinin yolundan kimin kimi doğrudan radyoyla duyduğu çıkarılır; uzaklığa göre renkli liste ve APRS haritasında çizgiler. VHF açılımı tek bakışta görünür.
- Uydu haritası (5.27): dünya haritasında uydunun yeri, kapsama alanı ve yer izi; bir karşı istasyon lokatörü girilince iki istasyonun uyduyu birlikte gördüğü süre ve ilk ortak geçiş.
- İstasyon yüksekliği (5.26): konumun deniz seviyesinden yüksekliği GPS ortalamasından, GPS yoksa arazi modelinden (Open-Meteo / Copernicus DEM) kendiliğinden bulunur ya da elle girilir; uydu hesaplarında kullanılır.
- Yayılım özeti ve Ay (5.25): bütün yayılım sayfalarını tek ekranda toplayan ALL VIEW; Ay evresi, yönü, doğuş / batışı ve EME yol kaybı (çevrimdışı hesap); SFI, Kp, Bz gibi göstergelerin ne anlama geldiğini anlatan kartlar.
- Renk temaları ve otomatik sayfa döngüsü (5.23): GREEN / AMBER / RED (gece) / AUTO NIGHT (gün batımında kendiliğinden kırmızı); seçilen sayfalar arasında 15–60 saniyede bir dolaşan istasyon ekranı.
- APRS RF çözücü (5.22): telsizin hoparlöründen gelen 1200 baud AFSK sesini mikrofondan çözer; internet olmadan APRS paketlerini listeler ve haritaya ekler. Yalnızca dinler.
- VHF DX (5.21): 6 m ve 2 m'de Sporadik-E / tropo takibi. PSK Reporter'dan bölgenize ait canlı duyumlar (QUIET / ACTIVE / OPEN), Open-Meteo tahmininden tropo göstergesi ve 72 saatlik grafik, APRS'te aktarıcısız uzak duyumlar; bant açılınca sesli uyarı.
- Araçlar: lokatora mesafe ve yön, anten ve RF hesaplayıcı, fonetik alfabe, Q kodları, RST, önekten ülke bulma; **Farnsworth** aralıklı ve **Koch (`L1..L40`)** yöntemli Mors çalıştırıcı, kodlayıcı (hoparlör) ve 450–1650 Hz canlı ton/SNR çubuklu çözücü (mikrofon); DTMF tuş takımı ve çözücü; **10 modlu SSTV** alıcı ve verici (Martin M1/M2, Scottie S1/S2/DX, Robot 36/72, PD 90/120/180; elle RX mod/`FORCE START`/eğiklik ayarı, isteğe bağlı `CW ID` kuyruğu, 24 resimli galeri, web panelinden resim yükleme ve gönderim isteği).
- **Hafızalı keyer** (TOOLS > KEYER): beş CW metni ve beş ses kaydı tek dokunuşla; çıkış hoparlörden, telsiz VOX ile gönderir. Yardımcı karta bağlı telsizde aynı kayıtlar RADIO > KEYER'dan doğrudan telsize gider (5.68). Metinler ve ses dosyaları web panelinden yüklenir.
- DX CLUSTER: telnet DX kümesinden canlı spotlar (10,5 GHz'e kadar), isteğe bağlı RBN skimmer spotları; bant ve mod süzgeci, **WATCH** uyarı listesi (çağrı işareti, önek ve `?IOTA` gibi spot yorumunda geçen sözcük), cihazın kendi defterine göre **yeni ülke / yeni bant** işareti ve **NEW** süzgeci (hesap ve internet sorgusu yok), ülke, bant planı bölümü, tek dokunuşla deftere yazma.
- KIWISDR (5.67): dünyadaki herkese açık KiwiSDR alıcılarından internet üzerinden HF dinleme (AM, LSB, USB, CW); liste uzaklığa göre sıralı ve dinleyen sayısıyla. DX CLUSTER spotu LISTEN ile seçtiğiniz alıcıda açılır.
- POTA spotları: parklardan yayında olanlar; süzgeç, uzaklık, `WATCH` vurgusu ve tek dokunuşla deftere yazma. SOTA sekmesi hazır ama SOTA yönetiminden veri izni gelene kadar kapalıdır (`SOTA (OFF)`, sota.org.uk'a bağlanılmaz).
- Görüşme defteri (LOGBOOK): en çok 500 QSO; anlık atomik kayıt, UTC tarih/saat düzenleme, `FIND` arama, `DUPE` uyarısı, `STATS` istatistikleri ve web panelinden ADIF 3.1.4 dışa aktarım (`D-STAR`, `2190m`/`630m`, POTA/SOTA `SIG`/`SIG_INFO`).
- Acil durum frekansları (EMERGENCY): Sağlık Bakanlığı afet ve sağlık haberleşme frekansları (standart ondalıklı CTCSS tonlarıyla) ve yeni **IARU / INTL** sekmesi (IARU R1 HF CoA, VHF/UHF çağrı, Deniz Kanal 16, Havacılık 121.5 MHz — yalnızca dinleme için başvuru).

**Telsiz (RADIO, yardımcı kartla)**
- Yardımcı karta (ESP32-C6) bağlı el telsiziyle ekrandan konuşma (5.65): bas-konuş (HOLD TO TALK), 16 kanal, mikrofon düzeyi, deneme tonu. Bir gönderim en çok 10 saniyedir; düğme bırakılınca ya da bağlantı kopunca yardımcı kart göndermeyi keser. TYT-5000 ile denendi: bas-konuş, kanal seçimi ve deneme tonu çalışıyor, gönderilen konuşmada parazit var.
- Hafızalı keyer doğrudan telsizden (5.68): RADIO > KEYER'da tek dokunuş, en çok 30 saniye. Kanal listesi (16 kanala ad ve frekans notu) ve ayarlanabilen hoparlör eşiği.
- Telsiz kaydı (5.66): gelen her konuşma tarih, saat, kanal ve süreyle listelenir (son 200 satır); son 10 konuşma hoparlörden yeniden dinlenir, ses cihaz kapanınca silinir.

**Genel**
- Açılışta kutu düzeninde HOME ekranı: beş mod, HAM RADIO, telsiz, istasyon saati, GPS ve ortak ayarlar.
- Kurulum tamamen dokunmatik ekrandan: WiFi ağı ve şifresi, konum, çağrı işareti, birimler, **zaman dilimi / yaz saati (`TIMEZONE`)**, ekran yönü.
- Canlı sistem tanı sayfası (`HOME > SETTINGS`, alttaki `SYS INFO` düğmesi ve `/api/diag`): bellek/DMA, PSRAM, yığın payı, FFat doluluğu, WiFi ve GPS/NMEA durumu.
- WiFi: üç ağ şifreleriyle saklanır, menzildekine kendiliğinden bağlanılır; ağa göre konum ve veri tasarrufu seçenekleri.
- Web paneli: uzun metinleri telefondan ya da bilgisayardan yazmak, ayarları yedeklemek (`schema: 2`), özel röle CSV'si yüklemek, defteri indirmek ve fiziksel **ARM OTA** onayıyla tarayıcıdan yazılım güncellemek (**Web OTA**) için; ekrandaki PIN ile girilir, şifreleri göstermez.
- Ekranın kendiliğinden kapanması, otomatik hoparlör yükselteci (PA) susturma, kart üzerindeki RGB LED ile durum ve mesaj bildirimi.
- Ses ayarları: ses düzeyi, APRS ve MESH için ayrı mesaj tonu, uydu ve acil durum alarmı, dokunma sesi, sessiz saatler.
- GPS: karta bağlanan bir GPS modülünden konum, lokatör ve saat (J5 bağlantısı, IO19). Konum ayarı GPS'i kendiliğinden izleyebilir, WiFi yokken saat GPS'ten kurulur, gökyüzü haritası (uydular ve sinyal güçleri), deftere görüşme anındaki konum.
- Ayarlar cihazın belleğinde saklanır; HOME > SETTINGS > FACTORY RESET hepsini siler.

## Donanım

| Parça | Durum |
|---|---|
| ESP32-S3-LCD-EV-Board, ana kart v1.4 ya da v1.5 | Gerekli |
| SUB2 ekran kartı (480×480, FT5x06 dokunmatik) | Bütün özellikler |
| SUB3 ekran kartı (800×480, GT1151 dokunmatik) | GT1151 dokunmatik ve tam menü/mod desteği (5.20, 14 MHz PCLK); yalnızca derlendi, kartta hiç denenmedi |
| Hoparlör (kartın hoparlör çıkışına) | İsteğe bağlı; DMR sesi, uyarı ve mesaj sesleri, Mors ve DTMF için |
| GPS modülü (NEO-6M / NEO-7M / NEO-M8N) | İsteğe bağlı; J5 bağlantısı, modülün TX ucu IO19'a |

Kart sürümü ve ekran türü açılışta kendiliğinden algılanır.

## Kurulum

### 1. Arduino IDE

- **ESP32 kart paketi** (Espressif). 4.0.0 ile derlendi; `sketch.yaml` / CI 3.3.13 kullanır.
- **Kütüphaneler** (Library Manager'dan):
  - LovyanGFX (lovyan03, `1.3.1`)
  - ArduinoJson (Benoit Blanchon, `7.4.3`)

### 2. Dosya düzeni

Arduino, dosyanın kendi adını taşıyan bir klasörde durmasını ister:

```
EVBoard_AirRadar/
├── EVBoard_AirRadar.ino
├── 40_uydu_ekran.ino     (satellite screens: pass list, pass page, live view, alarms)
├── 42_uydu_harita.ino    (satellite map: footprint, ground track, common window with another station)
├── 48_konum.ino          (LOCATION page and station altitude: GPS / terrain model / manual)
├── 50_gps.ino            (GPS page, sky map, NMEA reader)
├── 55_mors_dtmf.ino      (Morse trainer and decoder, DTMF keypad and decoder)
├── 56_keyer.ino          (memory keyer: five CW texts and five voice recordings through the speaker output; HAM RADIO > TOOLS > KEYER)
├── 58_yardimci_kart.ino  (link to the helper board (ESP32-C6): handshake, pulse, C6 log; SETTINGS > C6 BOARD)
├── 58_yardimci_ses.ino   (audio over the link: LINK AUDIO TEST page; SETTINGS > C6 BOARD > TEST)
├── 58_yardimci_telsiz.ino (radio on the helper board: channel list, push to talk, speaker threshold, keyer; HOME > RADIO)
├── 58_yardimci_telsiz_kayit.ino (recording and log of what the radio receives; HOME > RADIO > LOG)
├── 59_hesaplar.ino       (SETTINGS > ACCOUNTS: every login on one page, each row opens its own page)
├── 57_aprs_rf.ino        (APRS RF decoder: 1200 baud AFSK / AX.25 from the microphone)
├── 60_sstv.ino           (SSTV module: receiver, gallery, transmit, screens)
├── 61_deprem.ino         (recent earthquakes from AFAD and the earthquake alert, HAM RADIO > EMERGENCY > QUAKES)
├── 62_gunun_bilgisi.ino  (tip-of-the-hour strip and the ISS on the STATION CLOCK map)
├── 63_yarismalar.ino     (contest calendar from the WA7BNM RSS feed, Turkish nets from Code/cevrimler.csv, Turkish shortwave broadcasts from Code/yayinlar.csv; HAM RADIO > ON AIR)
├── 64_gzip.ino           (opens gzip answers: inflate with CRC-32 check; SondeHub's predictions always come compressed)
├── 65_qr.ino             (small QR code generator: version 3-L, up to 53 characters)
├── 66_planor_balon.ino   (gliders from the Open Glider Network and balloons from SondeHub and APRS on the aircraft radar)
├── 67_balon_takip.ino    (following one balloon live: SondeHub MQTT over WebSocket, flight record, wind profile, landing estimate, SondeHub's own prediction, air profile and ducting hint, status line, radar track, graph, alerts, map QR)
├── 68_acilimlar.ino      (VHF / UHF OPENINGS pages: paged list and opening details)
├── 69_dx_yeni_ulke.ino   (DX CLUSTER: new country / new band marks from the device's own logbook)
├── 70_vhfdx.ino          (VHF DX module: PSK Reporter MQTT, tropo index, APRS direct)
├── 71_iyonosonda.ino     (ionosonde / NVIS page: foF2, MUF, NVIS band)
├── 72_rf_baglanti.ino    (APRS RF links: who hears whom directly, list and map layer)
├── 73_aprs_ag.ino        (APRS network: digipeaters, my packets, frequencies, bulletins, telemetry, PHG)
├── 74_arkadas.ino        (friend alert: a sound when a chosen call sign is heard on APRS)
├── 76_hava.ino           (weather forecast and storm alert, Open-Meteo)
├── 77_yakinlik.ino       (APRS proximity alert)
├── 75_tema_dongu.ino     (colour themes and auto page cycle)
├── 78_kutu_menuler.ino   (tile menus: PROPAGATION, DX & LOG, SETTINGS, mode menus)
├── 79_yayilim_ozet.ino   (propagation ALL VIEW, Moon / EME, index cards)
├── 80_web.ino            (web panel and web OTA)
├── 81_site.ino           (optional data from the project site: map fill, station trail, who heard me)
├── 85_kiwisdr.ino       (HF listening through public KiwiSDR receivers: receiver list, connection, sound)
└── src/
    ├── ambe/              (DMR voice decoder, mbelib-neo, GPL-2.0-or-later)
    ├── audio_dsp.h        (11-tap FIR upsampler & DMR replay buffer)
    ├── ham_extras.h       (HF band matrix, FSPL, Koch/Farnsworth, prefix/watchlist)
    ├── mesh_crypto.h      (Meshtastic AES-128/256-CTR PSK)
    ├── storage_atomic.h   (atomic .tmp + rename & CRC32 helpers)
    ├── link_proto.h       (S3 - C6 link protocol: COBS frames, CRC16, TLV fields, SHA-256; identical copy in HamDeckC6/src/)
    ├── link_audio.h       (audio over the link: test tone and stream meter; identical copy in HamDeckC6/src/)
    └── c6_fw.h            (the C6 firmware embedded in this firmware; generated by scripts/c6_embed.py)
```

`src/` klasörünün tamamını ve klasördeki öteki `.ino` dosyalarını sketch ile birlikte kopyalayın; Arduino IDE onları kendiliğinden derler.

### 3. Tools menüsü

| Ayar | Değer |
|---|---|
| Board | ESP32S3 Dev Module |
| PSRAM | OPI PSRAM |
| Flash Mode | QIO 80MHz |
| Flash Size | 16MB (128Mb) |
| Partition Scheme | 16M Flash (3MB APP/9.9MB FATFS) |
| USB CDC On Boot | Disabled |

Board olarak "ESP32 Dev Module" seçilirse derleme `Bus_RGB` hatasıyla durur; S3 olanı seçin. Harita karoları, defter ve SSTV galerisi FATFS bölümünde saklandığı için bölüm şeması önemlidir.

### 4. Tekrarlanabilir derleme ve doğrulama (CLI / PlatformIO / CI)

- **Arduino CLI (`sketch.yaml`):** sabitlenmiş çekirdek (`esp32:esp32 3.3.13`) ve kütüphane sürümleriyle derlemek için:
  ```bash
  cp sketch.yaml EVBoard_AirRadar/sketch.yaml
  arduino-cli compile --profile sub2 EVBoard_AirRadar   # ya da --profile sub3
  ```
- **PlatformIO (`platformio.ini`):** `pioarduino/platform-espressif32` (Arduino-ESP32 `3.3.13` / ESP-IDF `5.5`) kullanır:
  ```bash
  pio run -e sub2   # ya da -e sub3
  ```
- **GitHub Actions CI (`.github/workflows/build.yml`):** her push/PR'da `sub2` ve `sub3` profillerini derler ve `Code/repeaters.csv` doğrulamasını çalıştırır. Yeni bir sürüm `main`e gelince derlenmiş dosyaları [Releases](https://github.com/sserkantan/HamDeck-ESP32/releases) sayfasına koyar.
- **İç RAM bütçesi (`scripts/check_ram_budget.py`):** otomatik derleme, sabit değişkenlerin toplamını (`Global variables use`) `scripts/bellek_butcesi.txt` içindeki sınırla karşılaştırır; aşılırsa derleme başarısız olur. Büyük tablolar PSRAM'de tutulur (sürüm 5.52).
- **Röle listesi doğrulama (`scripts/validate_repeaters.py`):**
  ```bash
  python3 scripts/validate_repeaters.py
  ```

### 5. Yükleme

Kartı UART portundan bağlayıp yükleyin (ilk kurulumdan sonra sonraki güncellemeleri `HOME > SETTINGS > WIFI > WEB` içindeki **ARM OTA** üzerinden tarayıcıyla da yükleyebilirsiniz). İlk açılışta ekranda WiFi ağ listesi çıkar; ağınızı seçip şifreyi ekran klavyesinden girin.

## Kullanım

| İşlem | Nasıl |
|---|---|
| Mod seçme | Açılıştaki HOME ekranından |
| Mod değiştirme | MENU > HOME, sonra öbür mod |
| Ortak ayarlar (WiFi, konum, çağrı işareti, birimler, ekran yönü) | HOME > SETTINGS |
| Modun kendi ayarları | MENU > ... SETTINGS |
| Modun ana ekranına dönme | BOOT tuşuna kısa basış |
| Dokunmatik testi | BOOT tuşunu 1,5 saniye basılı tutma |

**Radar:** uçağa dokunmak ayrıntıyı, boş yere dokunmak listeyi açar. Menzil, etiket süresi, izler ve hareket ayarları MENU > RADAR SETTINGS'tedir; meydan hava raporu MENU > AIRPORT WEATHER'dadır.

**APRS:** HOME > SETTINGS > CALLSIGN ile çağrı işaretinizi girin; cihaz APRS-IS'e bağlanır. İstasyonlar yayın yaptıkça belirir, yani harita başta boştur. `-` ve `+` yakınlığı değiştirir. Sağ alttaki LIST istasyon listesini, zarf simgesi mesajları açar. Konum bildirme MENU > APRS SETTINGS > BEACON altındadır.

**DMR:** GROUPS ile izlenecek grupları seçin: 286 ile başlayanlar (Türkiye) ve beş grup numarası. Sesli dinlemek için GROUPS > ACCOUNT'a DMR numaranızı ve BrandMeister hotspot şifrenizi girip LISTEN'e basın.

**Uydular:** listede bir satıra dokunmak o uydunun sayfasını, oradaki bir geçişe dokunmak geçiş sayfasını açar. Sarı yazılan geçişler yüksek (40° üstü) geçişlerdir. Geçiş sayfasındaki ALARM o geçiş için sesli uyarı kurar. İzlenecek uydular, gösterilecek en alçak geçiş ve uyarı süresi MENU > SATELLITE SETTINGS'tedir.

## Veri kaynakları

Bu proje aşağıdaki servislerin verisini kullanır. Her birinin kendi kullanım koşulları vardır; cihazı kullanırken onlara uymak sizin sorumluluğunuzdadır.

| Kaynak | Ne için | Not |
|---|---|---|
| [adsb.fi](https://adsb.fi) | Uçak konumları | Kişisel, ticari olmayan kullanım; kaynak belirtmek zorunlu |
| [adsb.lol](https://adsb.lol) | Uçak konumları | |
| [adsbdb.com](https://www.adsbdb.com) | Güzergâh ve uçak tipi | Gönüllülerin derlediği veritabanı; her zaman doğru değildir |
| [OpenStreetMap](https://www.openstreetmap.org/copyright) | Harita karoları | © OpenStreetMap katkıcıları. Karolar bir kez indirilip cihazda saklanır |
| [Open Glider Network](https://www.glidernet.org) | Planör, yamaç paraşütü ve hafif hava araçlarının konumu (yalnızca OGN açıkken ve RADAR modunda; alan en çok 150 km) | ODbL. Cihaz veritabanındaki gizlilik seçimlerine uyulur; veri saklanmaz ve aktarılmaz |
| OGN cihaz veritabanı (ddb.glidernet.org) | Görülen cihazların gizlilik seçimi ve tescili (yalnızca görülen kimlikler; en sık 20 saniyede bir, en çok 12 kimlik; her cihaz bir kez) | OGN ile aynı kurallar |
| [SondeHub](https://sondehub.org) | Yakındaki meteoroloji radyosondaları ve amatör balonlar; TRACK açıkken izlenen tek balonun canlı akışı | CC BY-SA 2.0. Düzenli sorgu istenmiyor: liste yalnızca UPDATE'e basınca, en çok 10 dakikada bir; canlı izleme önerdikleri WebSocket / MQTT akışından, tek konuya abonelikle. İniş tahmini (`/predictions`) yalnızca kullanıcı isteyince: TRACK'e basınca bir kez ve sayfada tahmin alanına dokununca, aynı balon için en çok 5 dakikada bir; kendiliğinden sorulmaz. Uçuş geçmişi istenmez |
| APRS-IS | APRS istasyonları ve mesajlar; VHF / UHF açılışlarında adı geçen istasyonların konum işareti (süzgece en çok 20 çağrı işareti eklenir); gelen paketlerdeki balonlar GLIDERS listesine de alınır (bunun için bağlantı ya da süzgeç eklenmez) | Lisanslı amatörler içindir |
| Projenin sitesi (hamdeck.serkantan.com.tr) | SITE DATA açıkken: çevredeki APRS istasyonları, bir istasyonun izi, sizi duyanlar (site APRS-IS'i salt okunur dinler) | **Varsayılan kapalı.** Giden: iki ondalığa yuvarlanmış konum ve yarıçap; TRAIL'de istasyonun adı; MY PACKETS'te çağrı işaretiniz. Harita APRS'e girişte bir kez (alan büyürse ya da 10 dakikadan uzun aradan sonra yeniden), duyanlar en çok 5 dakikada bir; hata alırsa 1, 5, 30 dakika bekler |
| BrandMeister | DMR etkinliği ve ses (Open Terminal) | Belgelenmemiş bir arayüz; değişirse bu mod çalışmaz |
| [CelesTrak](https://celestrak.org) | Uydu yörünge verisi | Aynı veri sık sık istenmemeli; cihaz 12 saatte bir ister, hata alırsa 6 saat bekler |
| [TA3UFS bant planı](https://github.com/firatsoygul/TurkiyeAmatorRadyoBandiPlani) | Türkiye VHF/UHF bant planı | v2024.02.28, GPLv3; yalnızca frekans bilgisi koda yazıldı. Bağlayıcı olan yürürlükteki mevzuattır |
| [IARU Bölge 1](https://www.iaru-r1.org) | HF (2020) ve 50 MHz (VHF Handbook v10.03) bant planı | Yalnızca frekans bilgisi koda yazıldı. Tavsiyedir; BTK tahsisleri bağlayıcıdır |
| [Open-Meteo](https://open-meteo.com) | Röleye görüş hattı ve istasyon yüksekliği için arazi yüksekliği (Copernicus DEM GLO-90); VHF DX tropo göstergesi için basınç seviyesi tahmini; WEATHER sayfası, HOME / saat hava satırı ve yıldırım uyarısı için hava tahmini | Ticari olmayan kullanım ücretsiz, CC BY 4.0 (sayfada "Open-Meteo.com" yazar); profil başına tek istek, yükseklik için konum başına tek istek, tropo için 3 saatte bir, hava tahmini için yalnızca WEATHER / HOME / saat açıkken ya da uyarı açıkken 30 dakikada bir |
| [PSK Reporter](https://pskreporter.info) (Philip Gladstone N1DQ), [MQTT akışı](https://mqtt.pskreporter.info) Tom Fanning M0LTE | VHF DX: 6 m ve 2 m duyum raporları | Yalnızca kendi lokatör karesi ve 8 komşusu, tek bağlantı; koparsa 2 dakikaya kadar artan aralıkla yeniden dener |
| [DXMAPS DX cluster](https://dxmaps.com/dxcluster.html) | DX CLUSTER spotları, RBN skimmer spotları | Telnet, kayıtsız okuma; cihaz spot göndermez. Başka bir küme seçilebilir |
| [rx.linkfanel.net](http://rx.linkfanel.net) (Pierre Ynard) ve [KiwiSDR](http://kiwisdr.com) alıcıları | HF dinleme: alıcı listesi ve ses (yalnızca KIWISDR sayfası açıkken) | Liste: sayfa açılınca 24 saatten eskiyse, elle en çok saatte bir. Ses: aynı anda tek alıcı, sayfadan çıkınca ya da 30 dakika dokunulmayınca kapanır. `*.proxy.kiwisdr.com` alıcılarına bağlanılmaz; sahibinin uygulamalara koyduğu sınıra uyulur |
| [Natural Earth](https://www.naturalearthdata.com) | Dünya haritasının kara sınırları, Türkiye il sınırları | Kamu malı |
| [NOAA SWPC](https://www.swpc.noaa.gov) | Güneş akısı, Kp, güneş rüzgârı; GOES X-ışını sınıfı ve son patlama (`xray-flares-latest.json`) | Kamuya açık veri; dosya biçimi Mart 2026'da değişti, cihaz iki biçimi de okur; X-ışını dosyası ötekilerle birlikte, sayfa açıkken 30 dakikada bir |
| [WA7BNM Contest Calendar](https://www.contestcalendar.com) RSS akışı | CONTESTS sayfası için yarışma adları ve saatleri | Koşul otomatik erişimi, saydığı kullanımlar dışında yazılı izne bağlıyor; RSS için saydığı kullanım kulüp ve kâr amacı gütmeyen siteler (etiket ve bağlantıyla). Cihaz kullanımı açıkça yer almıyor: **proje sahibinin kararıyla açık**, izin istenmesi öneriliyor. Tek dosya, yalnızca sayfa açıkken ve liste 12 saatten eskiyse; elle en çok saatte bir. `CONTEST_RSS_ALLOWED 0` ile kapatılır |
| [TA73](https://ta73.com.tr/telsiz-cevrimleri) çevrim rehberi | NETS görünümü için Türkiye telsiz çevrimleri | Cihaz bu siteye gitmez: liste 2026-12-15'te elle derlenip depodaki `Code/cevrimler.csv` dosyasına yazıldı (site içeriğini kamuya açık kaynaklardan derlediğini ve ücretsiz sunduğunu yazıyor; yeniden kullanım koşulu yayımlamıyor). Cihaz dosyayı projenin kendi deposundan, yalnızca NETS açıkken ve 24 saatte bir indirir |
| [AFAD](https://deprem.afad.gov.tr) deprem veri servisi | QUAKES sayfası ve deprem uyarısı için son 24 saatin M3+ depremleri | Resmî, anahtarsız servis; AFAD ticari kullanım için kendisine başvurulmasını istiyor (proje ticari değil). ALERT açıkken arka planda 5 dakikada bir (veri tasarrufunda 15), kapalıyken yalnızca sayfa açıkken; elle dakikada en çok bir; DMR modunda istenmez |
| [TRT](https://radyo.trt.net.tr/frekanslar) Türkiye'nin Sesi Radyosu frekans tablosu | SWL görünümü için kısa dalgadaki Türkçe yayınlar | Cihaz TRT'ye gitmez: tablo elle derlenip depodaki `Code/yayinlar.csv` dosyasına yazıldı (dönem 25.10.2026 - 28.03.2027; her dönem başında güncellenir). Cihaz dosyayı projenin kendi deposundan, yalnızca SWL açıkken ve 24 saatte bir indirir |
| [GIRO](https://giro.uml.edu) iyonosondaları, [prop.kc2g.com](https://prop.kc2g.com) üzerinden | IONOSONDE sayfası için foF2, MUF(3000), hmF2 | GIRO verisi CC BY-NC-SA 4.0: eğitim ve ticari olmayan kullanım, kaynak gösterme (sayfada yazar). KC2G dosya için ayrıca koşul yayımlamıyor; proje ticari olmadığı için açık. Tek dosya, yalnızca sayfa açıkken 30 dakikada bir. Ticari kullanımda `KC2G_API_ALLOWED 0` ile kapatılır |
| Röle listesi (`Code/repeaters.csv`) | Türkiye röleleri | Telsizcilik.com, TA73, Amatör Telsizcilik, AKRAD ve TRAC sayfalarından derlendi; `scripts/validate_repeaters.py` ile doğrulanır (637 kayıt), sahada doğrulanmadı |
| [AMSAT](https://www.amsat.org/fm-satellite-frequency-summary/) | Uydu frekansları | Koda elle yazıldı (Kasım 2026); frekanslar ve çalışma düzenleri değişebilir |
| [POTA](https://pota.app) | Parklardan yayındaki istasyonlar | 3 dakikada bir (veri tasarrufunda 10 dakikada bir), yalnızca sayfa açıkken |
| [SOTA](https://www.sota.org.uk) | Zirvelerden yayındaki istasyonlar (`api2.sota.org.uk`) | **Kapalı:** SOTA izni gelene kadar hiç bağlanılmaz (`SOTA_API_ALLOWED 0`) |
| [APRS-Agent](https://aprsagent.com) (TA3HX) | VHF/UHF yayılım açılışları | TA3HX'in izniyle; 30 dakikada bir |
| [NOAA Aviation Weather Center](https://aviationweather.gov) | METAR / TAF | Kamuya açık veri; sayfa açıkken 10 dakikada bir. Uçuş planlaması için değildir |
| Sağlık Bakanlığı frekans tablosu | Acil durum frekansları sayfası | Standart ondalıklı CTCSS tonlarıyla; yalnızca dinleme için başvuru |

## Güvenlik ve gizlilik

- **Yalnızca kendi çağrı işaretinizi kullanın.** APRS-IS giriş kodu çağrı işaretinden hesaplanır; cihaz yazılan her çağrı işaretiyle gönderim yapabilir. Sorumluluk çağrı işaretinin sahibindedir.
- **Konum bildirme herkese açıktır ve arşivlenir.** Varsayılan olarak kapalıdır; açıldığında konum 1–2 km belirsizlikle gönderilir.
- **Şifreler cihazda şifrelenmeden saklanır** (WiFi şifresi ve girildiyse BrandMeister hotspot / MQTT şifresi).
- **Şifreli bağlantılarda sunucu sertifikası doğrulanmaz.**
- **Web OTA ve web paneli:** panel `Host`/`Origin` CSRF denetimi ve 6 haneli tek kullanımlık PIN ile korunur; Web OTA yazılım yüklemesi, cihaz ekranında fiziksel **ARM OTA** düğmesine basılmadan kabul edilmez (120 sn sonra kendiliğinden kapanır).
- **SSTV gönderirken yayın sizin sorumluluğunuzdadır.** Kart sesi çalar, telsiz VOX ile ya da sizin PTT'nizle yayına girer. Kimlik için `ID ON` ve isteğe bağlı `CW ID ON` kullanın; geri sayım ve gönderim sırasında arka plan uyarıları kilitlenir. Web panelinden bırakılan gönderim isteği kendiliğinden başlamaz; cihazda START ile onaylanır.

## Bilinen sınırlar

- **Kapsama gönüllü alıcılara bağlıdır.** Ticari servislerde görünen bir uçak ya da istasyon burada görünmeyebilir (yerel `dump1090`/`readsb` alıcısı ekleyebilirsiniz).
- **Güzergâh bilgisi yanlış olabilir.** Uçağın konumu ve yönüyle bağdaşmayan kayıtlar gösterilmez, ama akla yatkın görünen yanlış bir kayıt yine çıkabilir.
- **DMR sesi yazılımla çözülür.** LISTEN, BrandMeister'dan gelen AMBE+2 sesini cihazda açık kaynaklı bir çözücüyle (OpenDMR / `mbelib-neo`, Golay C0+C1 hata gizleme + 11-tap FIR yükseltme) çalar; ses telsize göre biraz daha metaliktir. Cihaz DMR'da yalnızca dinler; konuşmak için ek donanım gerekir (Yapılması planlananlar).
- **APRS istasyon listesi cihaz kapanınca silinir.** APRS mesajları (son 35) ve kurulan uydu uyarıları (en çok 6) NVS'te; MESH mesajları (son 40) ve düğümleri (80), görüşme defteri (500 QSO), hava istasyonu grafikleri (son 24 saat) ve 24 resimli SSTV galerisi FFat bölümünde atomik (`.tmp` + `rename`) olarak saklanır.
- **Cihaz bir uydunun o an açık olup olmadığını bilmez;** yalnızca gökyüzündeki yerini ve güneş/gölge durumunu hesaplar. Bazı uydular programla ya da yalnızca güneş ışığında çalışır.
- **Yerleşik uydu listesi sekiz uydudur** (frekansları koda yazılıdır); ayrıca 2 özel NORAD `CATNR` yuvası eklenebilir.
- **Mesaj metni** en çok 64 karakter ve yalnızca ASCII'dir.
- **DMR modu sürekli veri çeker** (yaklaşık saatte 25 MB).
- **SSTV gönderirken kart PTT'ye basamaz:** telsizin VOX'u ya da elle PTT gerekir. Kart D sınıfı BTL hoparlör yükselteci kullandığından `CABLE` bağlantısında ses izolasyon trafosu ve zayıflatıcı kullanın.
- **Harita belleği, görüşme defteri, MESH kayıtları, hava geçmişi ve 24 resimli SSTV galerisi FFat bölümünü paylaşır** (APRS mesajları NVS'tedir). CLEAR MAP CACHE 5.18.1'den beri yalnızca harita karolarını siler; bölüm açılamazsa hiçbir şey silinmez (5.19.1). Bölümü yalnızca FACTORY RESET biçimlendirir. Önemli kayıtları web panelinden yedekleyin.

## Nasıl sınandı

Kod, donanımı ve ağ servislerini taklit eden bir bilgisayar simülasyonunda çalıştırıldı ([`sim/`](sim/README.md) klasörü; GitHub Actions her gönderimde çalıştırır): 5.68.0'da 2517 denetimin tamamı geçti (dokunmatik akışlar, kayıt dosyaları ve elektrik kesintisinden kurtarma, CW / DTMF / SSTV çözücüleri, AMBE+2 çözücünün bilgisayardaki referans çözümle karşılaştırılması, web paneli). 5.30.0'a kadar ESP32-S3 araç zinciriyle (kart paketi 4.0.0, Arduino IDE'nin otomatik prototip kuralıyla) yerelde de hatasız derlendi; 5.31.0'dan bu yana derlemeyi yalnızca GitHub Actions yapar. 5.31 arkadaş uyarısı, 5.32 hava durumu, 5.33 yaklaşma alarmı, 5.34 X-ışını / iyonosonda ve 5.35 DX CLUSTER ekleri (yeni ülke işareti, yorum sözcüğü) 2026-12-14'te kartta denendi ve çalıştığı görüldü. **5.35.1 ALL VIEW düzeltmesi, 5.36 açılış listesi / ayrıntı sayfası, 5.37–5.38 açılışlardaki istasyon yerleri (APRS-IS süzgeci) ve 5.39–5.40 planörler / balonlar / balon izleme (OGN, SondeHub; gerçek sunucularla denenmedi) yalnızca simülasyonda sınandı; APRS RF çözücü gerçek telsiz sesiyle henüz denenemedi.** APRS paket çözücü `aprslib`, uydu yörünge hesabı `sgp4` ve `skyfield` ile karşılaştırıldı; röle listesi `scripts/validate_repeaters.py` ile denetlendi. 5.19.1'e kadarki özellikler ESP32-S3 EV Board v1.5 kartta doğrulandı. 5.22.0 sürümü SUB2 (480×480) kartta denendi (2026-12-09): eski kayıtların açılması, bölünen modüller, VHF DX, APRS RF çözücü ve 5.20.1 düzeltmeleri. **5.23 tema ve sayfa döngüsü ile 5.24 kutulu menüler ve 5.25 yayılım özeti / Ay sayfası yalnızca simülasyonda sınandı. SUB3 (800×480) dokunmatik desteği yalnızca derlendi; hiçbir kartta denenmedi.** GitHub Actions her gönderimde kodu `arduino-cli` ile SUB2 ve SUB3 için derler.

## Yapılması planlananlar

Yazılım tarafı önce bitirilecek, ek donanım en sona bırakıldı. Sıra değişebilir; burada yazanlar söz değil, niyettir.

**Yazılım**
- Röle listesinin tamamlanması (TRAC tablosunun kalan kayıtları) ve işaretli kayıtların elden geçirilmesi.
- Uydu geçiş hesabının hızlandırılması.
- **DMR iyileştirmeleri** (BrandMeister Last Heard akışı üzerine; fikirler bm_monitor, VoxDMR, BrandMeister Dashboard ve DMRHub'dan, kod alınmadan):
  - Takip edilen istasyonlar: listedeki çağrı işareti ya da DMR ID herhangi bir grupta konuşunca sesli uyarı; dokununca o grubu dinleme.
  - Size özel çağrı uyarısı: hedefi kendi DMR ID'niz olan çağrılar.
  - Etkin gruplar panosu: izlenen ve 286'lı grupların kutucukları; şu an konuşan, son etkinlik; dokununca dinleme.
  - Konuşma kaydının saklanması, web panelinden CSV olarak indirilmesi; günün en çok konuşanları ve grupları.
  - Talker Alias: akışta varsa, konuşanın telsizinden gelen adın gösterilmesi.
- **Kurulum ve bakım:**
  - Tarayıcıdan tek tıkla kurulum sayfası (USB ile, Arduino IDE gerekmeden); kullanıcının kayıtlarını silmeden. Örnek: microHAMCLOCK (esp-web-tools ile kurulum, ardından aynı sayfada Web Serial üzerinden Wi-Fi, çağrı işareti ve lokatör ayarı); Micro Radar APRS (rodrigoux; dört parçalı manifest, NVS'ye dokunmaz, "Erase device" kapalı kalır).
  - BOOT tuşuyla ekran görüntüsü alıp web panelinden indirme.
  - Deneysel: flaşa yazarken ve yoğun ağ trafiğinde ekran kaymasını azaltmak için ekran sürücüsünde ara tampon (derleme bayrağıyla, varsayılanı kapalı). Örnek: YT3CT AmateurRadioClock (ESP32-S3, 1024×600 RGB ekran, ESP-IDF): 10 satırlık ara tampon; programın PSRAM'dan çalıştırılması kapalı; TLS tamponları PSRAM'da (iç bellek WiFi, ekran DMA'sı ve arayüz arasında parçalandığı için).
- **Kod düzeni:** ana dosyanın modüllere ayrılmasının sürdürülmesi (LOGBOOK, DX CLUSTER, HAM araçları, METAR; sonra röleler, yayılım, uydu hesap çekirdeği, MESH, APRS, DMR, WiFi).
- **Web paneli:** defterde QSO düzeltme ve silme, ADIF içe aktarma.
- **Ekranda QR kod:** ilk kurulumda cihazın Wi-Fi ağına katılmak için ve WEB sayfasında panelin adresi için telefonla okutulacak QR kod (ricmoo/QRCode, MIT, ya da ESP-IDF'nin `qrcode` bileşeni). Fikir: HamClock-CYD (abruster).
- **Yardımcı kart (ESP32-C6), sürüyor:** bağlantının ilk aşaması 5.53'te geldi (üç tel, tanışma, nabız; C6 için temel yazılım `HamDeckC6/` klasöründe; SETTINGS > C6 BOARD). 5.54'te C6'nın bu kart üzerinden güncellenmesi eklendi (C6 yazılımı bu yazılımın içine gömülür, SHA-256 doğrulaması, geri dönüş). 5.55'te GPS alıcısı C6'ya taşındı (C6 IO10; cümleler bağlantıdan akar). 5.57 – 5.59'da bağlantıdan ses geldi (16 kHz, kartta kayıpsız). 5.65'te el telsiziyle konuşma, 5.66'da gelen konuşmaların kaydı, 5.68'de keyer'in doğrudan telsizden gönderilmesi eklendi (HOME > RADIO). Sırada: gönderilen seste paraziti giderme (yeni devre kartıyla), kurtarma hatları (EN / BOOT). Tasarımın tamamı: modüller (telsiz, GPS, sensörler, ölçüm) bir ESP32-C6'ya bağlanacak; C6 hesaplar, bu kart gösterir. Aralarında tek UART üzerinde ikili çerçeve protokolü (COBS + CRC16, etiketli alanlar), C6'da kendi güvenlik kuralları (S3 susarsa göndermeyi keser) ve C6'nın bu kart üzerinden programlanması. Kutu kapalıyken dışarıya yalnızca bu kartın USB'si açık olacak. Tasarım taslağı: [docs/BAGLANTI_PROTOKOLU.md](docs/BAGLANTI_PROTOKOLU.md).
- **Telsiz kaydının devamı (konuşuldu, 2026-12-23):** kayıtları yazıya dönüştürme (site üzerinden konuşma tanıma servisi; ücretli, varsayılan kapalı), başka sayfadayken arka planda dinleme ve kayıt, kayıtları web panelinden dinleme / indirme, telsiz sesinden SSTV alma.
- **SI4732 alıcı modülü ile internetsiz HF / FM dinleme:** LW, MW, SW ve FM; SSB yama ile. Yönetim I2C'den, ses analog. Çıplak çip yerine kristali üstünde hazır modül. Kütüphane adayı PU2CLR SI4735; lisansı eklemeden önce okunacak.
- **Havadan meteoroloji sondası çözme:** RS41 ve benzerleri, 400-406 MHz. RTL-SDR işine bağlı; şu an sondalar yalnızca SondeHub üzerinden gösteriliyor.
- **ESP32-HAM-CLOCK 1.3'ten fikirler:** gece kendiliğinden kısılan ekran; HamAlert (hesap ister: eklenirse ACCOUNTS sayfasına satır gelir).
- **Radyodan APRS (gönderme dahil):** AFSK gönderici (çözücü var, gönderici yok), aktarıcı ve iGate işlevi (SSID / paket türü süzgeçleri, birden çok işaret, internet yokken kendiliğinden aktarıcı), harici KISS TNC desteği ve el / araç telsizi için ses + PTT arayüzü. Kaynak notları: [docs/BAGLANTI_PROTOKOLU.md](docs/BAGLANTI_PROTOKOLU.md) bölüm 12 (Esp32AprsAIO, BravoDIGI, klasik arayüz şeması, HAM Operator Toolbox, ESP32APRS Audio / vp-digi, PA2RDK APRS Transceiver).
- **Ağ üzerinden KISS TNC:** HamDeck'in AFSK modemi (SA868 ya da harici telsizle) Wi-Fi'dan TCP KISS TNC olarak sunulur ve mDNS ile duyurulur (telefon uygulamaları kendiliğinden bulur; CA2RXU iGate böyle yapıyor); APRSdroid, Xastir, YAAC gibi programlar HamDeck'i modem olarak kullanır. Gönderme yine HamDeck'in güvenlik kurallarından geçer. Fikir: esp32-tnc (W0SIG).
- **AFSK çözücüyü ölçme:** bilinen bir sınama kaydıyla kaç paket çözdüğümüzü saymak (kaydın koşullarına bakıldıktan sonra).
- **APRS cihaz türü tanıma:** istasyon sayfasında paketi gönderen yazılım / cihaz (hedef adresinden, ör. `APBK20` = BravoDIGI). Kodda henüz böyle bir tablo yok; kendi yazacağımız kısa bir liste mi, yoksa aprs-deviceid veritabanı mı (lisansı GPLv3 ile uyumlu mu bakılacak) kararı gerekiyor.
- **Yakındaki FT8 / FT4:** PSK Reporter sorgu servisinden, kendi lokatör karenizdeki alıcıların HF'te duyduğu istasyonlar ve bantlar (en sık 5 dakikada bir sorgu). Fikir: cyd-dashboard.
- **Resmî hava uyarıları:** bulunduğunuz il için Meteoroloji (MGM) ya da MeteoAlarm uyarıları (sarı / turuncu / kırmızı); yıldırım uyarısıyla aynı yerde gösterilir. Kaynak ve kullanım koşulu doğrulanacak. Fikir: HamDash, DX Live Panel (YO2CR).
- **Ev hava istasyonu:** evdeki Wi-Fi hava istasyonunun (Ecowitt / Wunderground "özel sunucu" biçimi; Sainlogic, Froggit, Misol gibi WS View Plus modelleri) gönderdiği ölçümleri karta almak; sıcaklık, basınç, nem, rüzgâr, yağış ekranda ve APRS hava durumu paketi olarak yayında. Ek sensör takmadan. Fikir: MeteoFrame (YO2CR).
- **Beni kim duyuyor (HF):** PSK Reporter MQTT akışında kendi çağrı işaretiniz (`/P`, `/M` dahil) için gelen duyum raporları; liste (bant, SNR, uzaklık) ve gece-gündüz haritasında noktalar. MQTT bağlantısı VHF DX için zaten var. Fikir: microHAMCLOCK.
- **HF dinleme (KiwiSDR), kalanlar:** dinleme 5.67.0'da geldi. Sırada: gerçek alıcılarla kart denemesi, POTA spotundan dinleme, spotu duyabilecek alıcıyı kendiliğinden önerme, şelale (waterfall), kullanıcının kendi eklediği alıcı, mevcut CW çözücüyle mors okuma; sonra FT8 çözme (ft8_lib, MIT). Fikir: Esp32-KiwiSDR-client (Edunts5962, MIT), ESP32_KiwiSDR (radiolab81), ESPica32 (rbnpou); kod alınmadı.
- **İnternet radyosu (RADYO sayfası):** istasyon listesi, çal / durdur, ses düzeyi, çalan parçanın adı. Fikir: yoRadio (e2002, GPL-3.0); kodu alınmaz (eski I2S sürücüsü yenisiyle çakışır, içindeki Helix MP3 / AAC çözücülerin lisansı GPL ile bağdaşmıyor). Çözücü adayı minimp3 (CC0): ilk sürüm yalnızca MP3 yayınları. Ses yolu 16 kHz mono; DMR, telsiz dinleme ve SSTV ile aynı anda çalışmaz.
- **Uydu üzerinden APRS:** APRS-IS'te RS0ISS (ISS) ve diğer APRS uydularından (ör. DP0SNX, YB0X-1) aktarılan paketler; geçiş sırasında kimin çalıştığı ve uydu geçiş alarmıyla birlikte gösterim. Fikir: ESP32-satellite-aprs-bot (rberaldo).
- **Balonlar için kendiliğinden uyarı:** "yakında bir balon iniyor" uyarısı düzenli sorgu gerektirir; önce SondeHub'a yazılacak (düzenli sorgu istemiyorlar). 5.42.0'da seçilen balonun tahmini yalnızca kullanıcı isteyince alınıyor.
- **Kanalın taşıyacağı bantlar:** 5.43.0 kanalın tabanını, tavanını ve gücünü buluyor ama hangi bantları taşıyacağını hesaplamıyor; kesim dalga boyu formülü güvenilir bir kaynaktan doğrulanınca eklenecek.
- **DX CLUSTER'da "yakınımda duyulanlar" süzgeci:** spotu verenin ülkesine göre 500 / 1000 km. Ülke koordinatı gerekir; cihazdaki önek tablosunda yok (aşağıdaki `cty.dat` maddesiyle birlikte gelir). Yeni ülke / yeni bant işareti 5.35.0'da yapıldı. Fikir: DX Live Panel (YO2CR).
- **Durağan uydu çanak açıları:** QO-100 (Es'hail-2, 25,9° D) ve Türksat uyduları için bulunduğunuz yerden azimut, yükseklik ve LNB eğikliği; uydu sayfasında. Fikir: Telsiz İstasyonu Panosu (TA1KE).
- **Hava ve yerli uydular:** uydu listesine hâlâ yayın yapan hava uyduları (Meteor-M2 serisi, 137 MHz LRPT) ile İMECE ve Göktürk-1. Uydular gruplara ayrılır (amatör, hava, yerli); her uydu için ayrı "listede göster" ve "geçişte hatırlat" seçimi. Fikir: TA1KE Telsiz İstasyonu Panosu.
- **Arayüz dilinin tamamlanması (İngilizce / Türkçe):** dil seçimi 5.60.0'da geldi (SETTINGS > DISPLAY; Türkçe harfli yazı tipi, 1423 metin). Kalanlar: ayrıntı satırlarının çevrilmemiş bölümü, web paneli, Türkçe Q klavye ve 800 genişlikte (SUB3) sığma denetimi; sayfa sayfa yapılacak. Çağrı işareti, lokatör gibi alanlar İngilizce klavyeyle kalır. Fikir: TA1KE Telsiz İstasyonu Panosu.
- **HamAlert (isteğe bağlı):** kullanıcının hamalert.org'da kendi hesabıyla kurduğu uyarılar (DX cluster, RBN, POTA, SOTA) telnet ile alınıp DX CLUSTER'daki WATCH listesinin yanında gösterilir. Hesap bilgisi cihazda saklanır; web yedeğine girmez. Fikir: ESP32-HAM-CLOCK (SP3KON / Tom50505050).
- **`cty.dat` ve HamQTH ile DXCC sorgusu:** önce çevrimdışı AD1C `cty.dat` önek veritabanı (TA1KE Telsiz İstasyonu Panosu böyle yapıyor): DXCC varlıklarını ve koordinatlarını getirir; 5.35.0'daki yeni ülke işareti şimdilik cihazdaki önek tablosuyla çalışıyor. Dosyanın kullanım koşulları 2026-12-14'te okunamadı (country-files.com otomatik erişime kapalı); sayfayı elle okumak ya da AD1C'ye sormak gerekiyor, o zamana kadar dosya projeye alınmaz. O da yetmezse önek tablosunun yanıldığı özel çağrı işaretleri ve DXCC istisnaları için ülke bilgisini HamQTH'den sorma (sonuç cihazda saklanır, aynı çağrı işareti tekrar sorulmaz). Önce servisin kullanım koşuluna bakılacak. Fikir: ESP32-HAM-CLOCK.
- **Telefona bildirim (isteğe bağlı, ntfy):** arkadaş uyarısı, APRS acil durum, yeni ülke, uydu geçişi gibi olaylar ücretsiz ntfy uygulamasına; konu adı tahmin edilemez olmalı (herkese açık sunucuda konuyu bilen okuyabilir). Fikir: DX Live Panel (YO2CR).
- **NanoVNA bağlantısı:** NanoVNA'yı USB'den karta bağlayıp anten ölçümü (SWR eğrisi, en düşük SWR frekansı, R + jX, bant düğmeleri, sesli SWR; sonra koaks boyu / kaybı, Smith abağı, kayıt ve web panelinden görme). Kart USB host olur.
  - Açık sorular: NanoVNA modeli (H / H4 metin komutlu, V2 / LiteVNA ikili protokol); USB hatları (GPIO19/20) GPS ile aynı pini kullandığı için ikisi aynı anda çalışamaz, ya paylaşılacak ya GPS başka pine taşınacak; kartın NanoVNA'ya 5 V verip veremeyeceği.
  - USB tarafı simülatörde sınanamaz; cihaz elde iken kart başında adım adım yapılacak.
- **Sabit istasyon için GPS:** konum ortalamasıyla ev konumunu kesinleştirme (yükseklik 5.26 ile yapıldı).
- **Hafızalı keyer'in kalanları:** CW metinleri ve hızın yedek dosyasına girmesi; harici HF telsiz için KEY, PTT ve maniple uçları (FM'de ses hafızası ve ton olarak CW 5.68'de geldi). Tasarım: [docs/BAGLANTI_PROTOKOLU.md](docs/BAGLANTI_PROTOKOLU.md) bölüm 5.2.
- **Balon kayıt defteri:** izlenen balonların kalıcı listesi (seri no, tarih, patlama yüksekliği, tahmini ve gerçek iniş yeri).
- **Kandilli depremleri:** AFAD'ın yanında ikinci kaynak; sayfanın kullanım koşulları okunabildiğinde.
- **Başka yayıncıların Türkçe kısa dalga yayınları:** SWL listesi şimdilik yalnızca TRT; güvenilir ve kullanılabilir bir çizelge kaynağı bulununca.
- **Menü düzeninden kalanlar:** mod menülerindeki HOME ve SETTINGS kutularının alt düğmeye alınması; GLIDERS sayfasının planör ve balon olarak ayrılması.
- **Proje web sitesi:** tanıtım, kılavuz ve kurulum sayfası; ardından tarayıcıda çalışan, servis izni gerektirmeyen araçlar (röle listesi ve haritası, bant planı, hesaplayıcılar, Ay / EME, defter). Canlı veri sayfaları, her veri servisinin "herkese açık sitede kullanım" koşulu netleştikten sonra. Yazılımın tarayıcıda birebir çalışan bir kopyası da denenecek.

**Ek donanım**
- **GPS (NEO-6M / NEO-7M / NEO-M8N):** konum, lokatör, hız, saat, konumun kendiliğinden izlenmesi, saatin GPS'ten kurulması, gökyüzü haritası (5.7, 5.16). Kalanlar: hareket halinde APRS ve MESH konumu, yakındaki röle uyarısı, yol kaydı.
- **433 MHz LoRa (Ra-01):** internet olmadan LoRa-APRS (433.775 MHz) ve Meshtastic 433 MHz. Ra-01 (SX1278) yerine SX1268'li bir modül (ör. EBYTE E22-400M22S / M30S) düşünülebilir: sıcaklıkla frekans kayması daha az, dar bantta daha kararlı (esp32_loraprs ve LightGateway önerisi). Sürücü olarak RadioLib (jgromes, MIT; SX126x / SX127x, ayrıca AFSK, AX.25, APRS, Morse, RTTY, SSTV, SSDV katmanları). Başvuru: CA2RXU LoRa APRS iGate (richonguzman, GPLv3; kanal etkinliği algılama + DIFS ile kanala erişim, gönderimde aşırı ısınma koruması, TNC2 / KISS; LoRa APRS ağının yaygın yazılımı, uyum için ölçüt). Kaynaklar: esp32_loraprs (sh123; KISS BLE / TCP, iGate, aktarıcı; GPLv3), LightGateway (lightaprs). SX1268'li E22-400M30S ile ayrıca LoRa ya da FSK üzerinden sayısal ses (Codec2 / OPUS): esp32_loradv (sh123, GPL-2) cihazlarıyla aynı kipte konuşulabilir; önce yasal durum ve bant planı. Aynı SX1278 / SX1268 ile ayrıca: RS41 radyosonda alımı (kanal tarama, iniş yerine yön) ve 433,92 MHz OOK kablosuz termometreler (Temp433 protokolleri, Apache 2.0); örnek: OK5TVR LoRa APRS & Radiosonde Terminal.
- **Heltec V3 (868 MHz):** Meshtastic 868 MHz ağına köprü; 433 ve 868'in birlikte çalıştığı bir yapı.
- **Sensörler (BMP280, DHT22):** sıcaklık, basınç ve nem; APRS hava durumu olarak yayın. DHT okuması RMT birimiyle (WiFi'ın bozduğu zamanlamadan etkilenmez; YT3CT AmateurRadioClock'ta işlemciyle okuma güvenilmez çıkmış).
- **İstasyon güç röleleri:** telsiz, modem, Raspberry Pi gibi istasyon cihazlarının beslemesini röleyle açıp kapatma; adlandırılmış düğmeler, zamanlayıcı ve "ping bekçisi" (cihaz yanıt vermezse beslemesini kesip yeniden verme). Web paneli PIN'li kalır; vericiyi besleyen röle bölüm 6'daki güvenlik kurallarına uyar. Fikir: RelayController (LC1973).
- **HF telsizi CAT ile yönetme:** seri bağlantı (RS232 / TTL) üzerinden Kenwood TS-480 komutlarıyla; frekans ve kip okuma, DX spotuna ya da POTA spotuna dokununca onaylı QSY, bant dışı uyarısı. Yalnızca izin listesindeki komutlar gönderilir (verici, güç, anten ve menü komutları yok). Fikir: Telsiz İstasyonu Panosu (TA1KE), DX Live Panel (YO2CR).
- **Anten rotoru:** haritaya, bir DX spotuna ya da uydu geçişine dokunarak anteni çevirme; uyduyu geçiş boyunca izleme. GS-232 arayüzü (Yaesu G-450 / G-1000 / G-5500 gibi) ya da ağdaki bir Hamlib `rotctld`. Fikir: Rotor Panel (YO2CR).
- **Pil ve INA219:** taşınabilir kullanım, pil gerilimi ve tüketim göstergesi.
- **Arka ışığı gerçekten kapatma:** bu kartta arka ışık yazılımla kapatılamıyor, ekran uykusu şimdilik siyah ekran demek (ışık yanmaya ve akım çekmeye devam eder). Kartın şemasında arka ışık sürücüsünün etkinleştirme ucu bulunup boş bir pine ya da IO genişleticiye bağlanabiliyorsa uykuda ışık söner; PWM'li bir uç varsa parlaklık da ayarlanır. TA1KE panosu bunu kendi kartında (Waveshare 4.3) IO genişleticinin bir çıkışıyla yapıyor.
- **DMR'da konuşma:** sesi AMBE+2'ye çevirecek açık ve yasal bir kodlayıcı olmadığı için iki yoldan biri gerekir: UART ile bağlanan bir MMDVM_HS / JumboSPOT kartı (kayıtlı hotspot olarak BrandMeister'a bağlanır, ses el telsizinde kodlanır) ya da bir AMBE donanım çipi (ör. ThumbDV).
- **SA868S ve SA818:** UHF ve VHF modülleri ile cihaz üzerinden analog telsiz görüşmesi özelliği eklenecek.
  - Kart tasarımında modül çıkışına alçak geçiren süzgeç (harmonik bastırma) ve 50 Ω uyumlu RF yolu konacak.
  - PTT ve COS için birer LED (ekran donsa bile vericinin açık kalıp kalmadığı görünsün) ve besleme hattına kendini sıfırlayan sigorta.
  - Gönderme izni denetimi: lisans sınıfına ve bant planına göre; yalnızca merkez frekans değil, sinyalin kapladığı aralığın tamamı (merkez ± yarım bant genişliği) izinli bölümde olmalı. Ayrıca "tezgâh kipi": yalnızca kabloyla yapay yüke gönderme, onaylanan bir uyarıyla açılır, cihaz kapanınca kendiliğinden kapanır. Fikir: HAM Operator Toolbox (DO6SJR).
  - Telsiz işlevleri: kanal tarama, bellekler, röle listesinden tek dokunuşla frekans + kayma + CTCSS, gönderimden sonra konum beacon'ı, SWR göstergesi (köprüyle); SSTV resmini telsizden gönderme (PD120 gibi). Fikir: PA2RDK ESP32 144 MHz APRS Transceiver (MIT, DRA818), SSTV-and-Beyond (Tysonpower, ESP32-CAM + SA818). SSTV için DAC gerekmez: sinüs tablosuyla DDS ve PWM çıkışı yeter (Portable ESP32-S3 SSTV generator, ZS6EG); telsizin yaydığı RF karta karışmasın diye ses ve PTT kablolarında blendajlı kablo ve ferrit.
  - Papağan (simplex) aktarıcı ve ses denetimi: susturucu açılınca (COS ucu, VOX değil) gelen sesi kaydedip PTT ile geri çalma; çağrı işareti Mors ile, kayıt süresi ve gönderme süresi sınırlı, ses yolu bölüm 5.1'deki gibi EV-Board'da. Gözetimsiz çalıştırma için izin gerekip gerekmediğine bakılacak. Fikir: esprepeater (phmougin).
  - Gönderme güvenliği: bağlantı koparsa, ses gelmezse ve en geç 120 saniyede PTT bırakılır; aynı anda yalnızca bir kaynak gönderebilir. Modülün güç seçme ucu (H/L) yalnızca açık kollektörlü (open drain) sürülür, hiçbir zaman 3,3 V'a çekilmez. Alınan ses ADC'ye kuplaj kondansatörü ve 1,65 V ön gerilimle, giden ses yaklaşık 1/100 zayıflatıcıyla gider. Örnek: rdio (loopmasta; SA818S / DRA818 taşıyıcı kartı ve 2 m / 70 cm için 7. dereceden Chebyshev alçak geçiren süzgeçler, KiCad, betikle üretilmiş; süzgeçler henüz yapılıp ölçülmemiş; yazılımı yayımlanmamış, yalnızca fikir).
- **RTL-SDR alıcı (USB):** kartın USB ucundan RTL2832U alıcıdan örnek okuma denemesi (ayrı deneme yazılımı yazıldı; kartın USB ucu 5 V vermediği için güç girişli OTG Y kablosu bekliyor).
- İlk adım: kartın şemasından boşta kalan pinlerin çıkarılması; pin yetmezse G/Ç genişletici ya da yardımcı bir ESP32.

## Teşekkür

- [LovyanGFX](https://github.com/lovyan03/LovyanGFX) ve [ArduinoJson](https://arduinojson.org)
- Espressif: kart destek paketi ve ekran ile ses çipi sürücüleri (uçlar ve ayar dizileri buradan alındı)
- adsb.fi, adsb.lol, adsbdb ve OpenStreetMap gönüllüleri
- CelesTrak (T.S. Kelso) ve AMSAT; SGP4 için Vallado ve arkadaşlarının yayımladığı yöntem
- APRS-IS sunucu işletmecileri
- BrandMeister ekibi; `callrec` ve `pyspot_rx` projeleri (Open Terminal protokolü bunlardan öğrenildi)
- [OpenDMR](https://github.com/MW0MWZ/OpenDMR) (MW0MWZ), `mbelib-neo` / `mbelib` ve PFFFT geliştiricileri: DMR ses çözücüsü (`mbelib-neo`'nun yerleşik `ecc.c` Golay C0+C1 çözücüsü kullanılır; mükerrer G4KLX `cgolay24128` tabloları kaldırıldı)
- [APRS-Agent](https://aprsagent.com) (TA3HX): VHF/UHF yayılım açılışı verisi ve kullanım izni
- POTA, NOAA SWPC ve NOAA Aviation Weather Center: açık veri servisleri
- TA3OPS: hafızalı keyer fikri (ESP32-S3 Hafızalı Keyer kullanım kılavuzundan; kod alınmadı)

## Lisans

**GNU GPL v3.0 (`GPL-3.0-or-later`, `LICENSE`).** `v5.20.0` sürümünden itibaren proje, GPLv3+ kaynak uyarlamaları (`mircemk`), GPLv3 bant planı verisi (`TA3UFS`) ve `GPL-2.0-or-later` lisanslı DMR ses çözücüsü (`EVBoard_AirRadar/src/ambe`, [OpenDMR](https://github.com/MW0MWZ/OpenDMR) / `mbelib-neo`, yerleşik `ecc.c` Golay C0+C1 ile) arasındaki tam lisans uyumu için bütünüyle **GNU GPL v3.0 (`GPL-3.0-or-later`)** ile dağıtılır. 5.8–5.19.1 sürümleri GPL v2.0, daha önceki sürümler MIT lisansıyla yayımlanmıştı.

Çözücü kodu eğitim amaçlı sunulmuştur; AMBE+2 yöntemi bazı ülkelerde patentle korunuyor olabilir. Kullanmadan önce bulunduğunuz yerin kurallarına bakın.

73
