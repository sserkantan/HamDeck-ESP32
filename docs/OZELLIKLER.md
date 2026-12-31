# Özellikler

[← Ana sayfa](../README.md) · [Kullanım kılavuzu](KULLANIM.md) · [English](FEATURES.md)

## Bütün özellikler

**Uçak radarı**
- Seçtiğiniz konumun çevresindeki uçakları dönen tarama çizgili bir radar ekranında gösterir.
- Veriyi gönüllü ADS-B ağlarından (adsb.fi ve adsb.lol) ya da yerel ağınızdaki `dump1090` / `readsb` alıcısından (`LOCAL ADS-B`) akışlı JSON ayrıştırıcıyla alıp birleştirir.
- Radarın altında harita: kıyılar, göller, ülke ve il sınırları, meydanlar ve pistler (cihazın içinde, indirilmez).
- Yağış tahmini katmanı (varsayılan kapalı): DWD'nin ICON-EU modelinden içinde bulunulan saatin yağışı radarda noktalarla görünür; hava radarı ölçümü değildir.
- Uydudan yıldırım katmanı (varsayılan kapalı): son 30 dakikada görülen şimşekler radarda; STORM uyarısı açıksa 50 km içindeki şimşekte ses. WEATHER > MORE: çiy noktası, bulut, görüş, kar, fırtına enerjisi, hava kalitesi, çöl tozu.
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
- Görünüm ayarı (5.78): dolgulu ya da çerçeveli biçim, üç yazı tipi, yuvarlak ya da düz köşe. Ekranın üst kenarından çekilen hızlı ayar paneliyle ses her sayfada değişir.
- Renk temaları ve otomatik sayfa döngüsü (5.23): GREEN / AMBER / RED (gece) / AUTO NIGHT (gün batımında kendiliğinden kırmızı); seçilen sayfalar arasında 15–60 saniyede bir dolaşan istasyon ekranı.
- APRS RF çözücü (5.22): telsizin hoparlöründen gelen 1200 baud AFSK sesini mikrofondan çözer; internet olmadan APRS paketlerini listeler ve haritaya ekler. Yalnızca dinler.
- VHF DX (5.21): 6 m ve 2 m'de Sporadik-E / tropo takibi. PSK Reporter'dan bölgenize ait canlı duyumlar (QUIET / ACTIVE / OPEN), Open-Meteo tahmininden tropo göstergesi ve 72 saatlik grafik, APRS'te aktarıcısız uzak duyumlar; bant açılınca sesli uyarı. ES CLOUDS sayfasında sporadik E bulutlarının haritası, foEs ve MUF tahmini.
- Araçlar: lokatora mesafe ve yön, anten ve RF hesaplayıcı, fonetik alfabe, Q kodları, RST, önekten ülke bulma; **Farnsworth** aralıklı ve **Koch (`L1..L40`)** yöntemli Mors çalıştırıcı, kodlayıcı (hoparlör) ve 450–1650 Hz canlı ton/SNR çubuklu çözücü (mikrofon); DTMF tuş takımı ve çözücü; **10 modlu SSTV** alıcı ve verici (Martin M1/M2, Scottie S1/S2/DX, Robot 36/72, PD 90/120/180; elle RX mod/`FORCE START`/eğiklik ayarı, resim bitince otomatik eğim düzeltme `AUTO SLANT`, isteğe bağlı `CW ID` kuyruğu, 24 resimli galeri, web panelinden resim yükleme ve gönderim isteği).
- SSTV etkinlikleri (5.80): uydulardan ve ISS'ten duyurulan SSTV yayınlarının tarihi, frekansı ve modu (TOOLS > SSTV > EVENTS).
- **Hafızalı keyer** (TOOLS > KEYER): beş CW metni ve beş ses kaydı tek dokunuşla; çıkış hoparlörden, telsiz VOX ile gönderir. Yardımcı karta bağlı telsizde aynı kayıtlar RADIO > KEYER'dan doğrudan telsize gider (5.68). Metinler ve ses dosyaları web panelinden yüklenir.
- DX CLUSTER: telnet DX kümesinden canlı spotlar (10,5 GHz'e kadar), isteğe bağlı RBN skimmer spotları; bant ve mod süzgeci, **WATCH** uyarı listesi (çağrı işareti, önek ve `?IOTA` gibi spot yorumunda geçen sözcük), cihazın kendi defterine göre **yeni ülke / yeni bant** işareti ve **NEW** süzgeci (hesap ve internet sorgusu yok), ülke, bant planı bölümü, tek dokunuşla deftere yazma.
- KIWISDR (5.67): dünyadaki herkese açık KiwiSDR alıcılarından internet üzerinden HF dinleme (AM, LSB, USB, CW); liste uzaklığa göre sıralı ve dinleyen sayısıyla. DX CLUSTER ve POTA spotu LISTEN ile seçtiğiniz alıcıda açılır; o istasyonu duyması beklenen alıcılar üste gelir, kendi alıcınız da eklenebilir (5.70). CW'de mors yazıya çevrilir (5.71).
- **WEB RADIO (5.69):** internet radyosu. İstasyonlar ülke, tür ve ada göre aranır (radio-browser.info), en çok 24 favori saklanır, çalan parçanın adı yazar. Başka sayfalara geçince çalmaya devam eder. MP3 ve AAC / AAC+ (5.71) yayınları; ses 16 kHz mono.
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
- İsteğe bağlı: cihaz günlüğünü projenin sitesine gönderme (varsayılan kapalı) ve röle listesini siteden alma (SETTINGS > ACCOUNTS > SITE, 5.74).
- İsteğe bağlı: yeni sürüm haberi, ayar yedeği ve radyo favorilerini siteyle taşıma (SITE > MORE, 5.75).
- Arayüz dili İngilizce ya da Türkçe (SETTINGS > DISPLAY); web paneli de seçilen dildedir, MESH mesajı ve radyo aramasında Türkçe Q klavye açılır (5.73).
- Web paneli: uzun metinleri telefondan ya da bilgisayardan yazmak, ayarları yedeklemek (`schema: 2`), özel röle CSV'si yüklemek, defteri indirmek ve fiziksel **ARM OTA** onayıyla tarayıcıdan yazılım güncellemek (**Web OTA**) için; ekrandaki PIN ile girilir, şifreleri göstermez.
- Ekranın kendiliğinden kapanması, otomatik hoparlör yükselteci (PA) susturma, kart üzerindeki RGB LED ile durum ve mesaj bildirimi.
- Ses ayarları: ses düzeyi, APRS ve MESH için ayrı mesaj tonu, uydu ve acil durum alarmı, dokunma sesi, sessiz saatler.
- GPS: karta bağlanan bir GPS modülünden konum, lokatör ve saat (J5 bağlantısı, IO19). Konum ayarı GPS'i kendiliğinden izleyebilir, WiFi yokken saat GPS'ten kurulur, gökyüzü haritası (uydular ve sinyal güçleri), deftere görüşme anındaki konum.
- Ayarlar cihazın belleğinde saklanır; HOME > SETTINGS > FACTORY RESET hepsini siler.

## <a id="ekran-goruntuleri"></a>Ekran görüntüleri

<table>
  <tr>
    <td align="center"><img src="img/radar.png" width="250" alt="Radar"><br>Radar</td>
    <td align="center"><img src="img/aircraft-detail.png" width="250" alt="Uçak ayrıntısı"><br>Uçak ayrıntısı</td>
    <td align="center"><img src="img/aircraft-list.png" width="250" alt="Uçak listesi"><br>Uçak listesi</td>
  </tr>
  <tr>
    <td align="center"><img src="img/aprs-station-list.png" width="250" alt="APRS istasyon listesi"><br>APRS istasyon listesi</td>
    <td align="center"><img src="img/aprs-weather-station.png" width="250" alt="Hava istasyonu"><br>Hava istasyonu</td>
    <td align="center"><img src="img/aprs-messages.png" width="250" alt="APRS mesajları"><br>APRS mesajları</td>
  </tr>
  <tr>
    <td align="center"><img src="img/dmr-monitor.png" width="250" alt="DMR izleme"><br>DMR izleme</td>
    <td align="center"><img src="img/aprs-beacon.png" width="250" alt="Konum bildirme ayarları"><br>Konum bildirme ayarları</td>
    <td align="center"><img src="img/manual/home.png" width="250" alt="Açılış ekranı"><br>Açılış ekranı (HOME)</td>
  </tr>
  <tr>
    <td align="center"><img src="img/radar-settings.png" width="250" alt="Radar ayarları"><br>Radar ayarları</td>
    <td align="center"><img src="img/aprs-settings.png" width="250" alt="APRS ayarları"><br>APRS ayarları</td>
    <td align="center"><img src="img/wifi-keyboard.png" width="250" alt="Ekran klavyesi"><br>Ekran klavyesi</td>
  </tr>
  <tr>
    <td align="center"><img src="img/sat-passes.png" width="250" alt="Uydu geçişleri"><br>Uydu geçişleri</td>
    <td align="center"><img src="img/sat-satellite.png" width="250" alt="Uydu sayfası"><br>Uydu sayfası</td>
    <td align="center"><img src="img/sat-pass.png" width="250" alt="Geçiş sayfası"><br>Geçiş sayfası</td>
  </tr>
  <tr>
    <td align="center"><img src="img/ham-clock.png" width="250" alt="İstasyon saati"><br>İstasyon saati</td>
    <td align="center"><img src="img/ham-beacons.png" width="250" alt="İşaret istasyonları"><br>İşaret istasyonları</td>
    <td align="center"><img src="img/ham-band-plan.png" width="250" alt="Bant planı"><br>Bant planı</td>
  </tr>
  <tr>
    <td align="center"><img src="img/ham-repeaters.png" width="250" alt="Röle listesi"><br>Röle listesi</td>
    <td align="center"><img src="img/ham-repeater-detail.png" width="250" alt="Röle ayrıntısı"><br>Röle ayrıntısı</td>
    <td align="center"><img src="img/ham-repeater-map.png" width="250" alt="Röle haritası"><br>Röle haritası</td>
  </tr>
  <tr>
    <td align="center"><img src="img/manual/ham-menu.png" width="250" alt="HAM RADIO menüsü"><br>HAM RADIO</td>
    <td align="center"><img src="img/manual/pota-list.png" width="250" alt="POTA spotları"><br>POTA spotları</td>
    <td align="center"><img src="img/manual/log-list.png" width="250" alt="Görüşme defteri"><br>Görüşme defteri</td>
  </tr>
  <tr>
    <td align="center"><img src="img/manual/ham-openings.png" width="250" alt="VHF/UHF açılışları"><br>VHF/UHF açılışları</td>
    <td align="center"><img src="img/manual/radar-metar-list.png" width="250" alt="Çevredeki meydanlar"><br>Çevredeki meydanlar</td>
    <td align="center"><img src="img/manual/ham-cw-decoder.png" width="250" alt="Mors çözücü"><br>Mors çözücü</td>
  </tr>
  <tr>
    <td align="center"><img src="img/manual/ham-dtmf.png" width="250" alt="DTMF"><br>DTMF</td>
    <td align="center"><img src="img/manual/gps-fix.png" width="250" alt="GPS"><br>GPS</td>
    <td align="center"><img src="img/manual/aprs-map.png" width="250" alt="APRS haritası (kartta)"><br>APRS haritası (kartta çekildi)</td>
  </tr>
  <tr>
    <td align="center"><img src="img/manual/dxc-list.png" width="250" alt="DX CLUSTER"><br>DX CLUSTER</td>
    <td align="center"><img src="img/manual/rpt-path.png" width="250" alt="Röleye görüş hattı"><br>Röleye görüş hattı</td>
    <td align="center"><img src="img/manual/ham-aurora.png" width="250" alt="Aurora"><br>Aurora</td>
  </tr>
  <tr>
    <td align="center"><img src="img/manual/ham-sstv.png" width="250" alt="SSTV alıcı"><br>SSTV alıcı</td>
    <td align="center"><img src="img/manual/ham-sstv-gallery.png" width="250" alt="SSTV galeri"><br>SSTV galeri</td>
    <td align="center"><img src="img/manual/ham-sstv-send.png" width="250" alt="SSTV gönderme"><br>SSTV gönderme</td>
  </tr>
  <tr>
    <td align="center"><img src="img/manual/radio.png" width="250" alt="Telsizle konuşma (RADIO)"><br>Telsizle konuşma (RADIO)</td>
    <td align="center"><img src="img/manual/radio-log.png" width="250" alt="Telsiz kaydı"><br>Telsiz kaydı</td>
    <td align="center"><img src="img/manual/kiwi-listen.png" width="250" alt="KiwiSDR ile HF dinleme"><br>KiwiSDR ile HF dinleme</td>
  </tr>
</table>

APRS haritası dışındaki görüntüler bilgisayardaki simülasyondan alındı: cihazdaki çizim kodunun aynısı, örnek verilerle çalıştırıldı. Görünen çağrı işaretleri, mesajlar ve uydu geçiş saatleri deneme verisidir. APRS haritası kartın ekranından çekildi (simülasyon gerçek harita karolarını indirmez).
