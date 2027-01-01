# Kullanım kılavuzu

HamDeck ESP32 (eski adı EVBoard AirRadar) v5.84.0 için. Cihazdaki yazılar İngilizce ya da Türkçe olabilir: dili [SETTINGS > DISPLAY](#display-screen--led) sayfasındaki **ENGLISH / TÜRKÇE** düğmesi değiştirir. Bu kılavuzda düğme ve satır adları İngilizce arayüzde göründüğü gibi yazılmıştır.

[Ana sayfa](../README.md) · [English manual](MANUAL.md) · [Sürüm geçmişi](../CHANGELOG.md)

> APRS haritası dışındaki ekran görüntüleri bilgisayardaki simülasyondan alındı: cihazdaki çizim kodunun aynısı, örnek verilerle çalıştırıldı. Görünen çağrı işaretleri, mesajlar, konuşmalar ve uydu saatleri deneme verisidir. APRS haritası kartın ekranından çekildi (simülasyon gerçek harita karolarını indirmez).

## <a id="icindekiler"></a>İçindekiler

1. [İlk açılış](#1-ilk-acilis)
2. [Açılış ekranı (HOME)](#2-acilis-ekrani-home)
    - [Hızlı ayar paneli](#hizli-ayar-paneli)
    - [Menü ağacı](#menu-agaci)
3. [Ortak ayarlar](#3-ortak-ayarlar)
    - [WIFI](#wifi)
    - [WEB SETUP (web yönetim paneli)](#web-setup-web-yonetim-paneli)
    - [ACCOUNTS (hesaplar)](#accounts-hesaplar)
    - [SITE (projenin sitesi)](#site-projenin-sitesi)
        - [SITE > MORE: sürüm haberi, yedek, favoriler](#site--more)
    - [C6 BOARD (yardımcı kart)](#c6-board-yardimci-kart)
        - [GPS alıcısı C6'da](#gps-alicisi-c6da)
        - [Hat üzerinden ses sınaması](#hat-uzerinden-ses-sinamasi)
        - [RADIO: telsizle konuşma](#radio-telsizle-konusma)
        - [Telsizin bağlantı şeması](#telsizin-baglanti-semasi)
        - [RADIO CHANNELS: kanal listesi](#radio-channels-kanal-listesi)
        - [RADIO KEYER: hafızalı keyer telsizden](#radio-keyer-hafizali-keyer-telsizden)
        - [RADIO LOG: gelen konuşmaların kaydı](#radio-log-gelen-konusmalarin-kaydi)
        - [C6'yı HamDeck üzerinden güncelleme](#c6yi-hamdeck-uzerinden-guncelleme)
    - [DISPLAY (SCREEN & LED)](#display-screen--led)
        - [THEME & CYCLE](#theme--cycle)
        - [LOOK](#look-gorunum)
    - [SOUND](#sound)
4. [Uçak radarı](#4-ucak-radari)
    - [GLIDERS ve BALLOONS: planörler ve balonlar](#gliders-ve-balloons-planorler-ve-balonlar)
5. [APRS haritası](#5-aprs-haritasi)
    - [Acil durum alarmı](#acil-durum-alarmi)
    - [APRS ayarları](#aprs-ayarlari)
    - [SITE DATA: siteden gelen veriler](#site-data-siteden-gelen-veriler)
    - [Konum bildirme (BEACON)](#konum-bildirme-beacon)
    - [RF DECODER: internetsiz APRS](#rf-decoder-internetsiz-aprs)
    - [NETWORK: APRS ağı](#network-aprs-agi)
    - [RF LINKS: kim kimi doğrudan duyuyor](#rf-links)
    - [FRIENDS: arkadaş uyarısı](#friends-arkadas-uyarisi)
    - [PROXIMITY: yaklaşma alarmı](#proximity-yaklasma-alarmi)
6. [APRS mesajları](#6-aprs-mesajlari)
    - [Yeni mesaj](#yeni-mesaj)
7. [DMR izleme](#7-dmr-izleme)
8. [Uydular](#8-uydular)
    - [Uydu ayarları](#uydu-ayarlari)
    - [MESH (Meshtastic)](#8b-mesh-meshtastic)
9. [HAM RADIO](#9-ham-radio)
    - [CLOCK](#clock)
    - [WEATHER: hava tahmini ve uyarılar](#weather)
    - [BEACONS](#beacons)
    - [BAND PLAN](#band-plan)
    - [REPEATERS](#repeaters)
    - [PROPAGATION](#propagation)
    - [TOOLS](#tools)
        - [KEYER (hafızalı keyer)](#keyer-hafizali-keyer)
    - [LOGBOOK](#logbook)
    - [EMERGENCY](#emergency)
    - [QUAKES (depremler)](#quakes-depremler)
    - [ON AIR: CONTESTS, NETS, SWL](#on-air-contests-nets-swl)
    - [PREFIX LOOKUP](#prefix-lookup)
    - [DX CLUSTER](#dx-cluster)
    - [KIWISDR](#kiwisdr)
    - [WEB RADIO: internet radyosu](#9a-web-radio-internet-radyosu)
    - [POTA](#9b-pota)
    - [GPS](#9c-gps)
10. [BOOT tuşu](#10-boot-tusu)
11. [Sorun giderme](#11-sorun-giderme)

## <a id="1-ilk-acilis"></a>1. İlk açılış

Cihaz ilk açıldığında çevredeki WiFi ağlarını listeler. Ağınıza dokunun, şifreyi ekran klavyesinden yazıp OK'e basın. Ayar cihazda saklanır; yeni yazılım yükleseniz de silinmez.

<table><tr>
<td align="center"><img src="img/manual/wifi-list.png" width="240" alt="WiFi ağ listesi"><br>WiFi ağ listesi</td>
<td align="center"><img src="img/wifi-keyboard.png" width="240" alt="Ekran klavyesi"><br>Ekran klavyesi</td>
</tr></table>

Sonra şu iki ayarı yapın (ikisi de HOME > SETTINGS altında):

- **LOCATION:** konumunuzun adı, enlemi, boylamı ve yüksekliği. Radarın merkezi, APRS haritası, uydu geçişleri ve röle uzaklıkları buna göre hesaplanır.
  - **ALTITUDE** (deniz seviyesinden yükseklik, metre) kendiliğinden bulunur ve uydu hesaplarında kullanılır. GPS alıcısı bu konumdaysa ölçtüğü yüksekliğin ortalaması alınır, satırda **(GPS)** yazar. GPS yoksa ya da konumu elle girdiyseniz arazi modelinden (Open-Meteo, Copernicus DEM) bir kez sorulur, **(terrain)** yazar; bu zemin yüksekliğidir, bina ve direk içinde değildir. Anteniniz yüksek bir binadaysa satıra dokunup kendi değerinizi yazın (**MANUAL**); elle girilmiş değere tekrar dokununca otomatiğe döner. Konumu değiştirince yükseklik yeniden bulunur.

  <img src="img/manual/location.png" width="240" alt="LOCATION sayfası">

- **CALLSIGN:** çağrı işaretiniz. APRS ve mesajlaşma için gereklidir. Yalnızca kendi çağrı işaretinizi yazın.

## <a id="2-acilis-ekrani-home"></a>2. Açılış ekranı (HOME)

Cihaz her açılışta HOME ekranıyla başlar. Bir kutuya dokunmak o bölümü açar. Bir moddan ötekine geçmek için önce o modun MENU > HOME düğmesiyle buraya dönün.

### <a id="hizli-ayar-paneli"></a>Hızlı ayar paneli (sürüm 5.78)

Parmağınızı ekranın **en üst kenarına** koyup aşağı çekin. Panel açık sayfanın üstüne gelir; sayfa değişmez, dinlediğiniz yayın sürer.

- **- / +** ve aradaki altı basamak: ses düzeyi. **MUTE** susturur, bir daha dokununca önceki düzeye döner.
- **SOUND** ve **LOOK** kendi ayar sayfalarını, **HOME** ana ekranı açar; **SCREEN OFF** ekranı kapatır.
- Kapatmak için yukarı çekin ya da panelin altına dokunun. 15 saniye dokunulmazsa kendiliğinden kapanır.
- Radar ve APRS haritası, panel açıkken yenilenmez. Klavyede, telsize ya da SSTV gönderirken ve Wi-Fi kurulumunda panel açılmaz.

<img src="img/manual/quick-panel.png" width="240" alt="Hızlı ayar paneli">

### <a id="menu-agaci"></a>Menü ağacı (sürüm 5.49)

HOME'da dokuz kutu vardır, öteki menülerin hiçbirinde sekizden fazla kutu yoktur; ilgili sayfalar aynı kutuda toplanmıştır. Köşeli parantezdekiler sayfa içindeki sekme ya da düğmelerdir. Her modun MENU sayfasında altta üç düğme durur: BACK, HOME ve o modun SETTINGS'i (sürüm 5.72; önceden HOME ve SETTINGS kutuydu).

```
HOME
├─ RADAR ......... MENU: AIRPORT WX · GLIDERS · BALLOONS
├─ APRS .......... MENU: MESSAGES · RF DECODER · NETWORK
│                  NETWORK: RF LINKS · DIGIPEATERS · MY PACKETS · FREQUENCIES ·
│                           BULLETINS · TELEMETRY · ALERTS [FRIENDS | PROXIMITY]
├─ DMR
├─ SATELLITES
├─ MESH .......... MENU: PACKET LOG
├─ HAM RADIO
│   ├─ BAND PLAN
│   ├─ REPEATERS
│   ├─ PROPAGATION: ALL VIEW · HF INDICES [IONOSONDE] · BEACONS · OPENINGS ·
│   │               VHF DX [ES CLOUDS] · AURORA · MOON / EME
│   ├─ DX & LOG: DX CLUSTER · POTA · LOGBOOK · PREFIX · KIWISDR
│   ├─ ON AIR: [NETS | CONTESTS | SWL]
│   ├─ TOOLS: GRID · ANTENNA/RF · REFERENCE · MORSE · DTMF · SSTV · KEYER
│   ├─ EMERGENCY: [TR AFAD | IARU / INTL | QUAKES]
│   └─ WEB RADIO: [FAVORITES | STATIONS] · SEARCH
├─ STATION ....... saat; altta [WEATHER] ve [GPS]
├─ RADIO ......... C6'ya bağlı telsiz; altta [KEYER] ve [LOG]; kanala dokununca kanal listesi
└─ SETTINGS: WIFI · LOCATION · ACCOUNTS · UNITS · TIME ZONE · DISPLAY · SOUND · C6 BOARD
             altta [SYS INFO] ve [RESET]
```

5.48 ve öncesine göre yeri değişenler:

| Sayfa | Eski yeri | Yeni yeri |
|---|---|---|
| BEACONS | HAM RADIO | HAM RADIO > PROPAGATION |
| DX CLUSTER, POTA, LOGBOOK | HAM RADIO | HAM RADIO > DX & LOG |
| PREFIX | HAM RADIO > TOOLS | HAM RADIO > DX & LOG |
| CONTESTS, NETS, SWL | HAM RADIO'da alt düğme, sırayla dönen görünüm | HAM RADIO > ON AIR, üç sekme |
| QUAKES | HAM RADIO'da alt düğme | HAM RADIO > EMERGENCY > QUAKES sekmesi |
| IONOSONDE | PROPAGATION kutusu | PROPAGATION > HF INDICES > IONOSONDE düğmesi |
| WEATHER | PROPAGATION kutusu | HOME > STATION > WEATHER (saat sayfasındaki hava satırı da açar) |
| RF LINKS | PROPAGATION ve APRS > NETWORK | yalnızca APRS > MENU > NETWORK |
| GPS | HOME kutusu | HOME > STATION > GPS |
| PHONETIC, Q CODES, RST | TOOLS'ta üç kutu | TOOLS > REFERENCE (`<` ve `>` ile gezilir) |
| FRIENDS, PROXIMITY | NETWORK'te iki kutu | NETWORK > ALERTS (FRIENDS açılır; PROXIMITY düğmesi) |
| THEME & CYCLE | SETTINGS kutusu | SETTINGS > DISPLAY > THEME & CYCLE |
| SYS INFO | SETTINGS kutusu | SETTINGS'te alt düğme |
| HOME ve SETTINGS (mod menülerinde, sürüm 5.72) | kutu | alt düğme |
| Balonlar (sürüm 5.72) | RADAR MENU > GLIDERS | RADAR MENU > BALLOONS |

HOME'un en alt satırında yıldırım, deprem ya da izlenen balon yazıyorsa satıra dokunmak ilgili sayfayı açar.

<table><tr>
<td align="center"><img src="img/manual/home.png" width="240" alt="HOME"><br>HOME</td>
</tr></table>

| Kutu | Ne açar |
|---|---|
| RADAR | Çevredeki uçaklar |
| APRS | Harita üzerinde APRS istasyonları, mesajlar |
| DMR | BrandMeister'da kim, hangi grupta konuşuyor |
| SATELLITES | Amatör uyduların geçişleri |
| MESH | Meshtastic ağındaki mesajlar ve düğümler |
| HAM RADIO | Bant planı, röleler, yayılım (işaret istasyonları dahil), DX CLUSTER / POTA / defter, çevrimler / yarışmalar / kısa dalga yayınları, araçlar, acil durum frekansları ve depremler |
| STATION | İstasyon saati: UTC ve yerel saat, lokator, gün doğumu ve batımı, gece-gündüz haritası ([HAM RADIO bölümünde](#clock) anlatılır). Sayfanın altındaki WEATHER ve GPS düğmeleri [hava tahminini](#weather) ve [GPS](#9c-gps) sayfasını açar (sürüm 5.49: eski CLOCK ve GPS kutuları) |
| RADIO | Yardımcı karta (C6) bağlı telsiz: dinleme, konuşma, kanal, gelen konuşmaların kaydı ([anlatımı](#radio-telsizle-konusma)) |
| SETTINGS | Bütün modların ortak ayarları |

APRS ve MESH kutularının sağ üst köşesinde okunmamış mesaj sayısı ("2 NEW"), arka planda bağlıyken "ON", acil durum alarmında "SOS" görünür.

Altta WiFi durumu, tarih ve saat, konum adı, çağrı işareti ve yazılım sürümü yazar.

## 3. Ortak ayarlar

HOME > SETTINGS. Sayfa sekiz kutudur (sekizincisi sürüm 5.53'te eklenen [C6 BOARD](#c6-board-yardimci-kart)); her kutunun altında o ayarın şimdiki değeri yazar. Tema ve sayfa döngüsü DISPLAY sayfasındaki THEME & CYCLE düğmesiyle açılır. Altta SYS INFO, BACK ve RESET düğmeleri vardır.

<table><tr>
<td align="center"><img src="img/manual/common-settings.png" width="240" alt="Ortak ayarlar"><br>Ortak ayarlar</td>
<td align="center"><img src="img/manual/factory-reset.png" width="240" alt="Fabrika ayarları"><br>FACTORY RESET</td>
</tr><tr>
<td align="center"><img src="img/manual/settings-units.png" width="240" alt="Birim seçimi"><br>UNITS</td>
<td align="center"><img src="img/manual/settings-timezone.png" width="240" alt="Saat dilimi seçimi"><br>TIME ZONE</td>
</tr></table>

| Satır | Açıklama |
|---|---|
| WIFI | Kayıtlı ağlar, yeni ağ ekleme, ağ seçenekleri (aşağıda) |
| LOCATION | Konum adı, enlem, boylam, yükseklik |
| ACCOUNTS | Çağrı işareti (ör. TA1ABC ya da TA1ABC-7) ve giriş isteyen öteki hesaplar; [ACCOUNTS](#accounts-hesaplar) |
| UNITS | Uzaklık, irtifa ve hız birimleri. Kutu seçim sayfasını açar; seçili olan dolu görünür, BACK'e basmak bir şeyi değiştirmez |
| TIME ZONE | Yerel saat dilimi ve yaz saati (DST) kuralı. Kutu on hazır seçeneğin sayfasını açar (varsayılan `UTC+3 (TR)`); özel TZ dizesi web panelinden girilir, o zaman hiçbir seçenek dolu görünmez |
| DISPLAY | (Sayfanın başlığı SCREEN & LED'dir.) Ekranın kendiliğinden kapanması, durum LED'i, ekran yönü, dokunmatik testi (aşağıda) |
| SOUND | Ses düzeyi, mesaj sesleri, dokunma sesi, sessiz saatler (aşağıda) |
| SYS INFO | (Sürüm 5.51: iç bellek azalırsa bu sayfadaki bellek satırı kırmızı olur ve `LOW` yazar; HOME'un alt satırında da kırmızı `LOW MEMORY` uyarısı çıkar, dokununca bu sayfa açılır. Görürseniz seri porttaki `Bellek:` satırlarını bildirin.) Canlı sistem tanı sayfası: yazılım/donanım sürümü, çalışma süresi ve sıfırlama nedeni, WiFi/RSSI/kopma, iç bellek/DMA, PSRAM, görev yığın payı, FFat doluluğu, GPS/NMEA, zaman dilimi ve alt sistem durumu (web panelinde `/api/diag` olarak da sunulur) |
| FACTORY RESET | Bütün ayarları, WiFi bilgisini, NVS'teki APRS mesajları ile uydu uyarılarını ve FFat bölümündeki MESH mesaj/düğümlerini, görüşme defterini, hava geçmişini, 24 resimli SSTV galerisini ve harita belleğini siler; onay ister. Önce web panelinden defteri (DOWNLOAD ADIF), ayar yedeğini ve SSTV resimlerini yedekleyin |

### WIFI

Cihaz en çok üç ağı şifreleriyle saklar. Açılışta ve bağlantı kopunca çevreyi tarar ve menzildeki kayıtlı ağa kendiliğinden bağlanır; evden işe gidince şifre girmek gerekmez. Dördüncü ağ eklenince en uzun süredir kullanılmayan silinir.

<table><tr>
<td align="center"><img src="img/manual/wifi-saved.png" width="240" alt="Kayıtlı ağlar"><br>WIFI</td>
<td align="center"><img src="img/manual/wifi-network.png" width="240" alt="Ağ seçenekleri"><br>Ağ seçenekleri</td>
</tr></table>

- **Üst satırlar:** bağlı ağ, sinyal, kanal, IP adresi, MAC adresi ve açılıştan beri kopma sayısı.
- **ADD:** çevredeki ağları listeler. Listenin son satırı **HIDDEN NETWORK**, adını yayınlamayan ağın adını elle yazmak içindir.
- **RECONNECT:** yeniden tarar ve menzildeki en uygun kayıtlı ağa bağlanır.
- **WEB:** web yönetim panelini açar (aşağıda).
- **Kayıtlı ağa dokununca** seçenekleri açılır:

| Satır | Açıklama |
|---|---|
| CONNECT NOW | Bu ağa şimdi bağlanır |
| PRIORITY | FIRST: birden çok kayıtlı ağ menzildeyken sinyali zayıf olsa da bu seçilir. Yalnızca bir ağ FIRST olabilir |
| DATA SAVER | Telefon paylaşımı gibi kotalı ağlar için: yeni harita karosu indirilmez, DMR durur, radar üç kat seyrek yenilenir |
| LOCATION HERE | Açılınca o anki LOCATION ayarını bu ağa bağlar; ağa her bağlanışta o konum seçilir. Bağlıyken LOCATION'ı değiştirirseniz ağın konumu da güncellenir |
| PASSWORD | Şifreyi değiştirir |
| FORGET NETWORK | Ağı siler; ikinci dokunuş onaylar |

- Kayıtlı ağlardan hiçbiri menzilde değilse cihaz 30 saniyede bir aramayı sürdürür.
- Şifreler cihazın ayar belleğinde şifrelenmeden durur; kartı eline geçiren biri okuyabilir. FACTORY RESET hepsini siler.

### <a id="web-setup-web-yonetim-paneli"></a>WEB SETUP (web yönetim paneli)

Uzun metinleri ekran klavyesi yerine telefondan ya da bilgisayardan girmek, ayarları yedeklemek, özel röle listesi yüklemek ve yazılım güncellemek için. WIFI sayfasındaki **WEB** düğmesiyle açılır.

<table><tr>
<td align="center"><img src="img/manual/web-setup.png" width="240" alt="WEB SETUP sayfası"><br>Cihazdaki sayfa</td>
<td align="center"><img src="img/manual/web-panel.png" width="200" alt="Tarayıcıdaki panel"><br>Tarayıcıdaki panel</td>
<td align="center"><img src="img/manual/web-panel-tr.png" width="200" alt="Türkçe panel"><br>Türkçe panel (sürüm 5.73)</td>
</tr></table>

1. Cihazda HOME > SETTINGS > WIFI > WEB'e dokunun. Ekranda bir adres ve 6 haneli bir PIN görünür.
2. Aynı WiFi ağındaki telefonda ya da bilgisayarda tarayıcıya o adresi yazın, PIN'i girin.
3. Değişiklikleri yapıp **SAVE TO DEVICE**'a basın. Hatalı bir alan varsa hiçbir şey kaydedilmez, sayfa nedenini yazar.

- **Düzenlenebilenler:** konum, zaman dilimi/DST, çağrı işareti, yerel ADS-B adresi, APRS sunucu/port ve beacon metinleri, hızlı alıcılar ve hızlı metinler, DMR grupları, özel uydular ve Doppler adımı, kendi röleleriniz, MESH sunucu / port / TLS / kullanıcı adı / kök konu / kanal (kanal anahtarı PSK yalnızca cihazda girilir; panelde görünmez, yedeğe girmez), DX/POTA izleme listesi ve ses ayarları.
- **LOGBOOK:** görüşme ekleme, son görüşmeler, **DOWNLOAD ADIF** (bütün görüşmeler `evboard-log.adi` dosyası olarak), **LAST SSTV PICTURE** (en son alınan SSTV resmi, BMP) ve **CLEAR LOGBOOK**. Bunlar SAVE gerektirmez, hemen uygulanır. [LOGBOOK bölümüne](#logbook) bakın.
- **RADIO RECORDINGS** (sürüm 5.70): telsizden gelen konuşmaların günlüğü; sesi duranlar dinlenir ya da WAV olarak indirilir.
- **CUSTOM REPEATER CSV:** Türkiye dışındaki ya da kendi derlediğiniz bir röle CSV dosyasını (en çok 256 KB, başlık `city,...` ve `,rx,` sütunu içermeli) cihaza yükler; **RESET DEFAULT** varsayılan listeye döner.
- **FIRMWARE UPDATE (OTA):** derlenmiş `.bin` yazılım dosyasını tarayıcıdan cihaza yükler. Güvenlik gereği yüklemeden önce cihazın `WEB SETUP` ekranındaki fiziksel **ARM OTA** düğmesine dokunmanız gerekir; 120 saniye içinde yükleme başlamazsa kendiliğinden kapanır.
- **DOWNLOAD BACKUP / RESTORE BACKUP (`schema: 2`):** ayarları `evboard-backup.json` dosyası olarak indirir ve geri yükler (eski `schema: 1` yedekleri de okunur). Sürüm 5.70'ten beri keyer'in CW metinleri ve hızı ile kendi KiwiSDR alıcılarınız da içindedir; keyer ses kayıtları değildir.
- **Şifreler** (WiFi, MQTT, DMR) panelde gösterilmez, oradan değiştirilemez ve yedeğe girmez; bunlar yalnızca cihazın klavyesinden girilir.
- **Güvenlik:** panel yalnızca bu sayfa açıkken çalışır; sayfadan çıkınca kapanır. Her açılışta PIN değişir, beş yanlış denemede panel kilitlenir (sayfadan çıkıp yeniden girin) ve `Host`/`Origin` CSRF denetimi uygulanır. Bağlantı şifresiz HTTP'dir; yalnızca güvendiğiniz kendi ağınızda kullanın, ortak ağlarda açmayın.
- Sayfa açıkken diğer modlar bekler ve ekran kendiliğinden kapanmaz.

### <a id="accounts-hesaplar"></a>ACCOUNTS (hesaplar, sürüm 5.56)

SETTINGS > **ACCOUNTS**. Giriş bilgisi isteyen her şey tek sayfada; ayarlar silindiğinde (yeniden kurulum, RESET) nerelere yeniden giriş yapılacağını buradan görürsünüz.

| Satır | Ne gösterir | Dokununca |
|---|---|---|
| CALLSIGN | Çağrı işareti; APRS-IS girişi doğrulandıysa `APRS-IS ok` | Çağrı işareti klavyesi. APRS-IS giriş kodu çağrı işaretinden hesaplanır, ayrıca girilmez |
| WIFI | Bağlı ağın adı ya da kayıtlı ağ sayısı | Wi-Fi sayfaları |
| DMR | DMR ID; eksikse hangisi (`DMR ID missing`, `password missing`) | DMR ACCOUNT sayfası |
| MESH | MQTT kullanıcısı; eksikse hangisi | MESH ayarları (sunucu, kullanıcı, parola, kanal anahtarı) |
| DX CLUSTER | Sunucu adresi | DX CLUSTER sayfası (HOST düğmesi orada) |
| SITE | Günlük gönderme kapalıysa `OFF`, açıksa son durum (sürüm 5.74) | [SITE sayfası](#site-projenin-sitesi). İsteğe bağlıdır, eksik sayılmaz |

- Sarı yazı ayarlanmamış demektir, yeşil ayarlı, parlak yeşil bağlı.
- Açılan sayfanın BACK düğmesi yeniden ACCOUNTS'a döner. Aynı sayfalara eski yollarından da girilir; o zaman BACK eski yerine döner.
- SETTINGS'teki kutu eksik sayısını yazar (`TA1ABC, 2 not set`).
- Parolalar bu sayfada gösterilmez ve web yedeğine girmez; sıfırlamadan sonra yeniden girilir. Öteki ayarlar için web panelindeki DOWNLOAD BACKUP / RESTORE BACKUP kullanılabilir.

<table><tr>
<td align="center"><img src="img/manual/accounts.png" width="240" alt="Hesaplar"><br>ACCOUNTS</td>
</tr></table>

### <a id="site-projenin-sitesi"></a>SITE (projenin sitesi, sürüm 5.74)

SETTINGS > ACCOUNTS > **SITE**. Cihazın projenin sitesiyle ilgili ayarları. Hiçbiri zorunlu değildir; cihaz bu sayfaya dokunulmadan da eskisi gibi çalışır.

| Satır | Ne yapar |
|---|---|
| ADDRESS | Sitenin adresi (`https://` olmadan). Boş bırakılırsa projenin kendi sitesi. SITE DATA, WEB RADIO'nun hazır listeleri ve röle listesi de bu adresi kullanır |
| USER / PASSWORD | Cihazın sitedeki hesabı. Sitenin yönetim sayfasında üretilir, yalnızca buradan girilir |
| SEND LOGS | **OFF** (varsayılan), **ERRORS** (yalnızca hata satırları) ya da **ALL** (bütün satırlar) |
| REPEATER LIST | Röle listesinin kaynağı: **GITHUB** (varsayılan) ya da **SITE**. Site cevap vermezse GitHub'dan alınır |

- **TEST** hesabı dener: `account OK` doğru, `wrong user or password` yanlış demektir. Hesap yanlışsa cihaz yeniden denemez, siz ayarı değiştirince başlar.
- Satırlar 5 dakikada bir, hatalar bir dakika içinde gider. Cihaz çökerse son satırlar yeniden açılınca gönderilir.
- **Ne gider:** cihazın seri konsola yazdığı satırlar (bağlantı durumları, indirme sonuçları, bellek, hatalar). **Ne gitmez:** Wi-Fi adları, mesaj metinleri, parolalar, GPS cümleleri, planör verisi. Konumlar yaklaşık 10 km'ye kesilir. OFF iken satırların kopyası da tutulmaz.
- Parola ağdan geçmez, gönderiler onunla imzalanır. Web yedeğine girmez.

<table><tr>
<td align="center"><img src="img/manual/site.png" width="240" alt="Site ayarları"><br>SITE</td>
<td align="center"><img src="img/manual/site_more.png" width="240" alt="Site: yedek"><br>SITE > MORE</td>
</tr></table>

#### <a id="site--more"></a>SITE > MORE: sürüm haberi, yedek, favoriler (sürüm 5.75)

Sitedeki cihaz hesabını (USER / PASSWORD) kullanır; SEND LOGS kapalıyken de çalışır.

| Satır | Ne yapar |
|---|---|
| NEW VERSION NOTICE | **OFF** (varsayılan) / **ON**. Açıkken cihaz günde bir sorar; sitede daha yeni sürüm yazıyorsa HOME'un alt satırında sarı yazıyla gösterir. Kurulum elle yapılır |
| SEND SETTINGS BACKUP | Ayarları siteye yollar. İçinde konum, çağrı işareti ve Wi-Fi adları vardır, parolalar yoktur. Sitede son 5 yedek durur |
| RESTORE SETTINGS | Sitedeki son yedeği alır, iki kez dokunmak gerekir. Buradaki ayarların yerine geçer |
| SEND RADIO FAVORITES | WEB RADIO favorilerini siteye yollar |
| GET RADIO FAVORITES | Sitede sıralanan ya da eklenen listeyi alır, iki kez dokunmak gerekir. Buradaki favorilerin yerine geçer |

Hepsi cihazdan başlar; site cihazda kendiliğinden bir şey değiştiremez. Gelen yedek ve liste yalnızca sitenin imzası tutuyorsa kullanılır. Parolalar yedekte olmadığı için başka bir cihaza yüklerken yeniden girilir.

### <a id="c6-board-yardimci-kart"></a>C6 BOARD (yardımcı kart, sürüm 5.53)

SETTINGS > **C6 BOARD**. [Telsiz](#telsizin-baglanti-semasi) ve [GPS alıcısı](#gps-alicisi-c6da) ikinci bir işlemciye (ESP32-C6-DevKitC-1) bağlanır; bu sayfa iki kart arasındaki bağlantıyı açar ve izler, C6'yı da bu bağlantı üzerinden günceller.

Bağlantı üç teldir (iki kart da 3,3 V):

| HamDeck (ESP32-S3) | | Yardımcı kart (ESP32-C6-DevKitC-1) |
|---|---|---|
| GPIO19 (RX) | ← | GPIO22 (TX) |
| GPIO20 (TX) | → | GPIO23 (RX) |
| GND | — | GND |

1. **C6'ya temel yazılımı yükleyin** (bir kez, C6'nın kendi USB'sinden): Arduino IDE'de depodaki `HamDeckC6` klasörünü açın, kart olarak "ESP32C6 Dev Module" seçin ve yükleyin. C6'nın üstündeki LED mavi yanıp sönüyorsa HamDeck'i arıyordur. Yükleme "No serial data received" hatasıyla durursa C6'daki J5 atlamasına bakın: takılı değilse port görünür ama modül beslenmez.
2. **Telleri bağlayın** (iki kart da kapalıyken).
3. **Bağlantıyı açın:** SETTINGS > C6 BOARD > **LINK OFF** düğmesine dokunun. Birkaç saniye içinde `ONLINE` yazmalı, C6'nın LED'i yeşile dönmelidir.

- Sayfa C6'nın kartını, yazılım ve protokol sürümünü, çalışma süresini, gelen / giden / bozuk çerçeve sayılarını ve C6'nın son günlük satırını gösterir.
- `SEARCHING`: C6'dan yanıt yok (teller, besleme, C6'da yazılım var mı). `PROTOCOL MISMATCH`: iki yazılımın protokol sürümü farklı, C6 güncellenmeli.
- **GPS girişi:** GPIO19 aynı zamanda GPS girişidir. Bağlantı açıkken HamDeck'teki GPS girişi kapanır; GPS alıcısı o zaman C6'ya bağlanır ([GPS alıcısı C6'da](#gps-alicisi-c6da)). Bağlantıyı kapatınca GPS girişi geri gelir.
- Bağlantı varsayılan olarak kapalıdır; kapalıyken hiçbir şey değişmez.

<table><tr>
<td align="center"><img src="img/manual/c6-board.png" width="240" alt="C6 kart bağlantısı"><br>C6 BOARD</td>
</tr></table>

#### <a id="gps-alicisi-c6da"></a>GPS alıcısı C6'da (sürüm 5.55, C6 0.3.0)

Bağlantı açıkken GPS alıcısı HamDeck'e değil C6'ya bağlanır:

| GPS alıcısı | | C6-DevKitC-1 |
|---|---|---|
| TX | → | GPIO10 |
| VCC (3,3 V) | — | 3V3 |
| GND | — | GND |

- C6 alıcının hızını kendisi bulur (9600, 38400, 115200, 4800, 19200, 57600 sırayla denenir) ve sağlama toplamı tutan NMEA cümlelerini HamDeck'e aktarır. Konum, saat, uydu sayısı ve gökyüzü haritası eskisi gibi STATION > GPS sayfasındadır; RECEIVER satırı `ON  C6 IO10  9600 baud` der.
- GPS'i açıp kapatmak yine STATION > GPS sayfasındaki RECEIVER satırındandır. Kapalıyken C6'dan gelen cümleler yok sayılır.
- C6 BOARD sayfasındaki `GPS` satırı C6'nın alıcıdan ne okuduğunu gösterir: hız ve cümle sayısı, ya da `no sentences yet`.
- Bağlantıyı kapatırsanız HamDeck yeniden kendi IO19 girişini dinler.
- **C6'nın konsolu:** C6'da iki tam seri port vardır; biri bağlantıda, öteki GPS'te. Bu yüzden C6'nın USB konsolu GPS'in hızıyla (çoğu alıcıda 9600) yazar. C6'nın günlük satırları ayrıca HamDeck'in konsolunda `C6: ...` diye görünür.

<table><tr>
<td align="center"><img src="img/manual/gps-via-c6.png" width="240" alt="GPS C6 üzerinden"><br>GPS, C6 üzerinden</td>
</tr></table>

#### <a id="hat-uzerinden-ses-sinamasi"></a>Hat üzerinden ses sınaması (sürüm 5.57, C6 0.4.0)

SETTINGS > C6 BOARD > **TEST**. Telsiz daha bağlı değilken iki kart arasındaki ses yolunu ölçer. Ses 16 kHz, 16 bit, 5 ms'lik parçalarla gider.

- **C6 > S3:** C6 on saniye boyunca 1000 Hz sınama tonu yollar; HamDeck hoparlörden çalar (SOUND 0 ise çalmaz ama yine ölçer) ve gelen akışı ölçer.
- **S3 > C6:** HamDeck on saniye ton yollar; C6 ölçer ve sonucu saniyede bir geri bildirir. Bu sınamada verici hiçbir zaman istenmez.
- **LISTEN** (sürüm 5.61, C6 0.5.0): C6'nın IO0 girişine bağlı telsizin sesi HamDeck'in hoparlöründen canlı çalınır. Süre sınırı yoktur; STOP, BACK ya da sayfadan çıkmak durdurur. Yalnızca alımdır, verici hiçbir zaman istenmez. Ses yaklaşık 0,2 saniye geriden gelir. `LEVEL` satırı girişteki ses gerilimini gösterir: `good level` uygun, `quiet` sessiz, `TOO LOUD` kırpılıyor (telsizin sesini kısın). Sürüm 5.64'ten beri ses 20 mV'nin altındayken hoparlör susar ve satırda `speaker muted` yazar: girişteki zayıf ton konuşma yokken duyulmaz. Konuşma gelince kendiliğinden açılır; açılmıyorsa telsizin sesini yükseltin.
- Çalışırken aynı düğme **STOP** olur.

> Telsizin hoparlör çıkışını IO0'a doğrudan bağlamayın: ayırıcı trafo, 1,65 V orta gerilim, 1 kΩ seri direnç ve iki koruma diyodu gerekir ([şema](#telsizin-baglanti-semasi)).

| Satırda | Anlamı |
|---|---|
| `parts` | Gelen parça sayısı (on saniyede yaklaşık 2000) |
| `lost` | Yolda kaybolan parça |
| `dropouts` | 60 ms'lik tamponu olan bir çalıcı kaç kez susardı (parçalar geç geldi) |
| `S3 SERIAL` | HamDeck'in seri sayaçları: `fifo overflow` (donanım tamponu taştı), `buffer full` (okuma gecikti), `queue drops` (ana döngü gecikti). Hepsi 0 olmalı |
| `longest gap` | İki parça arasındaki en uzun süre |
| `buffer low` | Tamponun en dar anı (eksi değer: boşaldı) |
| `tone` | Ölçülen ton frekansı; 1000 Hz olmalı |

`lost 0`, `dropouts 0` ve `tone 1000 Hz` görüyorsanız bağlantı sesi taşıyor demektir. 5.59.0'dan beri bağlantı ana döngüden ayrı okunur ve ses akarken ayarlar flaşa yazılmaz; yine de kayıp ya da kesinti görürseniz `S3 SERIAL` satırındaki üç sayıyı not edin, kaybın nerede olduğunu onlar söyler.

<table><tr>
<td align="center"><img src="img/manual/audio-test.png" width="240" alt="Hat ses sınaması"><br>LINK AUDIO TEST</td>
</tr></table>

#### <a id="radio-telsizle-konusma"></a>RADIO: telsizle konuşma (sürüm 5.65, C6 0.6.0)

HOME > **RADIO** (sürüm 5.66'ya kadar SETTINGS > C6 BOARD içindeydi). C6'ya bağlı telsizin kanalını seçer ve kartın mikrofonundan gönderir. Sayfa açıkken telsiz kendiliğinden dinlenir.

- **< / >:** kanal 1-16. Yazı sarıysa C6 kanalı henüz onaylamamıştır; o sırada gönderilmez. Telsizin kendi kanal anahtarı 1. konumda kalmalıdır. Cihaz yalnızca kanal numarasını bilir, frekansı telsizin programı belirler.
- **Kanal yazısına dokunmak** kanal listesini açar (sürüm 5.68, aşağıda).
- **HOLD TO TALK:** basılı tutarken gönderir, bırakınca keser. Parmak düğmeden kayarsa ya da sayfa değişirse de keser. Tek gönderim en çok 10 saniyedir; süre dolunca `10 s limit reached` yazar, yeniden göndermek için bırakıp tekrar basın.
- **- / + (THRESHOLD, sürüm 5.68):** hoparlör eşiği, 2-150 mV; hazır değer 20 mV. Gelen ses eşiği geçince hoparlör açılır, eşiğin dörtte üçünün altında yarım saniye kalınca susar. Altındaki yazı o anki düzeyi, çubuktaki sarı çizgi eşiği gösterir. Dip ses duyuluyorsa artırın, zayıf konuşmalar kesiliyorsa azaltın. Kayıt (LOG) da bu eşiğe uyar: eşik dip sesin altındaysa hoparlör ve kayıt hiç kapanmaz.
- **- / + (MIC LEVEL):** giden sesin düzeyi, 1-10; KEYER'ın düzeyi de budur. Mikrofonun tizleri biraz açılır bası kesilir ve kısık heceler yükseltilir (5.83.1). Karşı taraf sizi zayıf duyuyorsa artırın, bozuk duyuyorsa azaltın. PCM5102 çıkışında düzey 5.83.2'de (C6 0.8.1) iki katına çıktı: 5 artık eski 10 kadardır. GPIO18 çıkışı değişmedi.
- **TONE** (5.67'ye kadar TEST TONE): açıkken düğme konuşma yerine 800 ve 1300 Hz arasında gidip gelen bir ton ("dilidilidili") gönderir; düzeyi ayarlamak içindir. Sayfadan çıkınca kapanır.
- Bırakınca üst satır neyin gittiğini yazar: deneme tonu ya da mikrofon ve mikrofonun en yüksek düzeyi.
- **LISTEN:** kendiliğinden dinlemeyi açar / kapatır.
- **KEYER:** hafızalı keyer'i doğrudan telsizden gönderir (sürüm 5.68, aşağıda).
- **LOG:** gelen konuşmaların listesi (aşağıda).
- C6'nın LED'i gönderirken kırmızı yanar.

Verici, ses yarım saniye kesilirse ya da HamDeck 2 saniye susarsa C6 tarafından bırakılır. 74HC595'in OE ucu ile 3V3 arasındaki 10 kΩ direnç şarttır: C6 açılırken ve yeniden başlarken vericiyi o kapalı tutar. Bağlantılar ve devrenin nasıl çalıştığı: [Telsizin bağlantı şeması](#telsizin-baglanti-semasi).

> Düğme telsizi gerçekten yayına geçirir. Yayın sizin sorumluluğunuzdadır: çağrı işaretinizi söyleyin, denemeyi yapay yükle ya da düşük güçte yapın.

<table><tr>
<td align="center"><img src="img/manual/radio.png" width="240" alt="Telsiz sayfası"><br>RADIO</td>
<td align="center"><img src="img/manual/radio-tx.png" width="240" alt="Gönderirken"><br>Gönderirken</td>
<td align="center"><img src="img/manual/radio-log.png" width="240" alt="Telsiz kaydı"><br>RADIO LOG</td>
</tr><tr>
<td align="center"><img src="img/manual/radio-channels.png" width="240" alt="Kanal listesi"><br>RADIO CHANNELS</td>
<td align="center"><img src="img/manual/radio-keyer.png" width="240" alt="Telsiz keyer"><br>RADIO KEYER</td>
</tr></table>

#### <a id="telsizin-baglanti-semasi"></a>Telsizin bağlantı şeması

Telsiz C6'ya doğrudan değil, küçük bir arayüz devresiyle bağlanır. Devre TYT-5000 el telsizine göredir. Ses iki trafodan, kanal ve PTT beş optokuplörden geçer; C6 ile telsiz arasında bakır bağlantı yoktur. Başka bir telsizde devrenin mantığı aynıdır, ama tel sırası, mikrofon düzeyi ve kanal tablosu değişebilir.

| C6 ucu | Yön | Nereye gider | Görevi |
|---|---|---|---|
| GPIO0 | ← | T1 trafosu, telsizin hoparlör çıkışı | Gelen ses |
| GPIO18 | → | Süzgeç, T2 trafosu, telsizin mikrofon girişi | Giden ses |
| GPIO19 | → | 74HC595 bacak 14 (SER) | Kanal ve PTT verisi |
| GPIO20 | → | 74HC595 bacak 11 (SRCLK) | Veri saati |
| GPIO21 | → | 74HC595 bacak 12 (RCLK) | Veriyi çıkışlara aktarır |
| GPIO11 | → | 74HC595 bacak 13 (OE) ve 10 kΩ ile 3V3 | Çıkışları açar; açılışta kapalı tutar |
| 3V3 | — | 74HC595 bacak 16 ve 10, R5, R11, D1 | Besleme (5V değil) |
| GND | — | 74HC595 bacak 8 ve C6 tarafındaki bütün GND'ler | Telsizin şasesine **bağlanmaz** |

HamDeck'le C6 arasındaki üç tel [C6 BOARD](#c6-board-yardimci-kart), GPS'in telleri [GPS alıcısı C6'da](#gps-alicisi-c6da) başlığındadır.

**1. Dinleme: telsizin hoparlörü > GPIO0**

![Dinleme devresi](img/manual/radio-schematic-listen-tr.png)

Telsizin sesi R13 ile zayıflatılır ve T1 trafosundan geçer. C6 eksi gerilim okuyamaz; R11 ile R12 sesi 3,3 V'un ortasına, 1,65 V'a oturtur. C15 ile C8 bu orta gerilimi sabit tutar, dip sesi azaltır; C15'in artı bacağı 1,65 V tarafındadır. R14, D1 ve D2 yüksek gerilimde C6'nın girişini korur; C9 ile C16 yüksek frekanslı paraziti süzer. C6 sesi saniyede 16 000 örnek olarak HamDeck'e yollar, hoparlörden HamDeck çalar.

**2. Mikrofon: GPIO18 > telsizin mikrofon girişi**

![Mikrofon devresi](img/manual/radio-schematic-mic-tr.png)

Konuşma HamDeck'in mikrofonundan alınıp C6'ya gelir. GPIO18 sesi çok hızlı darbeler olarak verir; R1, C1, R2 ve C2 bunları yeniden sese çevirir. T2'den sonra R3 ile R4 sesi mikrofon düzeyine, yaklaşık yirmide bire indirir. C4 telsizin mikrofon ucundaki gerilimi devreden ayırır; artı bacağı telsiz tarafındadır. GPIO18 yalnızca gönderirken çalışır.

**Parazit duyuluyorsa: PCM5102 (sürüm 5.83, C6 0.8.0, isteğe bağlı)**

GPIO18'in sesi kartın 3,3 V hattındaki gürültüyü de taşır. PCM5102 modülü sesi kendi temiz beslemesiyle üretir. R2'yi sökün ve modülü bağlayın; C3, T2 ve sonrası aynı kalır.

| PCM5102 | Nereye |
|---|---|
| VIN | C6 5V |
| GND ve SCK | C6 GND |
| BCK | GPIO6 |
| LCK | GPIO7 |
| DIN | GPIO2 |
| R | 470 Ω ile C2 ve C3'ün birleştiği nokta (sökülen R2'nin alt deliği) |
| G (ses toprağı) | C2'nin GND bacağı |

C6 iki kanala da aynı sesi yollar, ama denenen modülde ses yalnızca R'den geldi, L'den gelmedi. R'den ses gelmezse önce köprülere bakın, sonra L'yi deneyin. Modülün arkasındaki köprüler çoğu modülde boş gelir, lehimlenmeleri gerekir: 1 = L, 2 = L, 3 = H, 4 = L. BCK, LCK ve DIN tellerini 10 cm'den kısa tutun. G'yi telsizin MIC − ucuna bağlamayın.

Sonra SETTINGS > C6 BOARD sayfasında **UPDATE C6** ile C6'yı güncelleyin (PCM5102'nin bugünkü ses düzeyi için C6 0.8.1 gerekir) ve **RADIO MIC OUTPUT** düğmesine basıp PCM5102'yi seçin. R2 sökülüyken GPIO18 seçiliyse telsize ses gitmez.

**3. Kanal ve PTT: 74HC595 ve optokuplörler**

![Kanal ve PTT devresi](img/manual/radio-schematic-channel-tr.png)

C6 üç telle 74HC595'e hangi çıkışların açılacağını yazar. Açılan çıkış bir optokuplörün (PC817 ya da EL817) LED'ini yakar, optokuplör de telsiz tarafındaki iki ucu birbirine bağlar. O5 PTT tuşunun yerine geçer. O1 - O4, telsizin kanal anahtarının dört hattını (K1 - K4) ortak uca çeker; C6'nın kullandığı tablo budur:

| Kanal | Ortak uca bağlanan | Kanal | Ortak uca bağlanan |
|---|---|---|---|
| 1 | hiçbiri | 9 | K1 + K3 |
| 2 | K2 | 10 | K1 + K2 + K3 |
| 3 | K2 + K4 | 11 | K1 + K2 + K3 + K4 |
| 4 | K4 | 12 | K1 + K3 + K4 |
| 5 | K3 + K4 | 13 | K1 + K4 |
| 6 | K2 + K3 + K4 | 14 | K1 + K2 + K4 |
| 7 | K2 + K3 | 15 | K1 + K2 |
| 8 | K3 | 16 | K1 |

Telsizin kendi anahtarı 1. konumda, yani dört hat da açıkken bu tablo doğru çalışır. Anahtarı farklı olan telsizde `HamDeckC6.ino` içindeki `CH_TO_MASK` tablosu değiştirilir.

**Gönderirken sırayla ne olur**

1. HOLD TO TALK'a basınca HamDeck mikrofon sesini 5 ms'lik parçalarla C6'ya yollar. Her parçada "gönder" işareti vardır.
2. C6 bağlantının ayakta olduğuna bakar, GPIO18'i açar, 74HC595'in Q4 çıkışıyla PTT'ye basar ve LED'ini kırmızı yakar.
3. Parmağınızı kaldırınca kalan ses çalınır, PTT bırakılır, GPIO18 kapanır.
4. Ses yarım saniye, bağlantı 2 saniye kesilirse ya da süre dolarsa (konuşmada 10, KEYER'da 30 saniye) C6 PTT'yi kendisi bırakır. C6'nın yazılımı takılırsa kart yeniden başlar ve R5 çıkışları kapatır.

**Telsizi bağlamadan önce**

- **R5'i (10 kΩ, OE ile 3V3 arası) atlamayın.** O olmadan C6 açılırken telsiz kendiliğinden göndermeye geçebilir.
- Telsiz bağlı değilken enerji verin: GPIO0'da 1,6 V civarı ölçmelisiniz.
- PTT + ile PTT − arasında kısa devre olmamalı; olursa telsiz sürekli gönderir.
- Optokuplörün 4. bacağı (PTT +, K1 - K4) gerilimi yüksek olan uca gelir. Telsizin tellerini rengine göre değil, ölçerek bulun.
- C6 GND'sini telsizin hoparlör, mikrofon ya da kanal şasesine bağlamayın; trafo ve optokuplörlerin ayırması boşa gider.
- Önce C6 BOARD > TEST > LISTEN ile dinlemeyi, sonra yapay yükle ya da düşük güçte göndermeyi deneyin.

#### <a id="radio-channels-kanal-listesi"></a>RADIO CHANNELS: kanal listesi (sürüm 5.68)

HOME > RADIO > kanal yazısı. On altı kanal, iki sayfa. Satıra dokununca o kanal seçilir ve RADIO sayfasına dönülür. **EDIT** önce adı (en çok 14 karakter), sonra frekansı (MHz) sorar; boş bırakılan alan silinir. Yazılanlar cihazda saklanır ve RADIO sayfasında görünür.

> Frekans yalnızca sizin notunuzdur. Cihaz telsizin kanal anahtarını çevirir; kanalın gerçek frekansı telsizde programlıdır.

#### <a id="radio-keyer-hafizali-keyer-telsizden"></a>RADIO KEYER: hafızalı keyer telsizden (sürüm 5.68, C6 0.7.0)

HOME > RADIO > **KEYER**. TOOLS > KEYER ile aynı beş CW metni ve beş ses kaydı; birinde yaptığınız değişiklik ötekinde de görünür. Fark çıkıştadır: ses hoparlöre değil, C6 üzerinden doğrudan telsize gider ve PTT'ye cihaz basar.

- **Bir hafızaya dokunmak yayını başlatır** (basılı tutmak gerekmez). İleti bitince PTT kendiliğinden bırakılır. Yeniden dokunmak, BACK ya da başka bir sayfaya geçmek hemen durdurur.
- Tek gönderim en çok **30 saniyedir**; sınırı C6 da uygular. Sığmayan ileti hiç gönderilmez, süresi ekranda yazar: metni kısaltın ya da WPM'i artırın.
- CW, FM'de ses tonu olarak gider. PTT'den sonra 0,3 saniye beklenir ki karşı telsizin susturucusu açılsın.
- Bitince telsiz aynı sayfada dinlenir. SOUND kapalı olsa da gönderir.
- C6 yazılımı 0.7.0'dan eskiyse göndermez: SETTINGS > C6 BOARD > UPDATE C6.

#### <a id="radio-log-gelen-konusmalarin-kaydi"></a>RADIO LOG: gelen konuşmaların kaydı (sürüm 5.66)

HOME > RADIO > **LOG**. Telsizden gelen her konuşma bir satırdır: başladığı tarih ve saat, kanal, süre. En yenisi üsttedir.

- **Kayıt kendiliğinden yapılır**, telsiz dinlenirken: RADIO, RADIO LOG ya da C6 BOARD > TEST > LISTEN açıkken. Başka sayfadayken dinlenmez ve kaydedilmez.
- **Dinlemek için satıra dokunun**, durdurmak için yeniden dokunun. Sağında üçgen olan satırların sesi durur: son 10 konuşma. Yer toplam 4 dakika 22 saniyedir; konuşmalar uzunsa daha azı kalır.
- Kayıt çalarken gelen yeni konuşma duyulmaz ama kaydedilir.
- Konuşma, 2,5 saniye ses gelmeyince bitmiş sayılır; daha kısa aralarla konuşanlar aynı satırda kalır. 0,3 saniyeden kısa sesler (tık, mandal) yazılmaz. 2 dakikayı aşan konuşma yeni satırla sürer.
- **Ses cihaz kapanınca silinir.** Günlük satırları (son 200) kalır; telsiz sayfalarından çıkınca, sayfa hep açıksa 10 dakikada bir saklanır.
- **Bilgisayardan ya da telefondan dinleme** (sürüm 5.70): web panelinin **RADIO RECORDINGS** bölümünde aynı liste vardır. **PLAY** konuşmayı tarayıcıda çalar, **WAV** dosya olarak indirir; saklamak istediklerinizi böyle alın. Panel açıkken telsiz dinlenmez.
- Kendi gönderdikleriniz kaydedilmez. Kayıtlar yalnızca siz web panelinden alırsanız cihazdan çıkar.

#### <a id="c6yi-hamdeck-uzerinden-guncelleme"></a>C6'yı HamDeck üzerinden güncelleme (sürüm 5.54)

C6 yazılımı HamDeck'in yazılımının içinde taşınır. HamDeck'e yeni yazılım yükledikten sonra C6'daki sürüm içeridekinden farklıysa SETTINGS kutusunda `update ready` yazar ve C6 BOARD sayfasında **UPDATE C6** düğmesi parlar.

1. **UPDATE C6**'ya dokunun; düğme **CONFIRM?** olur. Altı saniye içinde bir kez daha dokunun. Güncelleme kendiliğinden başlamaz.
2. `C6 UPDATE` satırı yüzdeyi gösterir, altında ilerleme çubuğu dolar; C6'nın LED'i mor yanar. Yaklaşık 300 KB'lik yazılım için beklenen süre 10 saniye dolayındadır (hesap; ölçülmedi).
3. C6 dosyanın özetini (SHA-256) doğrular, yeni yazılımla yeniden başlar ve yeniden tanışır. Satır `DONE: C6 now runs ...` olur.

- **Yarıda kesilirse** (CANCEL, tel çıkması, elektrik) C6'daki eski yazılım yerinde kalır; yeniden deneyebilirsiniz.
- **Özet tutmazsa** C6 dosyayı atar, yeniden başlamaz; satır `FAILED: checksum wrong at the C6` olur.
- **Geri dönüş:** yeni yazılım açıldıktan sonra 90 saniye içinde HamDeck'le tanışamazsa ya da üç kez üst üste tanışamadan açılırsa C6 kendiliğinden önceki yazılıma döner. Bu yüzden güncellemeden hemen sonra bağlantıyı kapatmayın.
- `NEEDS USB`: C6'da ilk yazılım (0.1.0) var; o sürüm bu yolu bilmez. 0.2.0'ı bir kez C6'nın kendi USB'sinden yükleyin, sonrakiler buradan gider.
- `NO C6 FW`: bu yazılımın içinde C6 yazılımı yok.
- `REINSTALL`: sürümler aynı; isterseniz aynı yazılımı yeniden gönderir.

**Geliştiriciler için:** C6 kaynağını değiştirdiyseniz `HamDeckC6` klasörünü derleyin (Arduino IDE: Sketch > Export Compiled Binary) ve depo kökünde `python3 scripts/c6_embed.py HamDeckC6/build/esp32.esp32.esp32c6/HamDeckC6.ino.bin` çalıştırın; `EVBoard_AirRadar/src/c6_fw.h` yenilenir. Sonra HamDeck'in yazılımını derleyip yükleyin.

<table><tr>
<td align="center"><img src="img/manual/c6-update-ready.png" width="240" alt="C6 güncellemesi hazır"><br>Güncelleme hazır</td>
<td align="center"><img src="img/manual/c6-updating.png" width="240" alt="C6 güncelleniyor"><br>Gönderiliyor</td>
<td align="center"><img src="img/manual/c6-update-done.png" width="240" alt="C6 güncellendi"><br>Bitti</td>
</tr></table>

### DISPLAY (SCREEN & LED)

SETTINGS > **DISPLAY** kutusu bu sayfayı açar; sayfanın başlığı SCREEN & LED'dir.

**Arayüz dili (sürüm 5.60):** sayfanın sağ üst köşesindeki **ENGLISH / TÜRKÇE** düğmesi ekran dilini değiştirir; seçim kalıcıdır. Türkçe seçiliyken ekran yazıları ve web paneli Türkçedir (sürüm 5.73). Ülke adları, çağrı işaretleri, birimler, servis adları ve ağdan gelen veriler olduğu gibi kalır. MESH mesajı yazarken ve internet radyosu istasyonu ararken Türkçe Q klavye açılır; çağrı işareti, APRS mesajı, konum adı ve parola alanlarında İngilizce klavye kalır. Bu kılavuz ekran adlarını İngilizce verir; Türkçe arayüzde aynı yerde Türkçe karşılığı durur (BACK = GERİ, SETTINGS = AYARLAR, UPDATE = YENİLE).

<table><tr>
<td align="center"><img src="img/manual/screen-led.png" width="240" alt="Ekran ve LED ayarları"><br>SCREEN & LED</td>
<td align="center"><img src="img/manual/keyboard-tr.png" width="240" alt="Türkçe Q klavye (sürüm 5.73)"><br>Türkçe Q klavye (sürüm 5.73)</td>
</tr></table>

| Satır | Açıklama |
|---|---|
| SCREEN OFF AFTER | Dokunulmadan geçen bu süre sonunda ekran kapanır: NEVER / 1 / 5 / 15 / 30 dk |
| STATUS LED | Kart üzerindeki LED 5 saniyede bir kısa yanar: yeşil = çalışıyor, kırmızı = WiFi yok |
| MESSAGE LED | Okunmamış mesaj varken LED yanıp söner: sarı = APRS, mavi = MESH |
| LED BRIGHTNESS | LOW / MEDIUM / HIGH |
| ROTATION | Ekran yönü; her dokunuş görüntüyü 90 derece çevirir |
| TOUCH TEST | Dokunmatik ekran denemesi |

- **Ekran kapalıyken** görüntü siyahtır ve çizim durur. Radar ve DMR veri çekmeyi bırakır; APRS ve MESH bağlantıları (kendi modlarında ya da STAY CONNECTED açıksa) sürer, mesajlar toplanır.
- **Açmak için** ekrana dokunun ya da BOOT'a basın. Ekran kapandığı sayfada açılır; bu ilk dokunuş bir düğmeye basmış sayılmaz. Kurulu bir uydu uyarısı çalınca ekran kendiliğinden açılır.
- Klavye ve dokunmatik testi açıkken ekran kapanmaz.
- LED ekran açıkken de çalışır. Mesajı okuyunca yanıp sönme durur.
- **Bu kartta ekranın arka ışığı yazılımla kapatılamaz.** Kapalı ekran karanlıkta hafifçe parlar ve güç tasarrufu sınırlıdır.

#### <a id="theme--cycle"></a>THEME & CYCLE (sürüm 5.23)

SETTINGS > DISPLAY sayfasının altındaki **THEME & CYCLE** düğmesiyle açılır (sürüm 5.49'a kadar SETTINGS sayfasında ayrı bir kutuydu).

- **COLOUR THEME:** GREEN (özgün), AMBER, RED (NIGHT) ya da AUTO NIGHT. RED karanlıkta göz kamaştırmayan kırmızı tonlardır: yazılar, radar ve APRS haritası dahil bütün arayüz kırmızıya döner; uyarı ve alarm renkleri daha açık tonlarla ayırt edilir. AUTO NIGHT, konumunuzda güneş batınca RED'e, doğunca GREEN'e kendiliğinden geçer (saat bilinmiyorsa GREEN kalır). SSTV resimleri kendi renklerinde kalır.
- **AUTO CYCLE:** OFF / 15 / 30 / 60 saniye. Açıkken cihaz, altındaki düğmelerle seçtiğiniz sayfalar arasında kendiliğinden dolaşır: CLOCK, PROP, VHF DX, DXC, RADAR, APRS, SAT, MESH.
  - Döngü HOME'dan ya da döngüdeki bir sayfadan başlar. Ayar, klavye, defter gibi başka bir sayfadaysanız sizi oradan almaz.
  - Ekrana dokunmak ya da BOOT'a basmak döngüyü 2 dakika duraklatır.
  - RADAR, APRS, SAT ve MESH adımları modu değiştirir: o modun bağlantısı açılır, öncekininki kapanır (APRS ve MESH'te BACKGROUND ayarı açıksa bağlantı sürer). Yalnızca HAM sayfalarını (ilk dört) seçerseniz mod değişmez.
  - Ekran uykudayken, DMR modunda ve SSTV gönderirken döngü çalışmaz.

<table><tr>
<td align="center"><img src="img/manual/theme-cycle.png" width="240" alt="Tema ve döngü"><br>THEME & CYCLE</td>
<td align="center"><img src="img/manual/theme-red.png" width="240" alt="Kırmızı tema"><br>RED (NIGHT)</td>
<td align="center"><img src="img/manual/theme-radar-red.png" width="240" alt="Kırmızı radar"><br>Radar, kırmızı tema</td>
</tr></table>

#### <a id="look-gorunum"></a>LOOK (görünüm, sürüm 5.78)

THEME & CYCLE sayfasının sağ altındaki **LOOK** düğmesiyle ya da hızlı ayar panelinden açılır. Satıra her dokunuş bir sonraki seçeneğe geçer, sayfanın altındaki örnek hemen değişir. Seçim saklanır.

| Satır | Seçenekler |
|---|---|
| STYLE | FILLED (dolgulu kutu ve düğmeler) / OUTLINE (yalnızca çerçeve) |
| CORNERS | ROUND / SQUARE |
| FONT | MODERN / MONO (eş aralıklı) / CLASSIC (eski piksel yazı) |
| COLOUR THEME | THEME & CYCLE sayfasındaki seçimin aynısı |

Eski görünüm için STYLE'ı OUTLINE, FONT'u CLASSIC yapın. Radar ekranının içindeki yazılar bu ayardan etkilenmez.

<table><tr>
<td align="center"><img src="img/manual/look.png" width="240" alt="Görünüm ayarları"><br>LOOK</td>
<td align="center"><img src="img/manual/look-classic.png" width="240" alt="Eski görünüm"><br>OUTLINE ve CLASSIC</td>
</tr></table>

### SOUND

HOME > SETTINGS > SOUND. Kartın hoparlör bağlantısına bir hoparlör takılı olmalıdır. Satıra dokununca değer değişir ve yeni ses bir kez çalar.

<table><tr>
<td align="center"><img src="img/manual/sound.png" width="240" alt="Ses ayarları"><br>SOUND</td>
</tr></table>

| Satır | Açıklama |
|---|---|
| VOLUME | 1 - 6, ardından MUTED (sessiz). Bu sayfadaki bütün uyarı seslerini etkiler. DMR dinlemesinin ses düzeyi ayrıdır (DMR sayfasındaki - / + düğmeleri) |
| APRS MESSAGE | Yeni APRS mesajının sesi: OFF / DOUBLE (çift) / SINGLE (tek) / TRIPLE (üçlü) |
| MESH MESSAGE | Yeni MESH mesajının sesi; ikisi kulaktan ayırt edilsin diye ayrı seçilir |
| SATELLITE ALARM | Kurulu geçiş uyarısının sesi: ON / OFF. Kapalıyken uyarı yine ekranı açar |
| EMERGENCY ALARM | APRS ve radar (7500/7600/7700) acil durum alarmı ([APRS bölümüne](#acil-durum-alarmi) bakın): OFF / ON / ON + QUIET HRS |
| KEY CLICK | Her dokunuşta kısa bir tık sesi: OFF / ON |
| QUIET HOURS | Sessiz saatler: OFF / 22:00 - 07:00 / 23:00 - 07:00 / 00:00 - 08:00 (yerel saat) |

- **Sessiz saatlerde** mesaj sesleri ve dokunma sesi çalmaz; LED ve ekrandaki sayılar çalışmayı sürdürür. Kurulu uydu uyarısı yine çalar, çünkü onu siz kurdunuz.
- **Gece acil durum alarmı:** **ON** seçiliyken sessiz saatlerde ses vermez (ekran yine açılır, LED kırmızı yanıp söner, SOS görünür); **ON + QUIET HRS** seçiliyken her saatte çalar.
- **MUTED** bu sayfadaki her şeyi susturur; acil durum alarmı da buna dahildir.
- DMR modunda mesaj sesi çalmaz. Sessiz saatler saate bağlıdır; cihaz saati internetten almadan uygulanmaz.
- 5.0'dan geçişte: "ALL MODES + SOUND" seçili bağlantının sesi korunur (DOUBLE); yalnızca "IN ALL MODES" seçili olan sessiz kalır (OFF).

## <a id="4-ucak-radari"></a>4. Uçak radarı

Seçtiğiniz konumun çevresindeki uçakları gösterir. Veri iki gönüllü ADS-B ağından (adsb.fi ve adsb.lol; günlük istek sınırı olan adsb.lol'a 3 dakikada bir, adsb.fi yanıt vermezse her seferinde sorulur) ve isteğe bağlı olarak yerel ağınızdaki `dump1090` / `readsb` alıcısından (`LOCAL ADS-B`) akışlı JSON ayrıştırıcıyla gelir.

<table><tr>
<td align="center"><img src="img/radar.png" width="240" alt="Radar"><br>Radar</td>
<td align="center"><img src="img/aircraft-detail.png" width="240" alt="Uçak ayrıntısı"><br>Uçak ayrıntısı</td>
<td align="center"><img src="img/aircraft-list.png" width="240" alt="Uçak listesi"><br>Uçak listesi</td>
</tr></table>

- **Uçağa dokunmak:** ayrıntı sayfası açılır (tip, tescil, irtifa, hız, rota, squawk, güzergâh).
- **Boş yere dokunmak:** uzaklığa göre sıralı uçak listesi.
- **Veriden düşen uçak** 90 saniye boyunca tahmini konumuyla gösterilir.
- **Harita (sürüm 5.79):** radarın altında kıyılar ve göller (mavi), ülke ve Türkiye il sınırları (yeşil), meydanlar ve pistler görünür. Harita cihazın içindedir, internetten bir şey istemez. RADAR SETTINGS > MAP ile meydanlar ya da haritanın tamamı kapatılır. Çizgiler sadeleştirilmiştir (birkaç yüz metre, uzak ülkelerde birkaç kilometre sapabilir), seyrüseferde kullanılmaz.
- **Yağış (sürüm 5.81.1'den beri hava modelinden, kapalı gelir):** RADAR SETTINGS ikinci sayfasındaki RAIN (FORECAST) açılınca Alman Meteoroloji Servisi'nin (DWD) ICON-EU modelinden, içinde bulunulan saatin yağış tahmini haritanın altında noktalarla görünür: seyrek mavi saatte 2 mm'den az, sık mavi 2 - 5 mm, sarı 5 - 10 mm, kırmızı 10 mm ve üstü. Sol alttaki `RAIN 10-11` tahminin ait olduğu saattir; `---` tahminin alınamadığını, `N/A` bulunduğunuz yerin modelin alanı (Avrupa ve çevresi) dışında kaldığını gösterir. Yalnızca radar ekranı açıkken saatte bir, ayrıca menzil ya da konum değişince indirilir, yaklaşık 2 - 5 kB. **Tahmindir, hava radarı ölçümü değildir:** saatin toplamını yaklaşık 7 km'lik karelerle gösterir; yağış o anda başlamamış ya da geçmiş olabilir, tek bir sağanağın yeri sapabilir. Uyarı yerine kullanmayın.
- **Yıldırım (sürüm 5.81, kapalı gelir):** RADAR SETTINGS ikinci sayfasındaki LIGHTNING (SATELLITE) açılınca Meteosat-12 uydusunun son 30 dakikada gördüğü şimşekler küçük şimşek işaretleriyle görünür: sarı son 15 dakika, yeşil daha eski. Alttaki `LIGHTNING 22:15` son görüntünün saatidir; genellikle 10 - 15 dakika geridedir. `---` görüntünün alınamadığını, `N/A` uydunun bulunduğunuz yeri görmediğini gösterir. Radar açıkken 5 dakikada bir indirilir (veri tasarrufunda 15). Uydu buluttaki ışığı görür: işaret yıldırımın yere düştüğü noktayı göstermez, bazı şimşekler hiç görülmeyebilir. Yakındaki şimşekte ses için: [WEATHER](#weather) > STORM.
- **Güzergâh** gönüllülerin tuttuğu listelerden gelir ve yanlış olabilir; uçağın konumu ve yönüyle bağdaşmayan güzergâh gösterilmez. Sürüm 5.79'dan beri önce VRS listesine, orada yoksa adsbdb'ye sorulur; aktarmalı uçuşta bütün meydanlar yazılır (ör. `DXB > IST > CGN`).
- **Acil durum kodu (sürüm 5.11):** menzildeki bir uçak 7500 (kaçırılma), 7600 (telsiz arızası) ya da 7700 (genel acil durum) yayınlarsa radar onu kırmızı çizer, sol üstte kodu ve çağrı adını yazar, sesli uyarı verir ve LED hızlı kırmızı yanar. Aynı uçak 30 dakikada bir kez öter; uyarı uçağın ayrıntı sayfası açılınca, uçak listeden çıkınca ya da 10 dakika sonra susar. Ayar APRS acil durum alarmıyla ortaktır: SETTINGS > SOUND > EMERGENCY ALARM.
- **AIRPORT WEATHER (MENU, sürüm 5.11):** önce konumunuzun 400 km çevresindeki METAR veren meydanların listesi gelir (sürüm 5.12): ICAO kodu, adı, uzaklığı, rüzgâr, sıcaklık ve uçuş kategorisi; en yakın 20 meydan, 10'arlı iki sayfa (**PAGE**). Meydan listesi günde bir (konum değişince hemen), raporlar sayfa açıkken 10 dakikada bir yenilenir. Bir satıra dokununca o meydanın ayrıntısı açılır; listede olmayan bir meydan için **CODE** ile dört harfli ICAO kodunu girin (ör. EGLL). Ayrıntı sayfası METAR ve TAF'ı gösterir (NOAA Aviation Weather Center, aviationweather.gov); orada **STATION** başka bir kod girmeye, **BACK** listeye dönmeye yarar. Rapor çözülür: rüzgâr (G = hamle), görüş, RVR ve rüzgâr kesmesi (WS), hava olayı, bulutlar, sıcaklık ve çiy noktası, QNH; sağ üstte uçuş kategorisi (VFR / MVFR / IFR / LIFR, ABD sınırlarına göre). **RWY** satırındaki `-` / `+` düğmeleriyle pist yönünü (10° adımlarla) seçerek karşı/arka rüzgâr ve yan rüzgâr bileşenlerini görebilirsiniz. Altta ham TAF, değişim gruplarından bölünmüş olarak yer alır. Sayfa açıkken 10 dakikada bir yenilenir; **UPDATE** en çok dakikada bir. Uçuş planlaması için değildir.

<table><tr>
<td align="center"><img src="img/manual/radar-menu.png" width="240" alt="Radar menüsü"><br>MENU</td>
<td align="center"><img src="img/manual/radar-settings.png" width="240" alt="Radar ayarları"><br>RADAR SETTINGS</td>
<td align="center"><img src="img/manual/radar-metar-list.png" width="240" alt="Çevredeki meydanlar"><br>AIRPORT WEATHER</td>
<td align="center"><img src="img/manual/radar-metar.png" width="240" alt="Meydan hava raporu"><br>Meydan ayrıntısı</td>
</tr></table>

| Ayar | Açıklama |
|---|---|
| RANGE | Radarın menzili |
| LABELS | Uçak etiketlerinin ne kadar süre göründüğü |
| TRAILS | Uçakların arkasındaki izler |
| MAP | Radarın altındaki harita: MAP + AIRPORTS (ilk hâli) / ON (meydansız) / OFF |
| MOTION | Güncellemeler arasında akıcı hareket |
| RAIN (FORECAST) | İkinci sayfada; içinde bulunulan saatin yağış tahmini: ON / OFF (ilk hâli) |
| LIGHTNING (SATELLITE) | İkinci sayfada; uydunun gördüğü şimşekler (sürüm 5.81): ON / OFF (ilk hâli) |
| FILTER | Hızlı uçak süzgeci: ALL / MIL (askeri) / EMG (acil) / LOW<10k / HI>10k |
| LOCAL ADS-B | Yerel ağınızdaki `dump1090` / `readsb` JSON adresi (ör. `http://192.168.1.50/data/aircraft.json`); boşsa yalnızca çevrimiçi ağlar kullanılır |

### <a id="gliders-ve-balloons-planorler-ve-balonlar"></a>GLIDERS ve BALLOONS: planörler ve balonlar (sürüm 5.39)

RADAR MENU > **GLIDERS** ve RADAR MENU > **BALLOONS** (sürüm 5.72'ye kadar tek sayfaydı). Uçak radarına iki hedef türü daha ekler. Her birinin kendi listesi vardır (en çok 12 satır) ve alttaki düğmeyle birinden ötekine geçilir; hedef radar menzilinin içindeyse uçak radarında da kendi simgesiyle görünür (planör: baklava, balon: halka ve altında sepeti) ve dokununca uçaklarla aynı ayrıntı sayfası açılır.

**Planörler** [Open Glider Network](https://www.glidernet.org)'ten gelir (veri ODbL lisanslıdır): planör, çekici uçak, yamaç paraşütü, helikopter gibi FLARM ya da OGN cihazı taşıyan hava araçları. Satırda ad, yükseklik, tırmanma hızı (m/s), uzaklık ve yön yazar.

- **Varsayılan kapalıdır.** Alttaki **OGN ON / OFF** düğmesiyle açılır. Yalnızca RADAR modunda ve GLIDERS sayfası açıkken bağlanır; alan radar menzilidir, en çok 150 km.
- **Gizlilik:** bir hava aracı ancak OGN cihaz veritabanına sorulduktan sonra gösterilir. Sahibi izlenmek istemediğini bildirdiyse hiç gösterilmez. Kayıtlı değilse ya da tanınmak istemediğini bildirdiyse yalnızca türüyle (`GLIDER`, `PARA`, `TOW`...) gösterilir; tescili yazılmaz. Veritabanına ulaşılamazsa hepsi gizli kalır. Üstteki satır kaçının gösterildiğini, kaçının sahibinin seçimiyle gizlendiğini ve kaçına bakıldığını yazar.
- ADS-B'nin zaten gösterdiği bir uçak ikinci kez çizilmez. Planör ayrıntı sayfasında güzergâh sorgusu yapılmaz.
- OGN verisi yalnızca ekranda gösterilir; saklanmaz, başka yere aktarılmaz. İki dakikadır duyulmayan hedef silinir.

**Balonlar** [SondeHub](https://sondehub.org)'dan gelir (veri CC BY-SA 2.0): 300 km içinde, son 3 saatte duyulan meteoroloji radyosondaları ve amatör balonlar. Satırda seri numarası, yükseklik, yükselme (+) ya da alçalma (−) hızı (m/s), uzaklık, yön ve ne kadar önce duyulduğu yazar.

- SondeHub uygulamalardan düzenli sorgu yapmamalarını ister. Bu yüzden **yalnızca UPDATE'e bastığınızda sorulur, en çok 10 dakikada bir**; sayfa açılınca ya da kendiliğinden sorulmaz.
- Gösterilen yer son bilinen yerdir. Balon, duyulduktan sonraki 15 dakika boyunca radarda içi boş simgeyle durur; listede daha eskileri de kalır (yere inmiş bir sondayı aramak için).
- Listedeki yerler son UPDATE'teki yerlerdir; canlı izleme ve iniş tahmini için bir balona dokunun.
- **APRS balonları** (sürüm 5.43): APRS-IS bağlantısı açıkken (APRS modunda ya da APRS SETTINGS > STAY CONNECTED açıksa) duyulan balonlar da listeye ve radara girer: balon simgeli istasyonlar ile adı `-11` ile biten ve yerden en az 300 m yukarıda yükseklik bildirenler. Bunun için yeni bağlantı kurulmaz, süzgeç değişmez; UPDATE'ten sonra da son 3 saatin APRS balonları listede kalır. Durum satırı kaçının APRS'ten geldiğini yazar.

**Bir balonu izlemek** (sürüm 5.40): listede bir balona dokununca sayfası açılır. **TRACK** açılınca cihaz yalnızca o balonu SondeHub'ın canlı akışından izler (SondeHub'ın önerdiği yol; liste yeniden sorulmaz): yükseklik, yükselme ya da alçalma hızı, sürüklenme, size uzaklık ve yön, konum, lokatör ve en son ne zaman duyulduğu saniyeler içinde yenilenir. İzlenen balon listede ve radarda da canlıdır.

- **İniş tahmini:** balon alçalmaya geçince tahmini iniş noktası, size uzaklığı ve kalan süre yazar. Alçalma hızı yere doğru yavaşlatılır, yer yüksekliği olarak ev konumunuzun yüksekliği alınır.
  - **İzlenen balonda** (sürüm 5.41) rüzgâr olarak balonun kendi ölçtükleri kullanılır: cihaz her 500 m'lik katmandaki sürüklenmeyi kaydeder ve alçalırken her katmandan o katmanın rüzgârıyla geçer. Başlık, yere kadar olan yolun yüzde kaçında rüzgârın bilindiğini yazar (`its own winds known for 86% of the way down`). TRACK'i ne kadar erken açarsanız o kadar çok katman ölçülür; geç açıldıysa eksik katmanlarda en yakın ölçülmüş katman kullanılır.
  - Balonun ölçmediği katmanlarda, SondeHub'ın tahmini alındıysa onun **model rüzgârı** kullanılır (sürüm 5.42); başlık ikisinin payını yazar (`winds: own 6%, model 94% of the way down`). İzleme geç açıldığında tahmini düzelten budur.
  - **İzlenmeyen balonda** ve hiç rüzgâr kaydı yokken tahmin kabadır (`ROUGH`): rüzgâr sabit sayılır.
  - Her iki durumda da tahmindir: rüzgâr zamanla değişir, arazi yüksekliği bilinmez. Balon alçaldıkça iyileşir.
- **SondeHub'ın tahmini** (sürüm 5.42): SondeHub her balon için gerçek rüzgâr modeliyle bir uçuş yolu hesaplar. **Yalnızca siz isteyince sorulur:** TRACK'e basınca bir kez ve sayfada tahmin alanına (konum satırlarının altı) dokununca; aynı balon için en çok 5 dakikada bir. Kendiliğinden yenilenmez; sayfa tahminin kaç dakikalık olduğunu yazar.
  - Balon yükselirken tahmin alanında SondeHub'ın tahmini görünür: iniş yeri, size uzaklığı, iniş saati, beklenen patlama yüksekliği ve saati.
  - Balon alçalırken üstte cihazın kendi tahmini (her ölçümde yenilenir), altında tek satırda SondeHub'ınki durur. İkisi ayrışırsa cihazınki daha yenidir; SondeHub'ınki istendiği andaki hâlidir.
  - Radarda beyaz noktalar SondeHub'ın tahmini yolu, beyaz kare ve `SH` tahmini iniş yeridir. GRAPH'ta aynı yol beyaz noktalarla çizilir.
  - En alttaki ipucu satırı durumu yazar: soruluyor, ne zaman yeniden sorulabileceği, hata numarası ya da "bu balon için tahmin yok".
- **Ölçümler ve hava profili** (sürüm 5.43): **AIR** satırı sondanın sıcaklık, nem, basınç ve pil ölçümlerini gösterir (her sonda hepsini göndermez). GRAPH açıkken grafiğe dokununca **AIR PROFILE** açılır: 6000 m'nin altında ölçülen sıcaklık ve çiy noktası (solda) ile M eğrisi (sağda). M'nin yükseklikle azaldığı katman VHF/UHF için **kanal (duct)** demektir; sayfa tabanını, tavanını ve gücünü (dM) yazar, eğride kırmızı çizer. Kanal yoksa en dik gradyanı yazar (standart hava -40 N/km, kanal -157'nin altı). Sonuç 6 saat boyunca [OPENINGS](#9-ham-radio) sayfasında not olarak da durur.
  - Bu, balonun geçtiği yerdeki tek bir sondajdır. Alt katmanlar için balonu yere yakınken izliyor olmanız gerekir. Kanalın hangi bantları taşıyacağı hesaplanmaz.
- **Durum satırı** (sürüm 5.43): izleme sürerken HOME ekranının altında ve radarın alt kenarında tek satır durur: `W4200001 DOWN 49298ft, lands 47km ENE 26min` gibi. Başka bir sayfadayken balona bakmak için.
- **Sesli uyarı:** yükselirken izlenen balon patlayınca bir kez; tahmini iniş 100 km içindeyse bir kez; alçalırken sinyali iki dakika kesilince (yere inmiş sayılır) bir kez. Sinyal kesildikten sonra sayfa son duyulan yeri ve "muhtemelen indiği" noktayı gösterir.
- **Sinyal kesilirse** (sürüm 5.51.1): alçalırken iki dakika konum gelmezse durum satırı `SIGNAL LOST at <yükseklik>` olur. `DOWN?` (yere inmiş sayılır, sesli uyarı) ancak akış bağlıyken ve son yükseklikten o hızla yere inecek kadar süre geçtikten sonra denir; bağlantı kopukluğu "indi" sayılmaz.
- **Radarda iz** (sürüm 5.41): TRACK açıkken uçak radarında balonun izi çizilir: yükseliş mavi, alçalış sarı; patladığı yerde beyaz çarpı ve `BURST`; tahmini iniş yerinde sarı nişan ve `LANDING` (sinyal kesilince `DOWN?`), son yerden oraya kesik çizgi.
- **GRAPH** (sürüm 5.41): yükseklik-zaman eğrisi (mavi yükseliş, sarı alçalış, kesik çizgi yere kadar tahmin, çarpı patlama). Altında en yüksek nokta ve saati, ortalama yükselme ve alçalma hızı, karşılaştığı en güçlü rüzgâr ve rüzgâr kaydının kapsadığı yükseklik aralığı yazar. Kayıt TRACK'i açtığınız andan başlar; TRACK kapatılınca grafikte kalır, yeni bir izleme başlayınca ya da cihaz kapanınca silinir.
- **MAP QR:** son duyulan yerin QR kodu; telefonun kamerasıyla okutunca harita o noktada açılır. Koda dokununca cihazın iniş tahminine, sonra (alındıysa) SondeHub'ın tahminine, sonra yeniden son yere geçer.
- Akış koparsa bir dakika sonra yeniden bağlanır; art arda beş hata olursa TRACK kendiliğinden kapanır. DMR modunda akış bekletilir. Aynı anda tek balon izlenir, izleme en çok 6 saat sürer.

<table><tr>
<td align="center"><img src="img/manual/sonde-track.png" width="240" alt="Balon izleme"><br>balon izleme</td>
<td align="center"><img src="img/manual/sonde-qr.png" width="240" alt="Harita QR kodu"><br>MAP QR</td>
</tr><tr>
<td align="center"><img src="img/manual/sonde-graph.png" width="240" alt="Balonun uçuş grafiği"><br>GRAPH</td>
<td align="center"><img src="img/manual/radar-balloon-track.png" width="240" alt="Radarda balonun izi"><br>radarda iz, patlama ve tahmini iniş</td>
</tr><tr>
<td align="center"><img src="img/manual/sonde-sh-prediction.png" width="240" alt="SondeHub'ın tahmini"><br>yükselen balonda SondeHub'ın tahmini</td>
<td align="center"><img src="img/manual/sonde-graph-sh.png" width="240" alt="Grafikte SondeHub'ın tahmini yolu"><br>GRAPH: beyaz noktalar SondeHub'ın tahmini</td>
</tr><tr>
<td align="center"><img src="img/manual/sonde-air-profile.png" width="240" alt="Hava profili ve kanal"><br>AIR PROFILE: kırmızı katman kanal</td>
<td align="center"><img src="img/manual/air-xtra-aprs.png" width="240" alt="Listede APRS balonları"><br>listede APRS'ten duyulan balonlar</td>
</tr></table>

<table><tr>
<td align="center"><img src="img/manual/air-xtra.png" width="240" alt="Planörler"><br>GLIDERS</td>
<td align="center"><img src="img/manual/balloons.png" width="240" alt="Balonlar"><br>BALLOONS</td>
</tr><tr>
<td align="center"><img src="img/manual/radar-gliders.png" width="240" alt="Radarda planörler"><br>radarda planörler</td>
<td align="center"><img src="img/manual/glider-detail.png" width="240" alt="Planör ayrıntısı"><br>ayrıntı</td>
</tr></table>

## <a id="5-aprs-haritasi"></a>5. APRS haritası

OpenStreetMap haritası üzerinde çevrenizdeki APRS istasyonlarını gösterir. Çağrı işareti girilmişse cihaz APRS-IS ağına bağlanır. İstasyonlar yayın yaptıkça belirir; harita başta boştur.

| Düğme | İşlev |
|---|---|
| HOME | Açılış ekranına dönüş |
| `-` / `+` | Uzaklaştırma / yakınlaştırma |
| `^ v < >` / `CENTER` | Haritayı dokunarak kaydırma (kenar oklarıyla); kaydırıldığında sarı `CENTER` düğmesi konuma geri ortalar |
| MENU | APRS menüsü |
| LIST | İstasyon listesi |
| Zarf | Mesajlar; okunmamış mesaj varsa sarıya döner |

<img src="img/manual/aprs-map.png" width="240" alt="Harita görünümü"><br>Harita görünümü. Harita: © OpenStreetMap katkıcıları.

- **İstasyona dokunmak:** ayrıntı (son duyulma, uzaklık, hız, yorum; hava istasyonlarında sıcaklık, rüzgâr, nem, basınç, 1 saatlik / 24 saatlik / gece yarısı yağış). Konumsuz `_` hava durumu paketleri de bilinen istasyonlara işlenir.
- **Hava grafiği:** hava istasyonunun sayfasında **GRAPH** düğmesi vardır. Cihazın dinlediği süre boyunca (en çok 24 saat) sıcaklığı, basıncı ve rüzgârı (hamleler nokta olarak) gösterir. En çok 8 hava istasyonu için 10 dakikada bir nokta saklanır; yalnızca APRS bağlıyken birikir (STAY CONNECTED başka modlarda da sürdürür). Geçmiş FFat'ta (`/wx.dat`) atomik (`.tmp` + `rename`) olarak saklanır, kapanınca silinmez; son 24 saat tutulur. Noktalar yalnızca saat kuruluyken eklenir (internet ya da GPS saati). Dosya ekran uykudayken ya da en geç iki saatte bir yazılır; kapanmadan hemen önceki en çok iki saatlik kısım kaybolabilir. İkiden az nokta varsa sayfada "Collecting data" yazar.

<img src="img/manual/aprs-wx-graph.png" width="240" alt="Hava grafiği"><br>Hava grafiği
- **Harita karoları** bir kez indirilir ve cihazda saklanır. Bellek dolunca cihaz, kendi konumunuzun ve o an baktığınız yerin dışındaki karoları silerek yer açar. DATA SAVER açıkken ya da OSM hız sınırında (HTTP 429) haritada açıklayıcı sarı uyarı şeridi görünür.

<table><tr>
<td align="center"><img src="img/aprs-station-list.png" width="240" alt="İstasyon listesi"><br>İstasyon listesi</td>
<td align="center"><img src="img/aprs-weather-station.png" width="240" alt="Hava istasyonu"><br>Hava istasyonu</td>
<td align="center"><img src="img/manual/aprs-menu.png" width="240" alt="APRS menüsü"><br>MENU</td>
</tr></table>

### <a id="acil-durum-alarmi"></a>Acil durum alarmı

APRS'te bir istasyon konumunu Mic-E "Emergency" durumuyla gönderirse (el telsizlerindeki acil durum seçeneği) cihaz uyarı verir: ekran kapalıysa açılır, LED hızlı kırmızı yanıp söner, hoparlörden dört ton çalar; ana menüde APRS kutusunda ve sayfaların sol üst köşesinde **SOS** ve çağrı işareti görünür, harita durum satırı kırmızıya döner. İstasyonun sayfasını açınca ya da 10 dakika sonra uyarı susar; aynı istasyon için yarım saat içinde yeniden çalmaz.

<img src="img/manual/aprs-emergency.png" width="240" alt="Acil durum bildiren istasyon">

- Yalnızca haritanın kapsadığı bölgedeki istasyonlar duyulur.
- Deneme amaçlı gönderilen paketler de alarmı çaldırır. Kapatmak ya da sessiz saatlerde çalıp çalmayacağını seçmek için: HOME > SETTINGS > SOUND > EMERGENCY ALARM.
- Bu bir bilgilendirmedir; gerçek bir acil durumda yetkili kurumlara haber verin.

### <a id="aprs-ayarlari"></a>APRS ayarları

MENU > APRS SETTINGS (iki sayfa; `<` ve `>` ile geçilir).

<table><tr>
<td align="center"><img src="img/manual/aprs-settings.png" width="240" alt="APRS ayarları"><br>APRS SETTINGS</td>
<td align="center"><img src="img/aprs-beacon.png" width="240" alt="Konum bildirme"><br>BEACON</td>
</tr></table>

| Satır | Açıklama |
|---|---|
| BEACON | Konum bildirme ayarları (aşağıda) |
| MAP BRIGHTNESS | Haritanın parlaklığı |
| CALLSIGN LABELS | İstasyonların yanında çağrı işareti |
| RF LINKS ON MAP | Haritada doğrudan radyo bağlantılarının renkli çizgileri (bkz. [NETWORK > RF LINKS](#rf-links)) |
| SITE DATA | Projenin sitesinden veri alma (sürüm 5.62; varsayılan **OFF**, ayarların 2. sayfasında). Bkz. [SITE DATA](#site-data-siteden-gelen-veriler) |
| KEEP STATIONS | Duyulmayan istasyonun haritada kalma süresi |
| STAY CONNECTED | APRS bağlantısını başka modlarda da açık tutar (OFF / IN ALL MODES); ayrıntısı [MESH bölümünde](#8b-mesh-meshtastic) |
| APRS SERVER | APRS-IS sunucu adresi (varsayılan `rotate.aprs2.net`; değişince yeniden bağlanır) |
| PORT | APRS-IS port numarası (varsayılan `14580`) |
| CLEAR MESSAGES | NVS'te saklanan APRS mesajlarını siler; ikinci dokunuş onaylar |
| CLEAR MAP CACHE | Yalnızca FFat'taki harita karolarını siler; NVS'teki APRS mesajları ile FFat'ta atomik (`.tmp` + `rename`) olarak tutulan görüşme defteri, MESH mesaj/düğümleri, hava geçmişi ve 24 resimli SSTV galerisi korunur. Dosya bölümü açılamıyorsa "STORAGE ERROR" yazar ve hiçbir şey silinmez; bölümü yalnızca FACTORY RESET biçimlendirir. Doluluk oranını gösterir; ikinci dokunuş onaylar |

### <a id="site-data-siteden-gelen-veriler"></a>SITE DATA: siteden gelen veriler (sürüm 5.62)

Projenin sitesi (hamdeck.serkantan.com.tr) Türkiye'nin APRS trafiğini sürekli dinler. `APRS SETTINGS > SITE DATA` açılınca cihaz oradan üç şey alır:

- **Harita hemen dolar.** APRS'e girince çevrenizdeki en yakın 100 istasyon, gerçek yaşlarıyla haritaya ve listeye gelir. İstasyon canlı duyulunca kayıt canlı paketinkiyle değişir. Yalnızca siteden bilinen istasyonun sayfasında LAST HEARD satırında `(site)` yazar. Siteden gelen kayıt uyarı (FRIENDS, PROXIMITY, acil durum) çalmaz.
- **TRAIL.** İstasyon sayfasına bu düğme eklenir: harita istasyonu ortalar ve son 24 saatte izlediği yol pembe çizgiyle çizilir. Altındaki yazı nokta sayısı ve süredir (`TA6SST-9 45 pts 6h`). CENTER izi kapatır.
- **MY PACKETS** sayfasının üstünde son 7 günde sizi radyodan duyanlar ve **FARTHEST**, yani sizi aktarıcısız duyan en uzak istasyon görünür. Beyaz satırlar doğrudan, yeşiller aktarıcı üzerinden. Çağrı işaretiniz ve haritada görülen öteki SSID'leriniz (en çok üç ad) sorulur.

**Ne gider:** ayar kapalıyken hiçbir şey. Açıkken harita için yaklaşık 1 km'ye yuvarlanmış konumunuz ve yarıçap, TRAIL'de baktığınız istasyonun adı, MY PACKETS'te çağrı işaretiniz. Şifre gitmez.

**Site yanıt vermezse** cihaz eskisi gibi canlı APRS-IS'ten çalışır; ayar satırında `ON, no answer` yazar ve cihaz artan aralıklarla yeniden dener.

### Konum bildirme (BEACON)

Varsayılan olarak **kapalıdır**. Açarsanız konumunuz APRS ağına gönderilir; bu bilgi herkese açıktır ve arşivlenir. Konum varsayılan olarak 1–2 km belirsizlikle gönderilir. Sayfada simge, gönderme aralığı, yorum ve durum yazısı ayarlanır; SEND NOW ile elle gönderilir.

### <a id="rf-decoder-internetsiz-aprs"></a>RF DECODER: internetsiz APRS (sürüm 5.22)

APRS haritasında MENU > **RF DECODER** kutusu. Telsizinizi 144.800 MHz FM'e ayarlayıp hoparlörünü kartın mikrofonuna yaklaştırın; kart 1200 baud AFSK paket sesini çözer ve duyduğu APRS paketlerini listeler. İnternet gerekmez.

- Her satırda gönderen, yol (kullanılmış aktarıcı `*` ile), konum bildiriyorsa size uzaklığı, yaşı ve paketin metni. Son altı paket görünür.
- Konum bildiren istasyonlar APRS haritasına ve istasyon listesine de eklenir.
- Üstteki çubuk ses düzeyidir. Sarıya dönüyorsa ses fazla: telsizin sesini kısın ya da **GAIN** ile mikrofon kazancını düşürün. Çubuk hiç kıpırdamıyorsa sesi açın.
- **damaged** sayacı, ses duyulduğu halde sağlama toplamı tutmayan paketleri sayar; sürekli artıyorsa ses düzeyini ve telsizin susturucusunu (squelch açık olsun) deneyin.
- Yalnızca dinler: kart hiçbir şey göndermez, duyduklarını APRS-IS'e aktarmaz, mesajlara onay yollamaz.
- Hoparlör yerine telsizin kulaklık çıkışından kabloyla beslemek daha temiz sonuç verir; kartın mikrofon girişine uygun düzeyi siz ayarlamalısınız.

<table><tr>
<td align="center"><img src="img/manual/aprs-rf.png" width="240" alt="APRS RF çözücü"><br>RF DECODER</td>
</tr></table>

### <a id="network-aprs-agi"></a>NETWORK: APRS ağı (sürüm 5.29)

APRS haritasında MENU > **NETWORK** kutusu, APRS paketlerinden çıkarılan ağ bilgilerini toplar. Sayfa açıkken APRS-IS bağlantısı kurulur.

| Kutu | Ne gösterir |
|---|---|
| RF LINKS | Kim kimi doğrudan duydu ([aşağıda](#rf-links) anlatılıyor) |
| DIGIPEATERS | Aktarıcılar ve geçitler: son saatte taşıdıkları paket, doğrudan duydukları istasyon sayısı, en uzun bağlantı, son duyulma. Bir saatten uzun susan `SILENT` olarak sarı yazılır. Üstte paketlerin kaç aktarıcıdan geçtiği. Satıra dokununca o istasyonun bağlantıları |
| MY PACKETS | Çağrı işaretinizden (her SSID) radyoyla çıkan paketlerin yolu: gönderen > aktarıcılar > geçit. Cihazın internetten gönderdikleri görünmez |
| FREQUENCIES | APRS paketinde frekans bildiren röle ve istasyonlar (frekans, kayma, ton), yakından uzağa. Satıra dokununca istasyon sayfası |
| BULLETINS | Herkese gönderilen duyurular (BLN...), en yenisi üstte. Göndericisi haritanızdaki alanda ya da sizinle aynı ülkeden olanlar gösterilir |
| TELEMETRY | Telemetri gönderen istasyonlar (akü voltajı, sıcaklık gibi). Satıra dokununca beş kanal ve son ölçümlerin grafiği |
| ALERTS | İki uyarı: [FRIENDS](#friends-arkadas-uyarisi) (seçtiğiniz çağrı işaretleri duyulunca) ve oradaki düğmeyle açılan [PROXIMITY](#proximity-yaklasma-alarmi) (herhangi bir istasyon konumunuza yaklaşınca) |

İstasyon sayfasında da yeni satırlar çıkar: **PHG** (güç, anten yüksekliği, kazanç ve beklenen menzil; düz arazi için kaba tahmin), **FREQUENCY** ve **TELEMETRY** (dokununca grafik sayfası). Haritada hareketli istasyonların önünde beyaz çizgi ve halka, hız ve yönden hesaplanan şu anki tahmini yeridir; RF LINKS katmanı açıkken PHG bildiren istasyonların kapsama dairesi çizilir; çağrı işareti yazıları açıkken hava istasyonlarının sıcaklığı yazar. RF LINKS listesindeki `xPHG` sütunu, bağlantının iki ucun beklenen menzilinin kaç katı olduğunu gösterir.

<table><tr>
<td align="center"><img src="img/manual/aprs-network.png" width="220" alt="NETWORK"><br>NETWORK</td>
<td align="center"><img src="img/manual/aprs-digipeaters.png" width="220" alt="Aktarıcılar"><br>DIGIPEATERS</td>
<td align="center"><img src="img/manual/aprs-telemetry.png" width="220" alt="Telemetri"><br>TELEMETRY</td>
</tr></table>

### <a id="rf-links"></a>RF LINKS: kim kimi doğrudan duyuyor (sürüm 5.28)

APRS haritasında MENU > NETWORK > **RF LINKS** kutusu, APRS paketlerinin yolundan **kimin kimi doğrudan radyoyla duyduğunu** çıkarır ve son 60 dakikanın bağlantılarını uzaktan yakına listeler: gönderen, duyan, gönderenin lokatörü, yön (duyan istasyondan), uzaklık, kaç dakika önce ve paket sayısı. Uzaklık kutusunun rengi yeşilden (yakın) sarıya, turuncuya ve kırmızıya (400 km üstü) gider. Bölgenizdeki olağan aktarıcı ağı yeşil-sarı görünür; çizgiler uzayıp turuncu-kırmızıya dönüyorsa VHF'te açılım (tropo) vardır.

- Bir çağrı işaretine dokununca yalnızca o istasyon gösterilir: `hears` duyduğu, `is heard by` onu duyan istasyonlardır; yön o istasyondan verilir. **ALL** hepsine döner.
- APRS haritasında bir istasyona dokunduğunuzda, çağrı işareti röle listesinde kayıtlıysa (ör. `YM6KTK-3` → `YM6KTK`) sayfanın üstünde rölenin frekansı, kayması ve tonu da yazar (`RPT 145.7875 -0.6 T88.5`).
- **ON MAP** bağlantıları APRS haritasına renkli çizgi olarak çizer ve haritayı açar. Katmanı `APRS SETTINGS > RF LINKS ON MAP` ile kapatırsınız.
- Sayfa açıkken APRS-IS'e bağlanılır. Görülen alan APRS haritasının çevresidir; haritayı uzaklaştırırsanız daha geniş alan izlenir. Bir istasyonun bağlantısı ancak konum paketi duyulduktan sonra çizilebilir.
- Sınırlar: adını yola yazmayan aktarıcıların (WIDE1 gibi) atlamaları bilinemez, bunlar atlanır. HF APRS geçitleri uzun bağlantı gibi görünebilir.

<table><tr>
<td align="center"><img src="img/manual/rf-links.png" width="240" alt="RF bağlantıları"><br>RF LINKS</td>
<td align="center"><img src="img/manual/rf-links-map.png" width="240" alt="Haritada RF bağlantıları"><br>ON MAP</td>
</tr></table>

### <a id="friends-arkadas-uyarisi"></a>FRIENDS: arkadaş uyarısı (sürüm 5.31)

MENU > NETWORK > ALERTS, **FRIENDS** sayfasını açar (sürüm 5.49; önceden kendi kutusu vardı). Sayfa en çok 8 çağrı işaretini izler. Biri APRS'te duyulunca (ilk kez ya da 30 dakika sustuktan sonra) cihaz kısa bir ses çalar, ekran kapalıysa açar ve kimin duyulduğunu gösterir.

- Boş satıra dokunup çağrı işaretini yazın. `TA1ABC` her SSID'yi (TA1ABC-7, TA1ABC-9...) kapsar; `TA1ABC-9` yalnızca o SSID'yi. Satırın sağındaki `X` siler.
- Her satırda son duyulma, uzaklık ve yön, nereden duyulduğu (`radio, gate ...`: bir geçit radyodan duydu; `internet`; `heard by this device (RF DECODER)`) ve hangi SSID ile duyulduğu yazar. Son 30 dakikada duyulanlar mavi. Satıra dokununca istasyon sayfası açılır.
- Uyarı görünür: başlıklı sayfaların sol üst köşesinde `FRIEND TA1ABC-7`, HOME'da APRS kutusunda `FRIEND`, APRS haritasının alt durum satırında uzaklık ve yön; haritada listedeki istasyonların çevresinde mavi çift halka. Yazı, FRIENDS sayfasını ya da o istasyonun sayfasını açınca veya 10 dakika sonra kalkar.
- **ALERT:** `SOUND` (ses ve ekranı uyandırma), `SILENT` (yalnızca ekranda), `OFF`. Ses düzeyi ve sessiz saatler SETTINGS > SOUND'daki gibidir.
- APRS modu dışında da çalışması için **APRS SETTINGS > STAY CONNECTED** açık olmalı. RF DECODER açıkken mikrofondan çözülen paketler de sayılır. Bu cihazın kendi çağrı işaretiyle gönderdiği paket uyarı vermez.
- Liste web panelinde (APRS FRIEND ALERT) de düzenlenir ve yedeğe girer. Son duyulma bilgisi cihaz kapanınca silinir.

<table><tr>
<td align="center"><img src="img/manual/aprs-friends.png" width="220" alt="Arkadaş uyarısı"><br>FRIENDS</td>
<td align="center"><img src="img/manual/aprs-friend-badge.png" width="220" alt="Köşedeki uyarı"><br>köşedeki uyarı</td>
</tr></table>

### <a id="proximity-yaklasma-alarmi"></a>PROXIMITY: yaklaşma alarmı (sürüm 5.33)

MENU > NETWORK > ALERTS > **PROXIMITY** (sürüm 5.49'dan beri FRIENDS sayfasındaki düğme) listede olsun olmasın, herhangi bir istasyon konumunuza ayarladığınız uzaklıktan daha yakına **girince** uyarır.

- **RADIUS:** 1, 2, 5 (varsayılan), 10, 20 ya da 50 km. **REPEAT AFTER:** aynı istasyon bu kadar süre geçmeden yeniden uyarmaz (10, 30, 60, 120 dakika); sınırda gidip gelen konumlar için. **MOVING ONLY:** açıkken yalnızca hız bildiren ve 5 km/h ve üstünde giden istasyonlar sayılır. **ALERT:** OFF (varsayılan), SOUND (ses + ekranı uyandırır), SILENT (yalnızca ekranda). Satıra dokununca değer değişir ve saklanır.
- "Girmek": istasyonun bir önceki bilinen yeri dışarıdaydı, şimdi içeride. İlk kez görülen bir istasyon içerideyse yalnızca hareket ediyorsa uyarır; böylece çevrenizdeki sabit aktarıcılar, geçitler ve ev istasyonları cihaz açılınca uyarı yağdırmaz.
- Kendi çağrı işaretiniz (her SSID'si), nesneler ve öğeler hiç sayılmaz.
- Uyarı görünür: başlıklı sayfaların sol üst köşesinde `NEAR TA1ABC-9`, APRS haritasının durum satırında uzaklık, yön ve hız. Yazı PROXIMITY sayfasını ya da o istasyonun sayfasını açınca veya 10 dakika sonra kalkar. Sayfanın altında son beş uyarı listelenir; satıra dokununca istasyon sayfası açılır.
- APRS modu dışında çalışması için APRS SETTINGS > STAY CONNECTED açık olmalı. RF DECODER'ın çözdüğü paketler de sayılır. Ses düzeyi ve sessiz saatler SETTINGS > SOUND'daki gibidir. Uyarı kapalıyken hiçbir istasyon izlenmez.

<table><tr>
<td align="center"><img src="img/manual/aprs-proximity.png" width="220" alt="Yaklaşma alarmı"><br>PROXIMITY</td>
</tr></table>

## <a id="6-aprs-mesajlari"></a>6. APRS mesajları

Haritadaki zarf simgesi ya da MENU > MESSAGES. Son 35 mesaj cihazın NVS belleğinde saklanır ve kapanınca silinmez.

<table><tr>
<td align="center"><img src="img/manual/aprs-messages.png" width="240" alt="Mesaj listesi"><br>Mesaj listesi</td>
<td align="center"><img src="img/manual/aprs-message-view.png" width="240" alt="Mesaj sayfası"><br>Mesaj sayfası</td>
</tr></table>

- **Mesaja dokunmak:** metnin tamamı büyük yazıyla açılır. REPLY o istasyona yazar, DELETE mesajı siler.
- **Giden mesajın durumu:**

| Yazı | Anlamı |
|---|---|
| queued | Sırada, henüz gönderilmedi |
| sent 2/4, no ack | Gönderildi, alındı cevabı bekleniyor (dört kez denenir) |
| delivered | Karşı istasyon aldığını bildirdi |
| NO ACK | Dört denemede de cevap gelmedi |
| REJECTED | Karşı istasyon reddetti |

"delivered" yalnızca karşı istasyon o anda ağa bağlıysa ve mesaj alabiliyorsa çıkar. Kendi çağrı işaretinize mesaj gönderemezsiniz.

### Yeni mesaj

NEW'e basınca önce alıcı, sonra metin seçilir.

<table><tr>
<td align="center"><img src="img/manual/aprs-quick-stations.png" width="240" alt="Hızlı alıcılar"><br>1. Alıcı</td>
<td align="center"><img src="img/manual/aprs-quick-texts.png" width="240" alt="Hızlı metinler"><br>2. Metin</td>
</tr></table>

- **Hazır alıcıya dokunmak** onu seçer. TYPE CALLSIGN ile klavyeden yazılır.
- **Hazır metne dokunmak** klavyeyi o metinle açar; OK gönderir, isterseniz önce düzeltirsiniz. TYPE TEXT boş klavye açar.
- **Boş satıra dokunmak** yeni alıcı ya da metin ekler. **X** satırı siler.
- **Ön ek:** alıcıya, her mesajın başına konacak bir yazı tanımlanabilir. APRS–WhatsApp geçidi (WTSAPP) için bu `@takmaad ` biçimindedir (sondaki boşluk korunur). Geçidin kullanımı için [wtsapp.org](https://wtsapp.org) sayfasına bakın.
- Mesaj en çok 64 karakterdir (ön ek dahil) ve yalnızca ASCII harfler içerir.

## 7. DMR izleme

BrandMeister ağında, seçtiğiniz konuşma gruplarında o an kimin konuştuğunu ve son konuşmaları gösterir. LISTEN ile görüşmeler hoparlörden dinlenir (aşağıda).

<table><tr>
<td align="center"><img src="img/manual/dmr.png" width="240" alt="DMR izleme"><br>DMR izleme</td>
<td align="center"><img src="img/manual/dmr-settings.png" width="240" alt="DMR ayarları"><br>GROUPS</td>
</tr></table>

- **Üst kutu (sürüm 5.13):** dinlenen konuşma grubu (ör. TG 28642) ve yalnızca o grupta konuşan: çağrı işareti, adı, ülkesi, konuşma süresi. Kimse konuşmuyorsa o grupta son konuşan ve saati.
- **Liste:** izlenen bütün gruplardaki son 35 konuşma; dinlenen grubun satırları beyaz (konuşuyorsa sarı), diğerleri yeşil. CC sütunu ülke kodudur; DMR numarasının başındaki ülke kodundan bulunur.
- **Grup seçme:** listede bir satıra dokununca o satırın grubu dinlenmeye başlar (seçim saklanır). Ses her zaman tek gruptan gelir; iki grubun sesi karışmaz.
- **Sayfa değiştirme:** listenin üstündeki **<** ve **>** düğmeleri.
- **GROUPS:** listede hangi grupların görüneceği. TURKEY (286…) açıkken 286 ile başlayan bütün gruplar izlenir; ayrıca beş grup numarası girilebilir.
- **LISTEN** dinlenen grubun sesini hoparlörden çalar. Cihaz BrandMeister'a DMR numaranız ve hotspot şifrenizle (GROUPS > ACCOUNT) girer; ses DMR'ın kendi kodeğiyle (AMBE+2) gelir ve cihazda yazılımla çözülür (`mbelib-neo` tam Golay C0+C1 hata gizleme ve 8 → 16 kHz **11-tap half-band FIR** yükseltme). **VOL- / VOL+** ses düzeyini ayarlar.
- **REPLAY / STOP:** son duyulan DMR konuşmasının son 12 saniyesi PSRAM'de tutulur; **REPLAY** düğmesi o konuşmayı tekrar çalar, **STOP** durdurur.
- Çözücü açık kaynaklıdır (OpenDMR / `mbelib-neo`) ve telsize göre biraz daha metalik duyulur. Cihaz yalnızca dinler, yayın yapmaz.
- Her konuşmanın sonunda seri monitörde çözmenin ne kadar sürdüğü yazar (`DMR ses: konusma cozuldu ...`); paket başına 60 ms'nin altında kalmalıdır. Kart yetişemezse sayfada "decoding too slow" yazar.

Bu mod sürekli veri çeker (yaklaşık saatte 25 MB).

## 8. Uydular

Sekiz yerleşik amatör uydu (ISS, SO-50, AO-91, PO-101, AO-123, CAS-3H, RS-44, FO-29) ve isteğe bağlı 2 özel NORAD `CATNR` uydusunun konumunuzdan görülen 48 saatlik geçişlerini gösterir. Yörünge verisi CelesTrak'tan 12 saatte bir alınır (ya da listedeki **REF TLE** düğmesiyle elle yenilenir) ve cihazda saklanır; hesap cihazda yapılır. İlk açılışta hesap birkaç saniye ile yarım dakika arası sürebilir.

<table><tr>
<td align="center"><img src="img/manual/sat-passes.png" width="240" alt="Geçiş listesi"><br>Geçiş listesi</td>
<td align="center"><img src="img/manual/sat-satellite.png" width="240" alt="Uydu sayfası"><br>Uydu sayfası</td>
<td align="center"><img src="img/manual/sat-pass.png" width="240" alt="Geçiş sayfası"><br>Geçiş sayfası</td>
</tr></table>

- **Geçiş listesi:** bütün uyduların geçişleri zamana göre tek listede. Sütunlar: uydu, gün, doğuş saati, en yüksek açı, süre, kalan süre (aktif geçişte `IN PROGRESS`), Güneş/Gölge (`SUN` / `ECL`) göstergesi. Yüksek geçişler (40° üstü) sarı yazılır; el telsiziyle en kolay olanlar bunlardır. Alttaki **REF TLE** düğmesi yörünge verisini elle yeniler.
- **Satıra dokunmak:** o uydunun sayfası. Dinleme ve gönderme frekansı, ton, uydunun şu anki yönü ve sıradaki geçişleri.
- **Geçişe dokunmak:** geçiş sayfası.
  - Gökyüzü çizimi: ortası tepe noktası, dış halka ufuk, kuzey yukarıda. Dolu nokta doğuş, boş halka batış; geçiş sürerken sarı nokta uydunun o anki yeridir.
  - Doğuş, en yüksek nokta ve batış saatleri, yönleri ve Güneş/Gölge (`SUN` / `ECL`) durumu.
  - Frekanslar: geçişten önce doğuştaki ve batıştaki Doppler kaymalı değerler; geçiş sürerken o an ayarlanacak frekans.
  - **ALARM:** o geçiş için hoparlörden sesli uyarı kurar (doğuştan önce ve doğuş anında). En çok 6 uyarı NVS'te kalıcı olarak saklanır ve cihaz kapanıp açıldığında korunur (dolduğunda "ALARMS FULL (6/6)" uyarısı verir).

**MAP (uydu haritası):** uydu sayfasında şu anki yeri gösteren kutuya (`MAP >`) ya da geçiş sayfasında gökyüzü çizimine dokununca açılır. Dünya haritasında uydunun yeri (güneşteyse sarı, gölgedeyse mavi), **kapsama alanı** (sarı çizgi: uydunun o an ufkun üstünde göründüğü bölge; çizginin içindeki istasyonlar birbirini uydu üzerinden duyabilir), yaklaşık bir turluk yer izi (beyaz) ve seçili geçişin parçası (kalın sarı) görünür. Geçiş sayfasından açıldıysa geçişin en yüksek anını gösterir; **SHOW NOW / SHOW PEAK** ile şu an ile o an arasında geçilir.

- **DX LOC (karşı istasyon):** görüşmek istediğiniz istasyonun lokatörünü yazın (ör. `IO91`). Haritada mavi eşkenar dörtgenle işaretlenir. **BOTH 22:16:28-22:19:08 2:40** satırı o geçişte ikinizin de uyduyu gördüğü süredir; altında karşı istasyonun uyduyu en çok kaç derece yüksekte göreceği yazar. **NEXT ...** listedeki ilk ortak geçiştir; dokununca o geçişin sayfası açılır. **TOO FAR** iki yerin bu uydu için fazla uzak olduğunu gösterir. Hesap düz ufka (0°) göredir; dağlar, binalar ve karşı istasyonun yüksekliği sayılmaz, bu yüzden sürenin başı ve sonu gerçekte biraz daha kısa olabilir. Boş bırakıp OK derseniz karşı istasyon silinir.
- Geçiş sayfasındaki gökyüzü çiziminde turuncu halka, ufkun üstündeyse **Güneş'in** yeridir. **CTCSS** tonu gönderme frekansının yanında yazar.

<img src="img/manual/sat-map.png" width="240" alt="Uydu haritası">

**DOPPLER düğmesi** (geçiş sayfasında) adım tablosunu açar. Seçilen adıma göre (`5 / 2.5 / 1 kHz` ya da RS-44 / FO-29 gibi doğrusal transponder'lar için 100 Hz `LINEAR` kipi) geçiş boyunca dinleme ve gönderme frekansının hangi saatte hangi adıma geçeceğini verir; geçiş sürerken geçerli satır sarı gösterilir. Üstte uydunun o anki yönü (AZ, pusula yönüyle) ve ufuktan yüksekliği (EL) büyük yazılır; anteni oraya çevirirsiniz.

<img src="img/manual/sat-doppler.png" width="240" alt="Doppler adım tablosu">

Cihaz bir uydunun o an açık olup olmadığını bilmez; yalnızca gökyüzündeki yerini ve güneş ışığında olup olmadığını hesaplar. Bazı uydular programla ya da yalnızca güneş ışığında çalışır; bu notlar uydu sayfasında yazar.

### <a id="uydu-ayarlari"></a>Uydu ayarları

MENU > SATELLITE SETTINGS.

<table><tr>
<td align="center"><img src="img/manual/sat-settings.png" width="240" alt="Uydu ayarları"><br>SATELLITE SETTINGS</td>
<td align="center"><img src="img/manual/sat-pick.png" width="240" alt="Uydu seçimi"><br>SATELLITES</td>
</tr></table>

| Satır | Açıklama |
|---|---|
| LOWEST PASS SHOWN | En yüksek noktası bu açının altında kalan geçişler listelenmez (5, 10, 20, 30°) |
| ALARM | Uyarının doğuştan kaç dakika önce çalacağı (1, 2, 5) |
| DOPPLER STEP | Doppler tablosu adımı: `5 kHz` / `2.5 kHz` / `1 kHz` / `LINEAR` (100 Hz, SSB/CW doğrusal uydular için) |
| SATELLITES | İzlenecek uydular. RS-44 ve FO-29 için SSB/CW telsiz gerekir; FM el telsizi kullanıyorsanız kapatabilirsiniz |
| CUSTOM SAT 1 / 2 | En çok 2 özel uydu için NORAD katalog numarası (`CATNR`; web panelinden de ayarlanır). Ad, frekanslar ve CTCSS tonu web panelinden girilir |
| PASS CALCULATION | Geçiş listesinin hesaplanma yöntemi. `FAST` (başlangıç ayarı): kısa süren hesap. `PRECISE`: her adımda tam hesap yapan önceki yöntem; kartta yaklaşık 30 saniye sürer. Saatler en çok bir iki saniye, en yüksek açı en çok 0,1° kadar ayrılır. Satıra dokununca liste yeniden hesaplanır |

## 8b. MESH (Meshtastic)

Meshtastic düğümlerinin MQTT sunucusuna aktardığı trafiği gösterir ve aynı yoldan mesaj gönderir; ek donanım gerekmez. Varsayılan sunucu TA Mesh topluluk sunucusudur (`mqtt.tamesh.org`), ancak standart şifreli Meshtastic sunucularıyla da (`mqtt.meshtastic.org`) çalışır.

**Kurulum:** MENU > MESH SETTINGS (iki sayfa) altında USER NAME ve PASSWORD satırlarına ağın üyelik sayfasından aldığınız bilgileri girin (TA Mesh sunucusu üyelik ister; hesapsız bağlantı yalnızca SERVER satırına kendi girdiğiniz başka bir sunucuda denenir). SERVER, PORT (`1883`), TLS (`8883`), ROOT TOPIC, CHANNEL ve PSK buradan ayarlanır.

<table><tr>
<td align="center"><img src="img/manual/mesh-messages.png" width="240" alt="Mesh mesajları"><br>Mesajlar</td>
<td align="center"><img src="img/manual/mesh-nodes.png" width="240" alt="Düğümler"><br>NODES</td>
<td align="center"><img src="img/manual/mesh-node.png" width="240" alt="Düğüm ayrıntısı"><br>Düğüm ayrıntısı</td>
</tr><tr>
<td align="center"><img src="img/manual/mesh-map.png" width="240" alt="Düğüm haritası"><br>MAP (yakın görünüm)</td>
<td align="center"><img src="img/manual/mesh-settings.png" width="240" alt="Mesh ayarları"><br>MESH SETTINGS</td>
</tr></table>

- **Ana ekran:** kanal mesajları, yeniden eskiye. Satırın başında gönderenin ve alıcının kısa adı yazar (ALL: herkese). Mesaja dokununca metnin tamamı açılır. Bir mesaja yanıt olarak yazılanların başında `[re AD]` görünür; mesajın sayfasında hangi mesaja yanıt olduğu da yazar. Emoji tepkileri ayrı satır açmaz, tepki verilen mesajın adının yanında durur (`(+1) x2`: iki tepki, sonuncusu beğeni). Mesaj sayfasının altında mesajın MQTT geçidine kaç atlamayla ulaştığı yazar (bildirilmişse).
- **NODES:** duyulan düğümler, en son duyulandan başlayarak. Dokununca ayrıntı: konum, size uzaklığı, locator, pil, sıcaklık, geçitteki sinyal değeri.
- **Üstteki durum satırı:** bağlantı durumu, paket ve düğüm sayısı. "login refused" görürseniz kullanıcı adını ve şifreyi kontrol edin.
- **MAP:** konum bildiren düğümler Türkiye haritasında (konumunuz Türkiye sınırları dışındaysa otomatik olarak merkezli bölgesel enlem/boylam ızgara haritasına geçer). Haritaya dokununca o bölge büyür; düğüme dokununca ayrıntısı açılır, kenara dokunmak haritayı kaydırır.
- **Şifreleme (AES-CTR PSK), TLS ve port:** MESH SETTINGS altındaki **PSK PRESET** satırı şifresiz (`NONE`, TA Mesh) ile varsayılan Meshtastic anahtarı (`AQ==`) arasında tek dokunuşla geçer; **PSK** satırına özel 128-bit veya 256-bit Base64 kanal anahtarı girebilirsiniz. **TLS** açıldığında bağlantı şifreli MQTT'ye geçer (port otomatik 1883 ↔ 8883 değişir, **PORT** ile özelleştirilebilir).
- **WRITE TO CHANNEL:** kanala mesaj yazar (en çok 64 karakter). Mesaj sayfasındaki **REPLY (DIRECT)** yalnızca o düğüme yazar. Kendi mesajlarınız listede "ME" olarak görünür.
- **Mesaj ulaştı mı:** REPLY (DIRECT) ile gönderdiğiniz mesaj alıcı düğümden onay ister. Listede adın yerinde durumu yazar: **waiting** (bekleniyor), **DELIVERED** (alıcı düğüm onayladı), **NO ACK** (iki dakikada onay gelmedi), **FAILED** (ağ hata bildirdi). Kanala (ALL) yazılan mesajlar için ağ onay göndermez; bu mesajların radyoya çıkıp çıkmadığı cihazdan görülemez.

<img src="img/manual/mesh-delivered.png" width="240" alt="Doğrudan mesajın durumu">

- **SHARE POSITION (konum paylaşımı):** MESH SETTINGS altındadır, varsayılan **OFF**. Satıra dokundukça OFF > APPROX. 3 km > EXACT sırasıyla değişir. Açıkken, MESH modunda bağlandıktan 30 sn sonra ve ardından 15 dakikada bir, ortak LOCATION ayarındaki konum ağa yayınlanır. APPROX. seçeneğinde konum yaklaşık 3 km'lik bir ızgara noktasına yuvarlanır. Yayınlanan konum ağdaki herkese ve MQTT'yi dinleyen harita sitelerine açıktır; ev adresinizi göstermek istemiyorsanız APPROX. kullanın.
- **Ağdaki davranış:** cihaz, size doğrudan yazılan mesajlara alındı onayı gönderir, adınızı ya da konumunuzu soran düğümlere yanıt verir (konum yalnızca paylaşım açıksa). Konum paylaşımı açıkken ağ haritaları için harita raporu da yayınlanır; haritada duyarlık en çok yaklaşık 700 m'dir.
- **STAY CONNECTED (arka planda bağlı kal):** MESH SETTINGS ve APRS SETTINGS altında ayrı ayrı bulunur, varsayılan **OFF**. Kapalıyken moddan çıkınca bağlantı kapanır ve o sırada gelen mesajlar kaçar. Satıra dokununca OFF ile IN ALL MODES arasında değişir. Yeni mesajın sesi HOME > SETTINGS > SOUND altında seçilir. **IN ALL MODES** seçilince bağlantı DMR dahil bütün modlarda ve ekran kapalıyken de açık kalır; mesajlar toplanır, APRS beacon ve MESH konum yayını sürer. Yalnızca DMR modunda iç bellek azalırsa DMR modundan çıkana kadar bekletilir (seri monitörde yazar). Yeni mesaj gelince ana menüde ilgili kutuda "2 NEW" gibi bir sayı, diğer sayfalarda sol üst köşede "APRS 2" / "MESH 2" görünür. Bağlantı açık ve yeni mesaj yokken ana menüde "ON" yazar.

<img src="img/manual/home-new-messages.png" width="240" alt="Ana menüde yeni mesaj sayısı">

- **PACKET LOG (paket günlüğü):** MENU > PACKET LOG, ağdan gelen son 60 paketi yeniden eskiye listeler: gönderen, alıcı, paket türü (TEXT, POSITION, NODE INFO, TELEMETRY, ENCRYPTED...) ve varsa paketi duyan geçitteki sinyal (dB) ile geçide kadar atlama sayısı (hop). Ağın canlı olup olmadığını görmek için kullanışlıdır.

<img src="img/manual/mesh-packets.png" width="240" alt="Paket günlüğü">

- **Mesajlar ve düğümler saklanır:** son 40 mesaj (`/meshmsg.dat`) ve 80 düğüm (`/mesh.dat`) FFat dosya belleğine yazılır, cihaz kapanıp açılınca geri gelir. Yeni mesajlar sayfa değişirken dosyanın sonuna eklenir; düğümler en çok 15 dakikada bir yazılır. FACTORY RESET bu kaydı da siler; CLEAR MAP CACHE silmez.
- **Gönderme nasıl çalışır:** cihaz ağda çağrı işaretinizle sanal bir düğüm olarak görünür. Mesaj MQTT sunucusuna gider; radyoya çıkması, bir geçit düğümünün onu aktarmasına bağlıdır. Göndermek için kanal adı (MESH SETTINGS > CHANNEL) ve şifreli ağlarda PSK anahtarı ağdakiyle aynı olmalıdır.
- Yalnızca MQTT'ye aktarılan trafik görünür; doğru PSK anahtarı girilmeyen şifreli kanalların içeriği okunamaz.

## 9. HAM RADIO

HOME > HAM RADIO. Sekiz kutu: BAND PLAN, REPEATERS, PROPAGATION, DX & LOG (DX CLUSTER, POTA, LOGBOOK, PREFIX, KIWISDR), ON AIR (çevrimler, yarışmalar, kısa dalga yayınları), TOOLS, EMERGENCY (frekanslar ve depremler) ve WEB RADIO (internet radyosu, sürüm 5.69). Bir yarışma ya da çevrim sürerken ON AIR kutusu, son bir saatte deprem uyarısı olduysa EMERGENCY kutusu sarı yanar. İstasyon saati HOME ekranındaki STATION kutusundadır. Aşağıdaki başlıklar sayfaları anlatır; her sayfanın yeri [menü ağacındadır](#menu-agaci).

<table><tr>
<td align="center"><img src="img/manual/ham-menu.png" width="240" alt="HAM RADIO menüsü"><br>HAM RADIO</td>
<td align="center"><img src="img/manual/dx-menu.png" width="240" alt="DX & LOG menüsü"><br>DX &amp; LOG</td>
</tr></table>

### CLOCK

HOME > STATION ile açılır; BACK ile HOME ekranına dönülür. Altta BACK'in solunda **WEATHER** ([hava tahmini](#weather)), sağında **GPS** düğmesi vardır (sürüm 5.49).

UTC ve yerel saat, çağrı işareti, Maidenhead locator, gün doğumu ve batımı, gece-gündüz çizgili dünya haritası. Haritada sarı nokta güneşin tam tepede olduğu yer, artı işareti sizin konumunuzdur.

Haritanın altındaki satırda hava durumu yazar (sürüm 5.32; WiFi gerekir); dokununca WEATHER sayfası açılır, BACK saate döner. Yıldırım tahmini varsa satır sarı olur.

<table><tr>
<td align="center"><img src="img/manual/ham-clock.png" width="240" alt="İstasyon saati"><br>STATION CLOCK</td>
</tr></table>

- **ISS ve günün bilgisi** (sürüm 5.46): haritada ISS'in yeri ve önündeki bir turluk yer izi görünür (uydu öğeleri SATELLITES sayfalarından geldiyse); ISS ufkunuzun üstündeyken simge sarıdır. Güneş satırının altındaki şerit saatte bir değişen kısa bir bilgi gösterir; tek sayılı dakikalarda, varsa, süren ya da yaklaşan çevrimi ve yarışmayı hatırlatır (CONTESTS sayfasında indirilmiş listelerden).

### <a id="weather"></a>WEATHER: hava tahmini ve uyarılar (sürüm 5.32)

HOME > STATION sayfasındaki **WEATHER** düğmesi ya da saat haritasının altındaki hava satırı açar (sürüm 5.49'a kadar PROPAGATION altındaydı). Sayfa, ev konumunuz için [Open-Meteo](https://open-meteo.com) tahminini gösterir.

- **Üstte:** şimdiki sıcaklık ve durum, hissedilen sıcaklık, nem, deniz seviyesine indirgenmiş basınç, rüzgâr (yönüyle) ve hamle.
- **NEXT HOURS:** önümüzdeki 24 saat, 3 saat arayla: yerel saat, simge, sıcaklık ve yağış olasılığı (mavi).
- **DAYS:** bugün ve sonraki üç gün: durum, en kuvvetli rüzgâr, en düşük / en yüksek sıcaklık, yağış olasılığı.
- Rüzgâr SETTINGS > UNITS'teki hız birimiyle yazar (`km / m / km/h` takımında km/h, ötekilerde kt).
- Tahmin bu sayfa, HOME ya da STATION CLOCK açıkken ya da yıldırım uyarısı açıkken 30 dakikada bir yenilenir (DATA SAVER işaretli ağda 90 dakikada bir); hata olursa 10 dakika sonra yeniden denenir ve son tahmin ekranda kalır. HOME ekranının alt satırında da kısa hava yazısı çıkar (ör. `12 C overcast`).

**Yıldırım uyarısı:** tahminde şimdi ya da önümüzdeki bir saat içinde gök gürültülü fırtına varsa (hava kodu 95, dolu ile 96 / 99) sayfanın üstünde sarı şerit çıkar (`THUNDERSTORM IN ~36 MIN`, dolu varsa `STORM + HAIL`), saat sayfasındaki hava satırı sarı olur, HOME'un en alt satırında ve STATION sayfasında `THUNDERSTORM FORECAST - do not touch the antenna or its cables` yazar. (Sürüm 5.51.1'e kadar "disconnect antennas" yazıyordu; fırtına başladıktan sonra anten ya da kablo sökmek tehlikelidir, yıldırım kablodan gelebilir.)

- **STORM** düğmesi: **OFF** (varsayılan), **SOUND** (ses + ekranı uyandırır, başlıklı sayfaların köşesinde `STORM`), **SILENT** (ses yok, köşede `STORM`). Ses düzeyi ve sessiz saatler SETTINGS > SOUND'daki gibidir.
- Uyarı açıkken tahmin, sayfa kapalıyken de 30 dakikada bir alınır. Bir fırtına için bir kez çalar; tahminde fırtına kalmayınca yeniden kurulur. Üç saatten eski tahmin uyarı vermez.
- Bu bir **tahmindir**, yıldırım ölçümü değildir: hava modelinin saatlik verisine dayanır, yerel bir fırtınayı geç ya da hiç göstermeyebilir. Anteni ayırma kararını yalnızca buna bırakmayın; anteni fırtına gelmeden önce ayırın, fırtına sırasında antene ve kablolarına dokunmayın.

**Rüzgâr, yağış ve don uyarısı** (sürüm 5.77): **WARN** düğmesi **OFF** (varsayılan), **SOUND** ya da **SILENT**. Açıkken önümüzdeki 24 saatin tahmininde aşağıdakiler varsa bu sayfada ve HOME'un alt satırında, başlayacağı saatle yazar:

| Uyarı | Ölçüt |
|---|---|
| WIND | rüzgâr hamlesi 60 km/h ve üstü |
| RAIN / SNOW | bir saatte 10 mm ya da 24 saatte 30 mm ve üstü (kar için de su karşılığı mm) |
| FROST | sıcaklık 0 °C'ye iniyor (şu an sıfırın üstündeyken) |

Her tür için bir kez çalar, 12 saatten önce yinelenmez. **Resmî uyarı değildir:** ölçütler bu projenindir ve Open-Meteo tahmininden hesaplanır. Resmî uyarılar için [Meteoroloji Genel Müdürlüğü](https://www.mgm.gov.tr)'ne bakın.

**Görülen şimşek** (sürüm 5.81): STORM açıkken cihaz, Meteosat-12 uydusunun şimşek görüntülerine de bakar (arka planda 10 dakikada bir, veri tasarrufunda 15; DMR modunda bakmaz). 50 km içinde şimşek görülmüşse ses verir (SOUND), WEATHER'ın üstünde `LIGHTNING 27km NW, 16 min ago`, HOME'un alt satırında ve saat sayfasında `LIGHTNING SEEN ...` yazar. Aynı fırtına için bir kez çalar; 50 km içinde şimşek görülmeyip eski görüntüler düşünce (son şimşekten yaklaşık 45 dakika sonra) yeniden kurulur. Görüntü 10 - 15 dakika geriden gelir, **erken uyarı değildir**; 50 km bu projenin seçimidir.

**MORE** (sürüm 5.81): sağ üstteki düğme ayrıntıları açar, BACK tahmine döner.

| Satır | Anlamı |
|---|---|
| LIGHTNING (SATELLITE) | son 30 dakikada görülen şimşek: uzaklık, yön, kaç dakika önce (500 km içinde) |
| DEW POINT, CLOUD COVER, VISIBILITY | şimdiki çiy noktası, bulut ve görüş |
| LOWEST VISIBILITY, SNOWFALL, STORM ENERGY | önümüzdeki 24 saatin en düşük görüşü, toplam karı ve en yüksek fırtına enerjisi (CAPE) |
| AIR QUALITY, PM2.5 / PM10, DESERT DUST | Avrupa hava kalitesi endeksi (0 iyi, 100 üstü aşırı kötü), ince toz ve çöl tozu |

Dikkat edilecek değerler turuncu yazar (görüş 1 km altı, kar 1 cm ve üstü, CAPE 1000 J/kg ve üstü, endeks 60 üstü). Değerler yalnızca bu sayfa açıkken, 30 dakikada bir alınır; hava kalitesi [Open-Meteo](https://open-meteo.com) üzerinden Copernicus CAMS tahminidir, ölçüm değildir.

<table><tr>
<td align="center"><img src="img/manual/weather.png" width="240" alt="Hava durumu"><br>WEATHER</td>
<td align="center"><img src="img/manual/weather-storm.png" width="240" alt="Yıldırım uyarısı"><br>Yıldırım uyarısı</td>
<td align="center"><img src="img/manual/weather-warn.png" width="240" alt="Tahminden hava uyarısı"><br>Hava uyarısı</td>
</tr><tr>
<td align="center"><img src="img/manual/weather-more.png" width="240" alt="MORE"><br>WEATHER > MORE</td>
<td align="center"><img src="img/manual/radar-lightning.png" width="240" alt="LIGHTNING"><br>Radarda yıldırım</td>
<td align="center"><img src="img/manual/ham-clock.png" width="240" alt="İstasyon saati"><br>STATION CLOCK'ta hava satırı</td>
</tr></table>

### BEACONS

HAM RADIO > PROPAGATION > BEACONS (sürüm 5.49'dan beri).

18 NCDXF/IARU işaret istasyonu, her birinin size uzaklığı ve yönü. Her istasyon beş bantta (14.100, 18.110, 21.150, 24.930, 28.200 MHz) sırayla 10'ar saniye yayın yapar; o an yayında olanlar sarı satırda, bandıyla birlikte gösterilir. Çizelge UTC saatine bağlıdır; bir istasyonun gerçekten yayında olup olmadığını cihaz bilemez.

<table><tr>
<td align="center"><img src="img/manual/ham-beacons.png" width="240" alt="İşaret istasyonları"><br>BEACONS</td>
</tr></table>


### BAND PLAN

15 bandın planı:

- **2200 m – 10 m ve 6 m:** IARU Bölge 1 planı. Kaynaklar: IARU R1 HF Band Plan (2020) ve IARU R1 VHF Handbook v10.03 (50 MHz). Bunlar tavsiyedir; ne kullanabileceğinizi BTK tahsisleri ve lisans sınıfınız belirler.
- **2 m ve 70 cm:** Türkiye VHF (144–146 MHz) ve UHF (430–440 MHz) planı, kanallarıyla. Kaynak: TA3UFS Fırat Soygül'ün [Türkiye Amatör Radyo Bandı Planı](https://github.com/firatsoygul/TurkiyeAmatorRadyoBandiPlani) (v2024.02.28). Bağlayıcı olan yürürlükteki mevzuattır.

Kullanım:

- Üstteki < > bir önceki ya da sonraki banda geçer. Ortadaki bant adına dokununca 15 bandın düğmeleri açılır; birine dokunarak doğrudan o banda gidilir.
- HF bölümlerinde CW, dar dijital modlar, SSB, işaret vericiler ayrı renklerle gösterilir. Ayrıntıda o aralıktaki bilinen frekanslar listelenir: QRP merkezleri, FT8, dijital ses, SSTV, acil durum merkezleri (örneğin 3.760 ve 7.110 MHz Bölge 1, 14.300 MHz küresel).
- Renkli çubuğa ya da listedeki bir satıra dokununca o bölümün ayrıntısı açılır: kullanım, modlar, en çok bant genişliği, güç sınırları.
- 2 m ve 70 cm'de röle bölümlerinde kanallar dinleme ve gönderme frekansıyla, simplex bölümlerinde kanallar ve çağrı frekansları listelenir.

<table><tr>
<td align="center"><img src="img/manual/ham-band-plan.png" width="240" alt="Bant planı"><br>BAND PLAN</td>
<td align="center"><img src="img/manual/ham-band-segment.png" width="240" alt="Bölüm ayrıntısı"><br>Röle çıkış kanalları</td>
</tr><tr>
<td align="center"><img src="img/manual/ham-band-pick.png" width="240" alt="Bant seçici"><br>Bant seçici</td>
<td align="center"><img src="img/manual/ham-band-80m.png" width="240" alt="80 m"><br>80 m (IARU Bölge 1)</td>
</tr></table>

### REPEATERS

Röle listesi, konumunuza en yakından başlayarak. Varsayılan Türkiye listesi bu depodaki [`Code/repeaters.csv`](../Code/repeaters.csv) dosyasından indirilir (637 doğrulanmış kayıt), cihazda saklanır ve haftada bir kendiliğinden yenilenir. Liste istenirse projenin sitesinden de alınabilir ([SITE](#site-projenin-sitesi) > REPEATER LIST, sürüm 5.74). Türkiye dışındaki ya da kendi derlediğiniz bir röle listesini web panelindeki **CUSTOM REPEATER CSV** bölümünden yükleyebilirsiniz (en çok 256 KB; **RESET DEFAULT** varsayılana döner).

<table><tr>
<td align="center"><img src="img/manual/rpt-list.png" width="240" alt="Röle listesi"><br>Liste</td>
<td align="center"><img src="img/manual/rpt-detail.png" width="240" alt="Röle ayrıntısı"><br>Ayrıntı</td>
<td align="center"><img src="img/manual/rpt-own.png" width="240" alt="Elle eklenen röle"><br>Elle eklenen röle (mavi)</td>
</tr></table>

| Düğme | İşlev |
|---|---|
| MAP | Türkiye haritası |
| BAND | Süzgeç: hepsi / VHF / UHF |
| MODE | Süzgeç: hepsi / FM / dijital (D-STAR dahil) / APRS / EchoLink / CROSS |
| UPDATE | Listeyi şimdi indir |
| ADD | Kendi rölenizi ekleyin (`MY LIST`, en çok 12 kayıt) |

- **Satıra dokunmak:** ayrıntı. Dinleme ve gönderme frekansı (el telsizine göre), kayma (3 ondalığa kadar), ton ve ton yönü, mod, DMR renk kodu / zaman dilimi / numarası, varsa röle yüksekliği (`alt`), durum, işleten, uzaklık ve yön.
- **ON MAP** (ayrıntı sayfasında): APRS haritasını o röleyi ortalayarak açar.
- **PATH** (ayrıntı sayfasında): bulunduğunuz yerle röle arasındaki arazi profili, görüş hattı ve bağlantı bütçesi. Aşağıya bakın.
- **`~` işaretli uzaklık:** listede o rölenin konumu yoktur; uzaklık il merkezine göredir.
- **ADD (`MY LIST`):** ad, dinleme frekansı ve ton sorulur. Gönderme frekansı standart kaymadan hesaplanır (VHF −0,6 MHz, UHF −7,6 MHz). En çok **12** kendi rölenizi ekleyebilirsiniz (dolunca "MY LIST FULL (12 / 12)" uyarısı görünür). Eklediğiniz röle mavi görünür, liste güncellense de kalır; ayrıntı sayfasındaki DELETE ile silinir.

**Harita:** haritaya dokununca o bölge büyür ve il adları yazılır. Büyük görünümde ile dokununca yalnızca o ilin röleleri listelenir; kenara dokunmak haritayı kaydırır, ZOOM OUT bütün haritaya döner. Listede il süzgeci açıkken BACK önce süzgeci kaldırır.

<table><tr>
<td align="center"><img src="img/manual/rpt-map.png" width="240" alt="Röle haritası"><br>Harita</td>
<td align="center"><img src="img/manual/rpt-map-zoom.png" width="240" alt="Yakın görünüm"><br>Yakın görünüm</td>
</tr></table>

Röle bilgisi gönüllülerin tuttuğu listelerden derlenmiştir ve sahada doğrulanmamıştır; kullanmadan önce havada deneyin.

**PATH (görüş hattı):** konum ayarınızdaki yerle röle arasındaki 100 noktanın yüksekliği indirilir ve profil çizilir.

- Sarı çizgi iki anten arasındaki görüş hattıdır. Mavi kesikli çizgi 1. Fresnel bölgesinin %60'ının alt sınırıdır. Dünyanın eğriliği standart kırılmayla (k = 4/3) eklenir.
- Sonuç üç türlüdür: **CLEAR LINE OF SIGHT** (açık), **LINE OF SIGHT, FRESNEL ZONE CUT** (görüş var ama sinyal zayıflayabilir), **BLOCKED BY TERRAIN** (arazi engelliyor; kırmızı çizgi en kötü noktayı gösterir).
- Üst/alt bilgi satırlarında rölenin yüksekliği (CSV `alt` sütunu ya da DEM arazi yüksekliği), **serbest uzay yol kaybı (FSPL, dB)** ve 5 W / 0 dBi varsayımıyla **tahmini alım düzeyi (dBm)** gösterilir.
- **MY ANT** ve **RPT ANT** anten yüksekliğini (yerden) değiştirir: sizinki 1,5 / 2 / 5 / 10 / 20 m, rölenin 5 / 10 / 15 / 30 / 50 m. Rölenin direk yüksekliği listede olmadığı için seçtiğiniz değer varsayılır. Seçimler saklanır.
- Arazi verisi: Copernicus DEM GLO-90 (90 m), [Open-Meteo](https://open-meteo.com) yükseklik servisi üzerinden (CC BY 4.0). Ağaçlar ve binalar modelde yoktur; sonuç kaba bir yol göstericidir. Konumu "town centre" olarak işaretli rölelerde daha da kabadır.
- Profil bir kez indirilir; aynı röleye aynı konumdan yeniden bakınca yeniden indirilmez.

<table><tr>
<td align="center"><img src="img/manual/rpt-path.png" width="240" alt="Görüş hattı açık"><br>Açık görüş hattı</td>
<td align="center"><img src="img/manual/rpt-path-blocked.png" width="240" alt="Arazi engelli"><br>Arazi engelli (simülasyon)</td>
</tr></table>

### PROPAGATION

PROPAGATION kutusu önce kutulu bir seçim sayfası açar: **ALL VIEW** (hepsinin özeti), **HF INDICES** (güneş ve jeomanyetik göstergeler, HF bant tablosu; **IONOSONDE** düğmesi bu sayfadadır), **BEACONS**, **OPENINGS**, **VHF DX**, **AURORA** ve **MOON / EME** (sürüm 5.49: yedi kutu). Önceden burada olan [RF LINKS](#rf-links) APRS > MENU > NETWORK altına, [WEATHER](#weather) HOME > STATION sayfasına taşındı. Kutuların altındaki küçük yazı o anki durumu gösterir (ör. `SFI 148  Kp 5.3`, `6 m OPEN`); yakınınızda açılış varsa OPENINGS kutusu sarı olur.

<table><tr>
<td align="center"><img src="img/manual/prop-menu.png" width="240" alt="Yayılım kutuları"><br>PROPAGATION</td>
</tr></table>

**ALL VIEW** (sürüm 5.25) bütün yayılım sayfalarını altı panelde özetler: güneş göstergeleri (SFI, Kp, güneş rüzgârı), o an gündüz ya da gece oluşuna göre sekiz HF bandının durumu, VHF DX (6 m / 2 m ve tropo göstergesi), açılışlar, aurora ve Ay. Bir panele dokununca o sayfa açılır. Sayfa açıkken alt sayfaların verileri kendi olağan aralıklarıyla yenilenir; istasyon ekranı olarak bırakmak için uygundur (otomatik döngünün PROP adımı da bu sayfayı gösterir). İlk panelin son satırında X-ışını sınıfı ve son patlama yazar (sürüm 5.38); M sınıfı ve üstünde, ölçüm tazeyse, sarı ya da kırmızı uyarıya döner.

<table><tr>
<td align="center"><img src="img/manual/prop-all.png" width="240" alt="Yayılım özeti"><br>ALL VIEW</td>
<td align="center"><img src="img/manual/moon.png" width="240" alt="Ay ve EME"><br>MOON / EME</td>
<td align="center"><img src="img/manual/prop-info.png" width="240" alt="Gösterge açıklaması"><br>Gösterge açıklaması</td>
</tr></table>

**MOON / EME** (sürüm 5.25): Ay evresi ve diski, aydınlanma yüzdesi, yaşı, dolunaya ve yeni aya kalan gün, uzaklığı; konumunuzdan yönü (AZ) ve yüksekliği (EL), bir sonraki doğuş ve batış saati (yerel saat); 144 ve 432 MHz için EME (aydan yansıma) yol kaybı. Hesap cihazda yapılır, internet gerekmez; yalnızca saat ve konum ister. Doğruluk yaklaşık 0,3 derecedir: "Ay yukarıda mı, ne zaman doğacak" sorusu içindir, çanak anten yönlendirmeye yetmez.

**Gösterge açıklamaları** (sürüm 5.25): INDICES sayfasında SFI ya da Kp kutusuna, veya WIND / Bz / Bt yazısına dokunun. Açılan kart o göstergenin ne olduğunu ve beş aralığının ne anlama geldiğini yazar; şimdiki değerin düştüğü satır sarıdır.

**INDICES:** Güneş akısı (10,7 cm), gezegensel K indisi ve son üç günlük grafiği, güneş rüzgârı hızı ve manyetik alan (Bz, Bt). Veri NOAA SWPC'den gelir, sayfa açıkken 30 dakikada bir yenilenir. Kp grafiğinin hemen altında SFI, Kp ve Bz değerlerinden türetilen **80m–10m Gece/Gündüz HF Bant Koşul Matrisi** (`POOR` / `FAIR` / `GOOD` renkli etiketlerle) yer alır. Alttaki düğmeler: UPDATE, OPENINGS, AURORA, BACK. Bant matrisi ve yorumlar bu göstergelere dayanan genel kurallardır, kesin tahmin değildir.

**X-ışını patlaması** (sürüm 5.34): bant tablosunun altındaki satır, GOES uydusunun ölçtüğü güneş X-ışını sınıfını ve son patlamayı gösterir (ör. `X-RAY B4.6 04:49 UTC - last flare C9.7 19:53 UTC`). Sınıf harfleri küçükten büyüğe A, B, C, M, X'tir; her harf on kat fazlasıdır.

- **M5 ve üstü** (NOAA ölçeğinde R2 ve üstü): satır kırmızı olur, `HF fade-out likely, sunlit side` yazar ve sizin tarafınızda gündüz mü gece mi olduğunu ekler; PROPAGATION sayfasındaki INDICES kutusu sarıya döner. Patlama, Dünya'nın **gündüz tarafında** HF'i dakikalarca, kuvvetliyse bir saat kadar zayıflatır ya da keser; gece tarafını etkilemez.
- **M1–M4** (R1): sarı, daha hafif bir not.
- Uyarı yalnızca ölçüm son bir saatin içindeyse verilir. Veri öteki göstergelerle birlikte 30 dakikada bir yenilendiği için kısa patlamalar kaçabilir; anlık durum için UPDATE'e dokunun.
- Sayfadaki veri 90 dakikadan eskiyse en alttaki `downloaded ... min ago` satırı sarıya döner.

**OPENINGS** kutusu VHF/UHF açılışlarını gösterir (sürüm 5.10). Kaynak, TA3HX'in [APRS-Agent](https://aprsagent.com) servisidir; servis, bir igate'in 144.800'de bir istasyonu kendi geçmişine göre olağandışı uzaktan doğrudan duyduğu yolları (tropo, sporadik-E) yayınlar. Her satırda ne zaman olduğu, servisin otomatik yorumu (ör. tropo/medium), olayın size uzaklığı ve yönü (ör. 637 km SSE), en uzun yol (gönderen istasyon > onu duyan igate, mesafe) ve ikisinin ülkesi (ör. Turkey > Cyprus), altında yakınındaki il ve Maidenhead karesi, kaç yol daha olduğu yazar. Aynı yol tekrar tekrar bildirildiyse bir kez gösterilir, kaç kez daha bildirildiği yanına yazılır. Sayfa başına beş açılış vardır; **PAGE** öteki sayfalara geçer (sürüm 5.36; daha önce yalnızca ilk üçü görünüyordu). Cihaz dünya akışını değil, evinizin karesini ve kare sınırına yakınsanız komşu kareyi okur ve birleştirir (en yeni 12 olay tutulur); durum satırında `grid KM KN only` diye yazar. Son 6 saatte bir sonda izlediyseniz (RADAR MENU > GLIDERS), listenin altında onun hava profilinden çıkan not da durur: `sonde W4300001 16:45 UTC, 8km NE: DUCT 925m-1075m (dM 13)` ya da kanal bulunmadığı (sürüm 5.43).

**Açılış ayrıntısı** (sürüm 5.36): bir satıra dokununca o açılışın bütün yolları (en çok dört) açılır. Her yolda gönderen ve duyan istasyonun ülkesi ile yeri yazar: Maidenhead karesi, 80 km içindeyse il, size uzaklık ve yön (ör. `FROM YM4SRC (Turkey): KM56iv near Antalya, 388 km SSW of you`). **PREV / NEXT** öteki açılışlara geçer, **BACK** listeye döner.

**İstasyonların yeri nereden gelir** (sürüm 5.37): akışta istasyon konumu yoktur. Cihaz, açılışlarda adı geçen çağrı işaretlerini (en çok 20) APRS-IS'ten ayrıca ister ve istasyon kendi konum işaretini gönderince yerini öğrenir. O zamana kadar satırda `waiting for its APRS beacon` yazar; sabit bir aktarıcı ya da geçit işaretini 10–30 dakikada bir gönderdiği için yerler zamanla dolar. Yer tahmin edilmez.
- Yerler yalnızca APRS-IS bağlıyken öğrenilir. OPENINGS sayfaları açıkken bağlantı kendiliğinden kurulur (çağrı işaretiniz girilmişse); arka planda da öğrenilsin isterseniz APRS SETTINGS > **STAY CONNECTED** açık olmalı. Sayfanın altında bağlantı durumu ve kaç istasyonun dinlendiği yazar.
- Haritadaki alanın dışındaki bu istasyonlar yalnızca yer öğrenmek için dinlenir: APRS haritasına, istasyon listesine, NETWORK listelerine, RF LINKS'e ve uyarılara girmezler. (Arkadaş listenizdeki bir çağrı işareti bu yolla duyulursa arkadaş uyarısı yine çalışır.)
- Öğrenilen yerler (en çok 32 istasyon) cihazda saklanır (sürüm 5.38); yeniden başlatınca kaybolmaz. Bir günden eski bir yerin yanına yaşı yazılır (ör. `3 d ago`).

 **ALERT** (OFF / 300 / 1000 / ANY): bu uzaklık içinde yeni bir açılış bildirilince sesli uyarı (sessiz saatlere uyar; aynı yol 7 gün içinde bir daha ötmez). Uyarı açıkken akış 30 dakikada bir okunur, kapalıyken yalnızca sayfa açıkken. Son üç saatte yakın bir açılış varsa HAM RADIO'daki PROPAGATION kutusunda sarı "VHF OPENING NOW" yazar. Akışın kullanımı için TA3HX'ten izin alınmıştır.

<table><tr>
<td align="center"><img src="img/manual/ham-propagation.png" width="240" alt="Yayılım göstergeleri"><br>INDICES</td>
<td align="center"><img src="img/manual/ham-openings.png" width="240" alt="Açılışlar"><br>OPENINGS</td>
<td align="center"><img src="img/manual/ham-opening-detail.png" width="240" alt="Açılış ayrıntısı"><br>Açılış ayrıntısı</td>
</tr></table>

**AURORA** kutusu (sürüm 5.17) aurora durumunu gösterir. Veri NOAA SWPC'nin dakikalık Kp tahminidir; sayfa açıkken 10 dakikada bir yenilenir.

- **OVAL REACHES:** aurora ovalinin ekvatora en yakın kenarı, jeomanyetik enlem olarak. NOAA G ölçeğinden alınır: Kp 5'te yaklaşık 60°, Kp 7'de 50°, Kp 9'da 40°.
- Şeritte yeşil oval, sarı VHF aurora bölgesidir (ovalin yaklaşık 1100 km ekvatora doğru); beyaz üçgen sizin jeomanyetik enleminiz. Türkiye yaklaşık 35–39° jeomanyetiktedir.
- Sonuç: **NO AURORA AT YOUR LATITUDE**, **VHF AURORA POSSIBLE** (6 m ve 2 m'de anten kutba doğru — Kuzey Yarımkürede kuzeye, Güney Yarımkürede güneye — CW ya da SSB; sinyaller hışırtılı ve pürüzlü gelir) ya da **AURORA MAY BE VISIBLE** (karanlık bir yerden kuzeye, Güney Yarımkürede güneye bakın).
- Altta, bulunduğunuz yerde VHF aurora ve görülebilir aurora için gereken Kp yazar. Türkiye'de VHF aurora için Kp 7–8, görmek için Kp 9 ve üstü gerekir; bu da yalnızca çok büyük fırtınalarda olur.
- **ALERT** (OFF / VHF / SEEN): düzey bu sınıra ulaşınca sesli uyarı (sessiz saatlere uyar, en çok üç saatte bir; ancak fırtına bu süre içinde `VHF` düzeyinden `SEEN` düzeyine yükselirse ek yükseltme uyarısı hemen çalar). Uyarı açıkken Kp arka planda 15 dakikada bir okunur.
- Kaba bir yol göstericidir, tahmin değildir.

<table><tr>
<td align="center"><img src="img/manual/ham-aurora.png" width="240" alt="Aurora"><br>AURORA</td>
</tr></table>

**VHF DX** kutusu (sürüm 5.21) 6 m ve 2 m'de olağan dışı yayılımı (Sporadik-E, tropo) üç ayrı işaretten izler:

- **Bant kutuları (canlı sinyaller):** [PSK Reporter](https://pskreporter.info)'a bildirilen FT8/FT4 ve benzeri duyumlardan, bulunduğunuz lokatör karesi ile 8 komşusundan gönderilen ya da oralarda duyulanlar. Son 15 dakikada uzak duyum (6 m'de 500 km, 2 m'de 300 km üstü) yoksa **QUIET**, varsa **ACTIVE**, en az dört duyum ve üç ayrı uzak istasyon varsa **OPEN**. Altında en uzun yol ve olası türü yazar (`tropo?`, `Es?`); bu yalnızca uzaklığa göre bir tahmindir. Meteor saçılması (MSK144) ve 2 m'de 3000 km'den uzun yollar (aydan yansıma) sayılmaz.
- **TROPO INDEX:** Open-Meteo hava tahmininden, konumunuzun üstündeki havanın radyo dalgalarını ne kadar büktüğü (kırılma indisinin yükseklikle değişimi). 0–2 **NORMAL**, 2–4 **SLIGHT LIFT**, 4–7 **ENHANCED**, 7 ve üstü **DUCTING** (kanal). Çubuklar önümüzdeki 72 saati 3 saatlik adımlarla gösterir; beyaz çerçeve şimdiki dilimdir. Bu bir tahmin haritası değildir: yalnızca sizin noktanızı hesaplar ve hava modelinin dikey çözünürlüğü kaba olduğu için ince, keskin terselmeleri zayıf gösterir. Bölgesel harita için [Hepburn'ün tropo tahminine](https://dxinfocentre.com/tropo.html) bakın (haritaları başka yerde yayımlamaya izin vermediği için cihazda yoktur).
- **APRS direct:** APRS bağlantısı açıksa, bir istasyonun paketi aktarıcı kullanmadan 200 km'den uzak bir geçide düştüğünde sayılır; 144.800'de tropo olduğunun işaretidir. Balon ve uçak paketleri sayılmaz.
- **Liste:** bölgenize gelen ya da bölgenizden duyulan, 150 km'den uzun son altı duyum: bant, mod, gönderen ve lokatörü, duyan ve lokatörü, sinyal (dB), uzaklık, olası tür, yaşı.
- **ALERT ON:** bir bant OPEN olunca ses çalar (bant başına en çok 30 dakikada bir, sessiz saatlere uyar). Açıkken cihaz başka sayfalarda da PSK Reporter'a bağlı kalır; DATA SAVER işaretli ağda yalnızca sayfa açıkken bağlanır. **UPDATE** tropo tahminini yeniler (kendiliğinden 3 saatte bir).
- **ES CLOUDS** düğmesi sporadik E bulutlarının sayfasını açar. Tek atlamalı bir sinyal yolun ortasında yansır; orta noktaları birbirine 150 km'den yakın olan, son 30 dakikadaki duyumlar bir bulut sayılır (6 m'de 450–2300 km, 2 m'de 900–2300 km).
  - **foEs:** o yansıma için bulutun en az ne kadar güçlü olması gerektiği. **MUF:** aynı bulutun 2200 km'lik atlamada taşıyacağı frekans. **FROM YOU:** sizin o buluttan yansıtabileceğiniz en yüksek frekans ve sinyalin ineceği uzaklık. Sondaki `+` "en az" demektir: değerler duyulan en kısa atlamadan hesaplanır, gerçeği daha yüksek olabilir; ölçüm değildir.
  - **Gidiş:** `NEW` son 10 dakikada göründü, `RISING` güçleniyor, `STEADY` aynı, `FADING` zayıflıyor. `1 REPORT` tek duyumdur, bulut olduğu kesin değildir (haritada içi boş daire).
  - **2 m:** 6 m'de 450–500 km'lik kısa atlama varsa bulut 2 m'yi de taşıyabilir (IC8TEM'in kuralı); bulutta 2 m sinyali duyulduysa bu ayrıca yazar. İki durumda da bulut kırmızıdır; turuncu MUF 70 MHz ve üstü, sarı altıdır.
  - Yalnızca sizin bölgenizin sinyalleri kullanılır; başka yerdeki bulutlar görünmez.
- Bölgenizde 6 m / 2 m dijital mod dinleyen istasyon yoksa kutular boş kalır; bu, bandın kapalı olduğunu kanıtlamaz. WiFi ve saat gerekir.

<table><tr>
<td align="center"><img src="img/manual/ham-vhfdx.png" width="240" alt="VHF DX"><br>VHF DX: 6 m açık</td>
<td align="center"><img src="img/manual/ham-vhfdx-duct.png" width="240" alt="Tropo"><br>Tropo göstergesi yüksek</td>
<td align="center"><img src="img/manual/ham-es-clouds.png" width="240" alt="Es bulutları"><br>ES CLOUDS: iki bulut</td>
</tr></table>

**IONOSONDE** (sürüm 5.34; 5.49'dan beri HF INDICES sayfasındaki düğme) yakınınızdaki iyonosondaların ölçtüğü değerlerden yakın mesafe (NVIS) için en uygun bandı ve HF bantlarının kaba durumunu gösterir.

> **Veri kaynağı:** ölçümler GIRO'ya (Lowell Global Ionospheric Radio Observatory) aittir ve CC BY-NC-SA 4.0 ile, eğitim ve ticari olmayan kullanım için sunulur; prop.kc2g.com bunları tek dosyada yayımlar. HamDeck ticari olmayan, eğitim amaçlı bir projedir; kaynak sayfanın altında yazar. Cihazı ticari bir işte kullanacaksanız bu sayfayı kapatın: kaynak kodda `KC2G_API_ALLOWED` 0 yapılıp derlenince cihaz o servise hiç bağlanmaz.

- **foF2:** F2 katmanının kritik frekansı; dik yukarı gönderilen sinyalin geri döndüğü en yüksek frekans. **MUF:** 3000 km'lik yol için kullanılabilir en yüksek frekans.
- Değerler, 1500 km içindeki iyonosondaların uzaklığa göre ağırlıklı ortalamasıdır; 3 saatten eski ya da otomatik okuması güvenilmez ölçümler kullanılmaz. 1500 km içinde taze ölçüm yoksa en yakın taze istasyon gösterilir ve satır sarı olur ("rough guide only").
- **NVIS:** foF2'nin %85'inin altında ve LUF tahmininin üstünde kalan en yüksek bant (ör. `NVIS: 60 m (ALSO 80 m)`). NVIS, anteni yere yakın tutup sinyali dik yukarı göndererek 0–400 km içindeki istasyonlarla, arada dağ olsa da görüşme yöntemidir.
- **Bant kutuları** (160 m–10 m): `NVIS` yakın mesafeye açık; `DX` yalnızca uzak mesafe (foF2 ile MUF arası: yakın istasyonlar atlama bölgesinde kalır); `--` MUF'un üstünde, kapalı; `abs` LUF tahmininin altında (gündüz emilimi); soru işaretliler sınırda.
- **LUF est.** güneşin yüksekliği, SFI ve Kp'den hesaplanan kaba bir **tahmindir**, ölçüm değildir. SFI ve Kp, INDICES sayfası en son açıldığında alınan değerlerdir.
- Alttaki liste en yakın altı taze iyonosondayı uzaklık, yön, foF2, MUF, katman yüksekliği (hmF2) ve ölçümün yaşıyla verir. Veri yalnızca bu sayfa açıkken, 30 dakikada bir alınır; UPDATE en çok dakikada bir.

<table><tr>
<td align="center"><img src="img/manual/iono.png" width="240" alt="İyonosonda ve NVIS"><br>IONOSONDE</td>
<td align="center"><img src="img/manual/prop-xray.png" width="240" alt="X-ışını uyarısı"><br>INDICES: X-ışını uyarısı</td>
</tr></table>

### TOOLS

Çevrimdışı hesaplayıcılar ve başvuru kartları. Yedi kutu: GRID, ANTENNA/RF, REFERENCE (fonetik alfabe, Q kodları, RST: `<` ve `>` ile gezilir), MORSE, DTMF, SSTV ve KEYER (sürüm 5.50). PREFIX, HAM RADIO > DX & LOG altındadır.

<table><tr>
<td align="center"><img src="img/manual/ham-tools.png" width="240" alt="Araçlar"><br>TOOLS</td>
<td align="center"><img src="img/manual/ham-grid.png" width="240" alt="Lokator ve yön"><br>GRID & BEARING</td>
<td align="center"><img src="img/manual/ham-calc.png" width="240" alt="Hesaplayıcı"><br>ANTENNA & RF CALCULATOR</td>
</tr></table>

- **GRID & BEARING:** kendi lokatorunuzu gösterir. TARGET LOCATOR satırına 4 ya da 6 karakterli bir lokator (ör. JO62, KM68ab) girince o karenin ortasına kısa yol ve uzun yol mesafesini ve yön açısını, ayrıca oradan size dönüş yönünü verir. Yönler gerçek kuzeye göredir.
- **ANTENNA & RF CALCULATOR:** üç giriş vardır. FREQUENCY için dalga boyu, yarım dalga dipol, çeyrek dalga ve 5/8 dalga dikey anten boyları (uç etkisi için %5 kısaltılmış; uzun kesip SWR'a göre kısaltın). POWER için dBm ve dBW karşılığı. SWR için geri dönüş kaybı, yansıyan güç yüzdesi ve uyumsuzluk kaybı.
- **PHONETIC ALPHABET, Q CODES, RST REPORT:** ITU/NATO heceleme alfabesi, sık kullanılan Q kodları ve RST tablosu. `<` ve `>` ile kartlar arasında geçilir.
- **MORSE:** çalıştırıcı, kodlayıcı ve çözücü tek sayfadadır; sesler için hoparlör gerekir. SPEED (10 - 25 WPM), **FARNSWORTH** (karakter içi hızı koruyup karakter/sözcük aralarını açan etkin hız ayarı) ve TONE (500 - 800 Hz) çalınan her şey için geçerlidir. Ses düzeyi HOME > SETTINGS > SOUND altındakidir; MUTED seçiliyse ses çıkmaz.
  - **Çalıştırıcı:** PRACTICE ile içerik seçilir (harfler, rakamlar, ikisi birlikte, çağrı işaretleri, kısaltmalar ve Q kodları, **KOCH METHOD**). KOCH METHOD seçiliyken **KOCH LEVEL (`L1..L40`)** alıştırmaya dahil edilecek karakter sayısını belirler. **NEW** yeni bir rastgele metin çalar ve soru işaretleri gösterir; duyduğunuzu yazın, sonra **SHOW** ile metni ve nokta-çizgi karşılığını görün. **REPEAT** aynı metni yeniden çalar.
  - **ENCODER: PLAY A TEXT (kodlayıcı):** en çok 60 karakter yazın (harf, rakam ve / ? . , =); metin Mors olarak çalınır ve nokta-çizgi karşılığıyla gösterilir. REPEAT yeniden çalar.
  - **DECODER: MICROPHONE (çözücü):** kart üzerindeki mikrofonla dinler ve duyduğunu yazar. Kartı telsizin hoparlörüne yakın tutun. **450 – 1650 Hz** arasındaki 9 Goertzel bandında 8 – 40 WPM hızlarında izler; işaret ve boşluk sürelerini ayrı öğrenir, bu yüzden ilk harfler yanlış çıkabilir. Canlı **ton/frekans ayar çubuğu** ve **tepe SNR (dB)** göstergesi telsizi en iyi ton bölgesine ayarlamanıza yardım eder; sağdaki sayı kestirilen hızdır. **GAIN** mikrofon kazancını değiştirir (18 / 24 / 30 / 36 dB): çubuk neredeyse hiç oynamıyorsa artırın, sessiz odada sürekli sarı kalıyorsa azaltın. **TEST** hoparlörden CQ TEST çalar; böylece bütün zinciri deneyebilirsiniz. **CLEAR** metni siler. `*` tanınmayan karakteri gösterir. Elle gönderilen düzensiz Mors, konuşma ve aynı frekanstaki gürültü doğruluğu düşürür.
- **DTMF (sürüm 5.11):** 16 tuşlu DTMF takımı (0-9, * #, A-D). Bir tuşa dokununca iki tonu hoparlörden 150 ms çalınır ve SENT satırına yazılır (bu sırada mikrofon geçici olarak susturulur, kendi tonunu geri okumaz); röle ya da EchoLink komutu göndermek için telsizin mikrofonuna tutun. Mikrofon dinlerken duyduğu tuşlar HEARD satırına yazılır (en az 50 ms süren tonlar). Çubuk satır tonunun düzeyidir. **GAIN** mikrofon kazancı (Mors çözücüyle ortak), **CLEAR** iki satırı siler.

<table><tr>
<td align="center"><img src="img/manual/ham-dtmf.png" width="240" alt="DTMF"><br>DTMF</td>
<td align="center"><img src="img/manual/ham-tools.png" width="240" alt="Araçlar"><br>TOOLS</td>
</tr></table>

**SSTV (sürüm 5.18, gönderme ve galeri 5.19, 10 mod + elle RX 5.20.0):** dört sekme vardır: RECEIVE, GALLERY, SEND, EVENTS.

*RECEIVE* — yavaş taramalı TV resimlerini kartın mikrofonundan çözer. Telsizin hoparlörünü kartın mikrofonuna yakın tutun.

- Mod, resmin başındaki VIS kodundan kendiliğinden anlaşılır (`AUTO`): Martin M1/M2, Scottie S1/S2/DX, Robot 36/72, PD 90/120/180. ISS'ten gelen resimler genellikle PD 120, PD 180 ya da Robot 36'dır.
- **MODE** ve **FORCE START (sol şerit):** zayıf sinyalde ya da gürültüde VIS kodu kaçırılırsa istediğiniz modu elle seçip **FORCE START** ile çözümü hemen başlatabilirsiniz.
- Resim geldikçe satır satır çizilir. Her satırdaki eşzaman darbesi izlenir ve satır içi zamanlama ölçeklenerek eğiklik kendiliğinden düzeltilir; gerekirse sağ şeritteki **SL+ / SL-** düğmeleriyle ±%0,2 adımlarla elle eğiklik ayarı yapabilir (değere dokunarak sıfırlayabilirsiniz).
- **AUTO SLANT** (açık gelir; düğmeye dokununca kapanır, ayar saklanır): resim bitince ya da sinyal kesilince bütün satırların eşzamanından tek bir düzgün zaman eğrisi çıkarılır, resim buna göre yeniden çizilir ve galeriye düzeltilmiş hâli girer. Eğim (iki tarafın saat farkı), uydu geçişinde uzaklığın değişmesinden gelen hafif kıvrım ve gürültüde titreyen satırlar düzelir. Düğmede ölçülen fark milyonda bir (ppm) olarak yazar. **NO FIX**: eşzaman çok zayıftı ya da ses arada kesildi; resim geldiği gibi kalır. AUTO SLANT açıkken SL+ / SL- yalnızca canlı çizimi etkiler. Resmin ortasında açılırsa sonraki resimde başlar.
- AUTO SLANT renkleri değiştirmez. FM'de (ISS gibi) Doppler ses tonunu kaydırmaz; SSB'de kaydırır, bunu telsizin frekansından düzeltin.
- Alttaki gösterge o anki ses frekansıdır (1100–2300 Hz; 1200 eşzaman, 1500 siyah, 2300 beyaz).
- Biten (ya da sinyal kesilip yarıda kalan) resim galeriye "alınan" olarak eklenir.
- **GAIN** mikrofon kazancı (Mors ve DTMF ile ortak), **RESTART** yarıdaki resmi bırakıp yeni bir resim bekler.
- Alıcı yalnızca RECEIVE sekmesi açıkken dinler.

*GALLERY* — alınan (yeşil çerçeve) ve gönderilecek (sarı çerçeve) resimler, en yeni önce, sayfada 12 tane. En çok 12 alınan ve 12 gönderilecek (toplam 24) resim FFat'ta saklanır; dolunca o türün en eskisi silinir. Bir resme dokununca büyük görünür: mod, saat, kaç kez gönderildiği. **SEND** resmi SEND sekmesine götürür, **DELETE** (iki dokunuş) siler.

*SEND* — seçilen resmi kartın ses çıkışından SSTV olarak çalar; telsiz VOX ile yayına girer (ya da PTT'ye siz basarsınız; kart PTT'ye basamaz).

- **MODE:** 10 modun tümü desteklenir — Robot 36, **Robot 72**, Martin M1, Martin M2, Scottie S1, Scottie S2, **Scottie DX**, **PD 90**, PD 120, PD 180. Altta süresi yazar.
- **SPEAKER / CABLE:** SPEAKER, kartın hoparlörünü telsizin mikrofonuna tutmak içindir. CABLE, kartın ses çıkışından telsizin mikrofon girişine kablo içindir: ses çok kısık çıkar ve geri sayım ile gönderim boyunca arka plan uyarıları kilitlenir. **Güvenlik uyarısı:** kart D sınıfı köprü (BTL) hoparlör yükselteci kullandığından, telsize doğrudan bağlamayın; araya ses izolasyon trafosu ve zayıflatıcı koyun.
- **LEVEL 1–5:** çıkış düzeyi. Telsizin sapması (deviation) aşırı olmayacak, VOX'u da açacak en düşük düzeyi deneyerek bulun.
- **ID ON / OFF:** resmin altına çağrı işaretiniz ve lokatörünüz yazılır. Kimlik bildirimi için açık tutun.
- **CW ID ON / OFF:** açıkken resmin bitiminden hemen sonra çağrı işaretinizi (~18 WPM, 800 Hz) Mors kodu olarak gönderir.
- **PICTURE:** CQ CARD (çağrı işareti, lokatör, tarih), TEST BARS ve galeriden seçilen resim arasında geçer.
- **START:** 3 saniye geri sayım (telsizin VOX'u ve sizin hazırlığınız için), sonra önce VOX'u açan kısa tonlar, VIS, resim ve açıksa CW ID gelir. Gönderirken üst satırda kalan süre görünür. **STOP** gönderimi keser. SSTV sayfalarından çıkmak da gönderimi durdurur.
- Gönderilen galeri resmi "sent N" olarak işaretlenir.

*EVENTS* (sürüm 5.80) — uydulardan ve ISS'ten duyurulan SSTV yayınları.

- Satırda ad, frekans, mod, uydunun kısa adı, tarih (UTC) ve bilginin kaynağı yazar. Süren etkinlik sarı ve en üsttedir; biten etkinlik listeden düşer.
- `hours not known`: tarih duyurulmuş ama saat bilinmiyor. O günlerde `THESE DAYS` yazar, geri sayım yapılmaz.
- Yayın yalnızca uydu üstünüzden geçerken duyulur; geçiş saatlerine SATELLITES modundan bakın. Planlar değişebilir.
- Liste kendiliğinden güncellenir: projenin sitesi 6 saatte bir [BackToSSTV](https://backtosstv.org) listesini (CC BY 4.0) ve depodaki `Code/sstv_etkinlik.csv` dosyasını birleştirir. Site yanıt vermezse cihaz depodaki dosyayı okur. Yalnızca bu sekme açıkken, 12 saatte bir indirilir; UPDATE en çok saatte bir çalışır.

*Web paneli* — HOME > SETTINGS > WIFI > WEB açıkken tarayıcıda **SSTV PICTURES** bölümü vardır:

- Alınan ve gönderilecek resimler küçük resimleriyle listelenir. **BMP** indirir, **DEL** siler.
- **UPLOAD PICTURE:** telefondan ya da bilgisayardan bir resim seçin. Tarayıcı onu 320×256'ya kırpıp küçültür ve karta yükler; galeride "gönderilecek" olarak görünür.
- **SEND** (ya da SEND CQ CARD / SEND TEST BARS) bir gönderim isteği bırakır; seçilen mod da ayarlanır. Gönderim kendiliğinden başlamaz: cihazda HAM TOOLS > SSTV > SEND sayfasında resmin üstünde "REQUEST FROM THE WEB PANEL" yazar ve **START** ile başlar. VOX açıkken uzaktan yanlışlıkla yayına girilmesin diye böyledir.
- LOGBOOK bölümündeki **LAST SSTV PICTURE** en son alınan resmi indirir.

<table><tr>
<td align="center"><img src="img/manual/ham-sstv.png" width="240" alt="SSTV"><br>RECEIVE (simülasyon: Martin M1)</td>
<td align="center"><img src="img/manual/ham-sstv-gallery.png" width="240" alt="Galeri"><br>GALLERY</td>
<td align="center"><img src="img/manual/ham-sstv-send.png" width="240" alt="Gönderme"><br>SEND</td>
</tr><tr>
<td align="center"><img src="img/manual/ham-sstv-events.png" width="240" alt="SSTV etkinlikleri"><br>EVENTS</td>
</tr></table>

<table><tr>
<td align="center"><img src="img/manual/ham-morse.png" width="240" alt="Mors"><br>MORSE</td>
<td align="center"><img src="img/manual/ham-cw-decoder.png" width="240" alt="Mors çözücü"><br>MORSE DECODER</td>
</tr></table>

<table><tr>
<td align="center"><img src="img/manual/ham-phonetic.png" width="240" alt="Fonetik alfabe"><br>PHONETIC ALPHABET</td>
<td align="center"><img src="img/manual/ham-qcodes.png" width="240" alt="Q kodları"><br>Q CODES</td>
<td align="center"><img src="img/manual/ham-rst.png" width="240" alt="RST"><br>RST REPORT</td>
</tr></table>

#### <a id="keyer-hafizali-keyer"></a>KEYER (hafızalı keyer, sürüm 5.50)

HAM RADIO > TOOLS > **KEYER**. Sık tekrarlanan çağrıları (POTA, yarışma, CQ) tek dokunuşla gönderir: beş **CW** metni ve beş **ses** kaydı. Fikir TA3OPS'un ESP32-S3 hafızalı keyer'inden alındı.

> **Bu sayfanın çıkışı hoparlör / ses çıkışıdır** (yardımcı karttaki telsizden göndermek için HOME > RADIO > KEYER); telsiz VOX ile gönderir. Cihaz telsizi anahtarlamaz ve PTT'ye basmaz: CW, telsizin CW moduna değil, ses tonu olarak gider (SSB ya da FM'de). Anahtar (KEY) ve PTT hattı ile maniple girişi yardımcı kartla (ESP32-C6) gelecek.

- **CW sekmesi:** bir hafızaya (M1 - M5) dokununca metin Mors olarak çalınır. Gönderirken herhangi bir hafızaya dokunmak durdurur. **WPM -** / **WPM +** hızı 5 - 40 arasında değiştirir; ton MORSE sayfasındaki tondur.
- **EDIT** metni klavyeyle değiştirir (en çok 60 karakter): harf, rakam, `/ ? . , =` ve köşeli parantezle prosign (`[AR]`, `[SK]`, `[KN]`, `[BK]`; harfler arasına boşluk konmadan gönderilir). Metni boş bırakırsanız hazır metin geri gelir.
- Yazmadığınız hafızalar çağrı işaretinizle kurulan hazır metinlerdir (`CQ CQ CQ DE TA1ABC TA1ABC K` gibi); çağrı işaretinizi değiştirince kendiliğinden değişir.
- **VOICE sekmesi:** bir kayda dokununca çalınır. Kayıtlar web panelinden yüklenir (aşağıda); **DEL** ikinci dokunuşla siler.
- Tek gönderim CW'de en çok 2 dakika, seste en çok 30 saniye sürer. Sayfadan çıkınca gönderim durur. Ses kapalıysa (SETTINGS > SOUND) gönderilmez.
- **Web paneli > KEYER MEMORIES:** CW metinleri ve hız oradan da yazılır. Ses için telefonunuzda kaydettiğiniz bir dosyayı seçin (tarayıcının çalabildiği her biçim); tarayıcı 16 kHz, tek kanal, 8 bit'e çevirir, en yüksek düzeye göre ayarlar ve 12 saniyede keser. Kayıtlar cihazın depolamasında durur; yedek dosyasına girmez.
- Gönderme yetkisi ve frekans sizin sorumluluğunuzdadır; VOX açık bir telsiz cihazın her sesini yayınlar.

<table><tr>
<td align="center"><img src="img/manual/keyer-cw.png" width="240" alt="Keyer, CW hafızaları"><br>CW hafızaları</td>
<td align="center"><img src="img/manual/keyer-voice.png" width="240" alt="Keyer, ses hafızaları"><br>Ses hafızaları</td>
</tr></table>

### LOGBOOK

Görüşmeleriniz (QSO) için küçük bir defter: en çok 500 kayıt, FFat'ta (`/qso.dat`) atomik (`.tmp` + `rename`) olarak saklanır.

<table><tr>
<td align="center"><img src="img/manual/log-list.png" width="240" alt="Defter"><br>LOGBOOK</td>
<td align="center"><img src="img/manual/log-contact.png" width="240" alt="Bir görüşme"><br>CONTACT</td>
</tr></table>

1. Görüşmeden sonra **NEW** düğmesine dokunup karşı istasyonun çağrı işaretini yazın.
2. Kayıt o anki saatle (UTC) hemen saklanır. Frekans ve mod bir önceki kayıttan alınır; raporlar 59 olarak başlar (CW ve RTTY'de 599).
3. CONTACT sayfasında farklı olanı düzeltin: **TIME** (UTC tarih ve saat, `YYYYMMDD HHMM` biçiminde düzenlenebilir), FREQUENCY, MODE (her dokunuşta FM, SSB, CW, AM, DMR, C4FM, DSTAR, FT8, FT4, RTTY sırasıyla değişir), REPORT SENT (verilen rapor), REPORT RECEIVED (alınan rapor), NOTE. Yapılan her değişiklik (MODE dahil) hemen atomik olarak diske yazılır.

- **FIND / CLR:** üst çubuktaki **FIND** çağrı işaretine göre alt-dize araması yapar; **CLR** aramayı temizler.
- **DUPE:** aynı çağrı işareti aynı bant ve modda daha önce kaydedilmişse listede sarı vurguyla ve CONTACT sayfasında **DUPE** uyarısıyla işaretlenir.
- **STATS / LIST:** toplam QSO, benzersiz çağrı işareti, benzersiz ülke/önek sayısı ile bant ve mod dağılım çubuklarını gösterir.
- CONTACT sayfasında satırların altında çağrı işaretinin ülkesi görünür (PREFIX LOOKUP tablosundan).
- Liste en yeni görüşmeyle başlar; **<** ve **>** sayfa çevirir, satıra dokunmak görüşmeyi açar.
- **DELETE** 4 saniye içinde ikinci bir dokunuş ister.
- Cihaz henüz saati almadıysa (açıldığından beri internet/GPS yoksa) kayıt saatsiz saklanır; sonradan CONTACT sayfasındaki **TIME** satırından UTC tarih/saat girebilirsiniz.
- **Defteri dışarı almak (ADIF 3.1.4):** HOME > SETTINGS > WIFI > WEB, ardından tarayıcıda **DOWNLOAD ADIF**. Dosya, ADIF 3.1.4 kabul eden log programlarına ve servislerine (LoTW, QRZ, Club Log vb.) aktarılabilir. İçinde çağrı işareti, tarih, saat, bant (`2190m`, `630m`, `33cm`, `9cm` dahil), frekans, mod (`D-STAR` alt moduyla), raporlar, yorum olarak not, POTA/SOTA kayıtlarında `SIG` ve `SIG_INFO` etiketleri, tam `STATION_CALLSIGN` ve görüşme anındaki konumunuz bulunur (`MY_GRIDSQUARE`, `MY_LAT`, `MY_LON`). Konum GPS'te konum varsa ondan, yoksa konum ayarından alınır; görüşme sayfasında altta "from KN70vp (GPS)" gibi yazar. 5.16'dan önceki kayıtlarda konum saklanmadığı için yalnızca bugünkü lokatör yazılır.
- Defter dolunca (500) yeni kayıt alınmaz; ADIF dosyasını indirip web sayfasındaki CLEAR LOGBOOK ile boşaltın.
- ADIF dosyası cihaza geri yüklenemez; defter ayar yedeğine de girmez.

### EMERGENCY

HOME > HAM RADIO > EMERGENCY. İki sekme halinde acil durum ve afet telsiz frekansları başvurusu; üçüncü sekme **QUAKES** deprem sayfasını açar (sürüm 5.49):

<table><tr>
<td align="center"><img src="img/manual/ham-emergency.png" width="240" alt="Acil durum frekansları"><br>EMERGENCY</td>
</tr></table>

- **TR HEALTH (Sağlık Bakanlığı):**
  - Geniş alan kaplama sistemi link: 435,125 / 440,125 ve 435,150 / 440,150 MHz.
  - Afet durumunda tüm kurumların kullanacağı VHF: gönderme 147,875, alma 147,375, simpleks 147,875 MHz.
  - Acil sağlık sistemi VHF: 168,000 ile 168,850 MHz arasında beş kanal ve standart ondalıklı CTCSS tonları (`103.5, 107.2, 110.9, 100.0, 94.8 Hz`).
  - Kaynak: T.C. Sağlık Bakanlığı. Gönderme ve alma kurum telsizinin gözünden yazılmıştır. Bunlar amatör frekansları değildir; yalnızca dinleme için başvuru amaçlıdır.
- **IARU / INTL:** IARU Bölge 1 HF Acil Durum Merkezleri (CoA: `3760 / 7110 / 14300 / 18160 / 21360 kHz`), amatör VHF/UHF çağrı frekansları (`145.500 / 433.500 MHz`), Denizcilik Kanal 16 (`156.800 MHz`) ve Havacılık Acil (`121.500 MHz`).
- Güvenmeden önce güncel mevzuatı ve kaynaktaki değişiklikleri kontrol edin.

### QUAKES (depremler)

HAM RADIO > EMERGENCY sayfasındaki **QUAKES** sekmesi son depremleri açar (sürüm 5.47; 5.49'a kadar HAM RADIO menüsünde alt düğmeydi): son 24 saatin M3.0 ve üstü depremleri, en yenisi üstte.

- Satırda büyüklük ve yer; altında saat (UTC), size uzaklık ve yön, derinlik. M4 ve üstü sarı, M5 ve üstü kırmızıdır.
- **Liste güncel değilse** (sürüm 5.51.1): 30 dakikadan eski liste için alt satırda sarı `NOT CURRENT: last updated ... ago` yazar; boş ve eski bir liste "deprem yok" demez, `the list is out of date` der. UPDATE ile yenileyin.
- **ALERT ON** (varsayılan): cihaz listeyi arka planda 5 dakikada bir yeniler. Son 30 dakikada M4.0 ve üstü bir deprem ya da size 100 km'den yakın M3.0 ve üstü bir deprem olursa ses çalar, ekran uyanır ve (HOME ya da saat ekranındaysanız) bu sayfa açılır. Bir saat boyunca HOME'un alt satırında yazar. **ALERT OFF** arka plandaki isteği de durdurur.
- **EMERGENCY** tek dokunuşla [acil durum frekansları](#emergency) sayfasına geçer. **UPDATE** listeyi yeniler (dakikada en çok bir).
- **Bu bir erken uyarı değildir:** veri depremden dakikalar sonra gelir. Kaynak: [AFAD](https://deprem.afad.gov.tr) ya da [Boğaziçi Üniversitesi Kandilli Rasathanesi](http://www.koeri.boun.edu.tr/scripts/lst0.asp).
- **AFAD / KANDILLI** (sağ üstte, sürüm 5.77): listenin kaynağı; dokununca öbürüne geçer, ilk hâli AFAD'dır. İki kurumun saat, yer ve büyüklüğü biraz farklı olabilir. Kandilli'nin yeni düzelttiği bir kayıt ikinci kez uyarı vermez.

<img src="img/manual/ham-quakes.png" width="240" alt="Son depremler">

### ON AIR: CONTESTS, NETS, SWL

HAM RADIO > **ON AIR** üç sekmeli tek sayfadır (sürüm 5.49): **NETS**, **CONTESTS** ve **SWL**. Sayfa son bakılan sekmeyle, ilk açılışta NETS ile açılır. CONTESTS sekmesi yarışma takvimidir (sürüm 5.44): yaklaşık bir haftanın süren ve yaklaşan yarışmaları.

- Süren yarışmalar sarıdır ve üstte durur; sağda kalan süre yazar (`NOW, 3h 20m left`). Gelecek yarışmalar başlama sırasıyladır (`in 1d 5h`).
- Her satırda başlangıç ve bitiş vardır; **saatler UTC'dir**. Birden çok oturumu olan yarışmada sıradaki oturum ve oturum sayısı yazar.
- **PAGE** sayfa değiştirir. **UPDATE** listeyi yeniler (en çok saatte bir).
- Liste indirilmişse ve bir yarışma ya da çevrim sürüyorsa HAM RADIO menüsündeki ON AIR kutusu sarı yanar.
- Kaynak: [WA7BNM Contest Calendar](https://www.contestcalendar.com). Liste yalnızca bu sayfa açıkken ve 12 saatten eskiyse indirilir; cihaz yeniden başlayınca silinir. Kurallar ve ayrıntılar için kaynağın sitesine bakın.

- **NETS** (sürüm 5.45): Türkiye'deki haftalık telsiz çevrimleri. Çevrimler sıradaki oturuma göre sıralıdır; süren çevrim sarıdır. Satırda gün, saat (**Türkiye saati**), süre, frekans ya da röle, ton ve çağrı işareti yazar.
  - Liste projenin deposundaki `Code/cevrimler.csv` dosyasıdır; [ta73.com.tr](https://ta73.com.tr/telsiz-cevrimleri) sayfasından derlenmiştir. Yanlış ya da eksik bir çevrim görürseniz dosyayı GitHub'da düzeltin ya da bildirin.
  - Saatler ve röleler değişebilir; çağrıdan önce düzenleyenin duyurusuna bakın.
- **SWL** (sürüm 5.48): kısa dalgadaki Türkçe yayınların günlük çizelgesidir. O an yayında olanlar sarıdır (`ON AIR`); satırda frekans, saatler (UTC ve Türkiye saati), metre bandı ve hedef bölge yazar. Liste depodaki `Code/yayinlar.csv` dosyasıdır; ilk içerik TRT'nin [Türkiye'nin Sesi Radyosu tablosudur](https://radyo.trt.net.tr/frekanslar). Çizelgeler mart ve ekim sonunda değişir; dönem bitince satırlar "old season" olarak işaretlenir.

<img src="img/manual/ham-swl.png" width="240" alt="Kısa dalgada Türkçe yayınlar">

<table><tr>
<td align="center"><img src="img/manual/ham-contests.png" width="240" alt="Yarışma takvimi"><br>CONTESTS</td>
<td align="center"><img src="img/manual/ham-nets.png" width="240" alt="Telsiz çevrimleri"><br>NETS</td>
</tr></table>

### PREFIX LOOKUP

HAM RADIO > DX & LOG > **PREFIX** (sürüm 5.49'a kadar TOOLS menüsündeydi).

- **PREFIX LOOKUP:** bir çağrı işareti ya da yalnızca önek yazınca hangi ülkeye ait olduğunu ve önek bloğunu gösterir (ör. TA1ABC: Turkey, blok TA - TC). SSID ve /P, /MM, /LH, /POTA, /SOTA, /YL gibi ekler dikkate alınmaz; DL/TA1ABC, DL olarak okunur. Tablo ITU çağrı işareti dizilerinden ve amatörlerin ayrı saydığı bazı bölgelerden (İskoçya, Kanarya Adaları, Hawaii, Asya Rusyası ve benzerleri) oluşur. Bir kılavuzdur: özel etkinlik çağrı işaretlerini ve DXCC istisnalarını kapsamaz.

<table><tr>
<td align="center"><img src="img/manual/ham-prefix.png" width="240" alt="Önekten ülke"><br>PREFIX LOOKUP</td>
</tr></table>

### DX CLUSTER

HOME > HAM RADIO > DX & LOG > DX CLUSTER. Bir DX kümesinden canlı spotlar: kim, hangi frekansta (10,5 GHz'e kadar, 23 cm / 13 cm / QO-100 dahil), kimden duyulmuş. En yeni üstte.

- Bağlanmak için SETTINGS'te çağrı işaretinizin girili olması gerekir; kümeye o çağrı işaretiyle girilir. Sayfa yalnızca okur, spot göndermez.
- Varsayılan küme `dxmaps.com:7300`. Kayıtsız kullanıcılar okuyabilir. **HOST** ile başka bir küme yazılabilir (`host:port`); boş bırakılırsa varsayılana döner.
- **RBN:** Reverse Beacon Network skimmer spotları (CW, RTTY, FT8 kod çözücülerin otomatik duydukları); açıkken düğme dolu renkte görünür. Küme bunları `set/skimmer` komutuyla yollar; RBN sunucusuna doğrudan bağlanılmaz. RBN satırları daha soluk ve "RBN" işaretlidir. Aynı istasyon 1 kHz içinde yeniden duyulursa yeni satır açılmaz, eskisi güncellenir.
- **WATCH:** cihazda saklanan uyarı listesini düzenler; girişler virgülle ayrılır (ör. `TA,3Y0,W1AW,?IOTA`). Boş bırakılırsa kapanır.
  - **Çağrı işareti ya da önek** (`TA`, `3Y0`, `W1AW`): eşleşen istasyonlar hem DX CLUSTER hem POTA / SOTA listesinde altın sarısı vurgulanır, ayrıntı sayfasında **WATCH** etiketi alır ve kısa bir uyarı tonu çalar.
  - **Yorum sözcüğü** (`?` ile başlar: `?IOTA`, `?SES`, `?SPECIAL_EVENT`): sözcük spotun yorumunda geçerse aynı vurgu ve uyarı. Büyük / küçük harf ayrılmaz; yalnızca ayrı duran sözcük sayılır (`?SES`, "SESSION" içindekine uymaz). Alt çizgi boşluk yerine geçer. Yalnızca DX CLUSTER'da geçerlidir.
  - Aynı istasyon aynı frekansta 10 dakika içinde yeniden uyarı çalmaz. Geçmişten gelen (`sh/dx`) spotlar uyarı çalmaz.
- **NEW:** cihazın kendi defterine (LOGBOOK) göre yeni olan spotlar.
  - Ülke defterde hiç yoksa satır **eflatun** olur, ülke adının önünde `NEW` yazar. Ülke defterde var ama o bantta yoksa satır **açık mavi** olur, `NEW BAND` yazar. İşaretler düğmeye basmadan da görünür; **NEW** düğmesi listeyi yalnızca bu spotlara indirir (BANDS ve MODES ile birlikte kullanılabilir).
  - Defter boşken hiçbir spot işaretlenmez. Deftere kayıt eklenince, silinince ya da düzeltilince sayım kendiliğinden yenilenir.
  - Ülke, cihazdaki önek tablosundan bulunur (HAM RADIO > DX & LOG > PREFIX ile aynı tablo, LOGBOOK > STATS'taki "countries" ile aynı sayım). Bu, DXCC listesinin tamamı değildir: tabloda ayrı satırı olmayan bölgeler bağlı oldukları ülkeyle sayılır, özel çağrı işaretlerinde yanılabilir. Onay (QSL, LoTW) durumu bilinmez. İnternetten bir şey sorulmaz, hesap istenmez.
- **BANDS:** bant süzgeci (2200 m … 6 m, 2 m, 70 cm). **MODES:** CW / PHONE / DIGI. Mod önce yorumdaki sözcükten (FT8, CW, SSB, FM, DMR…), yoksa bant planındaki bölümden anlaşılır.
- Satırın solundaki renk, frekansın bant planındaki bölümüdür (BAND PLAN ile aynı renkler). Frekanslar kHz, saatler UTC.
- **Satıra dokunmak:** ayrıntı. Ülke (önek tablosundan), frekans, bant ve mod, bant planı bölümü, yorum, spotu gönderen ve ülkesi, kaç kez duyulduğu. Altta deftere göre durum: `NEW COUNTRY`, `NEW BAND`, ya da ülkenin / istasyonun defterde zaten olduğu. **LOG QSO** seçili spotun anlık kopyasını deftere yazar (yeni spotlar akarken yanlış istasyon yazılmaz). 30 MHz'in altında **LISTEN**, frekansı bir [KiwiSDR alıcısında](#kiwisdr) açar (sürüm 5.67).
- Bağlantı yalnızca bu sayfalar açıkken durur. Kopar ya da kurulamazsa 30 saniye sonra yeniden denenir.

<table><tr>
<td align="center"><img src="img/manual/dxc-list.png" width="240" alt="DX CLUSTER"><br>Spot listesi: WATCH (sarı), NEW (eflatun), NEW BAND (mavi)</td>
<td align="center"><img src="img/manual/dxc-spot.png" width="240" alt="Spot ayrıntısı"><br>Ayrıntı: yeni ülke</td>
<td align="center"><img src="img/manual/dxc-new-only.png" width="240" alt="NEW süzgeci"><br>NEW süzgeci açık</td>
</tr></table>

### KIWISDR

HOME > HAM RADIO > DX & LOG > **KIWISDR** (sürüm 5.67). Dünyadaki gönüllülerin internete açtığı KiwiSDR alıcılarından kısa dalgayı (10 kHz - 30 MHz) dinlersiniz. Anten ve telsiz gerekmez; WiFi gerekir.

1. Liste ilk açılışta iner, sonra cihazda saklanır (24 saatten eskiyse sayfa açılınca yenilenir). En yakın alıcı üsttedir. Satırda ad, uzaklık, frekans aralığı ve dinleyen sayısı yazar; yeri kalmamış alıcı **sarıdır**. Uzaklık, SETTINGS > LOCATION'daki konumunuza göredir.
2. Bir alıcıya dokunun: bağlanır ve birkaç saniye içinde ses gelir.
3. **AM / LSB / USB / CW** modu, **-** ve **+** frekansı, **STEP** adımı değiştirir. Bant düğmeleri o bantta alışılmış bir konuşma ya da CW frekansına gider. Frekansın üstüne dokununca tuşlar açılır: `7100` (kHz) ya da `7.1` (MHz) yazılabilir.
4. **STOP** bağlantıyı kapatır, **PLAY** yeniden açar. **VOLUME** ses düzeyini değiştirir.

- **DX CLUSTER'dan:** 30 MHz'in altındaki bir spotun ayrıntısında **LISTEN**'a dokunun, sonra alıcıyı seçin; spotun frekansı ve modu hazır gelir. POTA spotunun sayfasında da aynı düğme vardır (sürüm 5.70).
- **Hangi alıcı?** (sürüm 5.70) Spottan açılan liste size uzaklığa göre değil, o istasyonu duyması beklenen alıcılara göre dizilir. DX spotunda spotu veren istasyona yakın alıcılar önce gelir (o duymuştur); POTA'da o bantta ve günün o saatinde duyulabilecek uzaklıktakiler önce gelir. Uzaklıklar bu istasyona göredir; alıcının gürültüsü (SNR) ve doluluğu da hesaba katılır. **Kaba bir tahmindir:** ülke ortası konumlar kullanılır, o günkü yayılım bilinmez. Ses yoksa sıradaki alıcıyı deneyin.
- **Kendi alıcınız** (sürüm 5.70): listede **ADD**'e dokunup adresi yazın: `ad:kapı`, kapı yazılmazsa 8073 (ör. `kiwi.example.org:8073` ya da evdeki `192.168.1.77`). En çok 4 alıcı; listenin başında dururlar, yedeğe girerler. **DEL** ikinci dokunuşla siler.
- **Bağlantı gerekmedikçe açık kalmaz.** Alıcıların çoğunda 4 ya da 8 kişilik yer vardır. Sayfadan çıkınca ya da 30 dakika ekrana dokunulmayınca kapanır; alıcının kendi süre sınırı varsa sayfada yazar. Kopan bağlantı kendiliğinden yeniden kurulmaz.
- Listede yalnızca doğrudan adresi olan ve uygulamalara yer ayıran alıcılar vardır. `*.proxy.kiwisdr.com` alıcıları gösterilmez: KiwiSDR'ın sahibi, izin vermediği uygulamaların adresini 24 saat engelliyor.
- "the receiver is full": yer yok, başka bir alıcı seçin. "the receiver does not accept apps now": sahibi uygulamalara izin vermiyor. "needs a password": alıcı herkese açık değil.
- Bağlandığınız alıcının sahibi IP adresinizi ve "HamDeck" adını görür; çağrı işaretiniz ve konumunuz gönderilmez.
- DMR, telsiz dinleme (LISTEN), MORSE / DTMF / SSTV çözücüleri ile aynı anda çalışmaz; ses açıkken tuş sesi çıkmaz.
- Satırdaki **SNR**, alıcının kısa dalgada ölçülen işaret / gürültü puanıdır; büyük olan daha iyi duyar.
- **Mors okuma** (sürüm 5.71): CW'deyken **CW TEXT**'e (yani CW düğmesine yeniden) dokunun. Bant düğmelerinin yerinde çözülen yazı, altında hız (WPM) görünür; **CW BANDS** bant düğmelerini geri getirir. STEP'i 10 Hz yapıp istasyonu, sesi en net duyulan yere ayarlayın. İlk harfler yanlış olabilir; zayıf, dalgalanan ya da üst üste binen istasyonlar ve elle düzensiz verilen mors çözülemeyebilir. Tanınmayan harf `*` olur.
- UPDATE saatte bir kez listeyi yeniden indirir (hata olursa 10 dakika sonra).

<table><tr>
<td align="center"><img src="img/manual/kiwi-list.png" width="240" alt="KIWISDR alıcı listesi"><br>Alıcı listesi (örnek adlar)</td>
<td align="center"><img src="img/manual/kiwi-listen.png" width="240" alt="KIWISDR dinleme"><br>Dinleme</td>
<td align="center"><img src="img/manual/kiwi-cw.png" width="240" alt="KIWISDR mors okuma"><br>Mors okuma</td>
</tr></table>

## 9a. WEB RADIO: internet radyosu

HOME > HAM RADIO > **WEB RADIO** (Türkçe menüde **RADYO**, sürüm 5.69). İnternetten yayın yapan radyo istasyonlarını dinletir; WiFi gerekir.

1. Sayfa favorilerinizle açılır; favori yoksa Türkiye'nin istasyonları iner (oy sırasıyla, en çok 100). **FAVORITES** ve **STATIONS** sekmeleri arasında geçilir, **<** ve **>** sayfa çevirir.
2. Başka istasyon için **SEARCH**: ada dokunup yazın, ülke ve tür seçin, sonra **SEARCH**.
3. Bir istasyona dokunun: birkaç saniye içinde çalar. Sayfada istasyonun adı, çalan parça (istasyon gönderiyorsa) ve ön belleğin doluluğu yazar.
4. **FAVORITE** istasyonu favorilere ekler, yeniden dokununca çıkarır (en çok 24). **<** ve **>** listedeki önceki ve sonraki istasyona geçer. **STOP** durdurur, **PLAY** yeniden başlatır, **VOLUME** ses düzeyini değiştirir.

- **Arkada çalar:** başka sayfaya geçince ya da ekran uyuyunca susmaz. HAM RADIO menüsünde WEB RADIO kutusu sarı yanar; dokununca çalma sayfası açılır, oradan durdurulur.
- Uyarı sesi gelince radyo o an susar, sonra sürer. Radyo çalarken tuş sesi çıkmaz.
- **Kendiliğinden durduğu yerler:** DMR dinleme, RADIO sayfaları, KIWISDR, SSTV, MORSE / DTMF çözücüleri, KEYER ve APRS RF. Hepsi aynı hoparlörü ya da mikrofonu kullanır. Oradan çıkınca kendiliğinden başlamaz.
- Yayın kesilirse aralığı uzatarak beş kez yeniden bağlanır. Hiç bağlanamadığı istasyonu yeniden denemez.
- MP3 ve AAC / AAC+ (sürüm 5.71) yayınları çalar; HLS, OGG ve Opus istasyonları listeye alınmaz. Ses 16 kHz mono'dur; düşük hızlı AAC+ yayınlarının en ince sesleri duyulmaz.
- İstasyon listesi gönüllülerin tuttuğu [radio-browser.info](https://www.radio-browser.info)'dan gelir; bazı istasyonlar kapalı olabilir. Ülke ve tür listeleri önce projenin sitesindeki günlük kopyadan alınır, o yoksa doğrudan servisten; ada göre arama hep servise gider. Çalmaya başladığınız istasyon bu servise bir kez bildirilir (sıralama böyle yapılıyor). İstasyon, servis ve site IP adresinizi görür; çağrı işaretiniz ve konumunuz gönderilmez.
- 128 kbit/s bir istasyon saatte yaklaşık 58 MB veri kullanır.

<table><tr>
<td align="center"><img src="img/manual/webradio-list.png" width="240" alt="İstasyon listesi"><br>İstasyonlar (örnek adlar)</td>
<td align="center"><img src="img/manual/webradio-play.png" width="240" alt="Çalma sayfası"><br>Çalma sayfası</td>
<td align="center"><img src="img/manual/webradio-search.png" width="240" alt="İstasyon arama"><br>SEARCH</td>
</tr></table>

## 9b. POTA

HOME > HAM RADIO > DX & LOG > POTA. Şu anda parklardan (**POTA**, Parks on the Air) yayında olanları gösterir; en yeni spot üsttedir. **SOTA** (Summits on the Air) sekmesi hazırdır ama SOTA yönetiminden veri kullanma izni gelene kadar kapalıdır: düğmede `SOTA (OFF)` yazar, dokununca açıklama çıkar ve sota.org.uk'a bağlanılmaz.

<table><tr>
<td align="center"><img src="img/manual/pota-list.png" width="240" alt="POTA spotları"><br>POTA SPOTS</td>
<td align="center"><img src="img/manual/pota-spot.png" width="240" alt="Bir spot"><br>Bir spot</td>
</tr></table>

- **POTA / SOTA sekmeleri:** park spotları `pota.app`'ten gelir. SOTA sekmesi izin gelene kadar kapalıdır.
- Her satırda frekans, mod, aktivatör ve bölge; altında park/zirve kodu ve adı, spotun yaşı ve konumunuza uzaklığı. DX Cluster'da tanımlanan **WATCH** listesiyle eşleşen spotlar vurgulanır.
- **FILTER** sırayla ALL, NEAR (3000 km içinde), CW, SSB (bütün fonik modlar) ve DIGI süzgeçlerini seçer; düğmede seçili olan yazar. `<` ve `>` sayfa çevirir.
- Satıra dokunmak spotu açar: çağrı işaretinin ülkesi, park/zirve, lokatör, uzaklık ve yön, spotu giren istasyon ve yorum.
- **LOG IT** görüşmeyi deftere yazar: aktivatörün çağrı işareti, frekans, mod ve not olarak `POTA <kod>` veya `SOTA <kod>` (ADIF dışa aktarımda otomatik `<SIG>` ve `<SIG_INFO>` etiketlerine dönüşür). Raporları defterde düzeltin.
- Yorumunda sözcük olarak QRT geçen (aktivatörün bıraktığı) spotlar gösterilmez ("QRT", "qrt 2-fer"); ardından saat ya da dakika gelenler ("QRT in 15 min", "QRT 1800z") gösterilir.
- Listeler yalnızca bu sayfa açıkken, 3 dakikada bir indirilir (DATA SAVER ağında 10 dakikada bir). WiFi ve saat gerekir.
- Park ve zirve adları yalın Latin harfleriyle gösterilir; başka harfler atılır.

## 9c. GPS

HOME > STATION > GPS. Karta doğrudan bir GPS modülü bağlanabilir ve konumu cihazın konumu olarak kullanılabilir.

<table><tr>
<td align="center"><img src="img/manual/gps-fix.png" width="240" alt="GPS"><br>GPS</td>
</tr></table>

**Bağlantı** (BOOT düğmesinin yanındaki J5 bağlantısı; 3,3 V seri çıkışlı bir modül, ör. NEO-6M / NEO-7M / NEO-M8N; yaygın NEO-6M kartı gibi regülatörlü kartlar 5V ile beslenir):

| GPS modülü | J5 ucu |
|---|---|
| VCC | 5V (modülde regülatör yoksa 3V3) |
| GND | GND |
| TX | IO19 |
| RX | bağlanmaz |

- IO19 kartın boşta kalan tek ucudur: ikinci USB girişinin (**USB** yazan) veri hattıdır. Kartı **UART** yazan girişten besleyin ve programlayın; alıcı açıkken USB girişine bir şey takmayın.
- **RECEIVER** IO19'daki seri girişi açar ya da kapatır (başlangıçta kapalıdır; ayar saklanır).
- **Hız:** kendiliğinden bulunur. Cihaz son çalışan hızla başlar; veri okunamıyorsa sırayla 9600, 38400, 115200, 4800, 19200 ve 57600 baud dener (FINDING THE SPEED). RECEIVER satırında kullanılan hız yazar.
- **Modülü denetlemek:** seri monitöre (115200) yalnızca olaylar yazılır: alıcının açılması, hızın bulunması, saatin ve konumun kurulması. Kablo sorunu ararken koddaki `GPS_SERIAL_LOG` değerini `true` yapın: GPS sayfası açıkken gelen her cümle `NMEA` ile, okunamayanlar `NMEA ??` ile, hız ararken gelen ham baytlar da onaltılık olarak yazılır.
- **STATUS:** NO DATA (veri gelmiyor: bağlantıyı kontrol edin, modülün TX ucu IO19'a gider), uydu sayısıyla SEARCHING ya da FIX. Açık havada ilk konum birkaç dakika sürebilir; kapalı yerde hiç konum alınamayabilir.
- Konum alınınca sayfada konum, lokatör, yükseklik, hız, yön ve GPS saati görünür.
- **MY LOCATION FROM GPS** (OFF / AUTO):
  - **AUTO**'ya geçince o anki konum hemen cihazın konumu olur ("GPS" adıyla) ve saklanır. Radar, uzaklıklar, uydu geçişleri, röle görüş hattı ve lokatör bunu kullanır.
  - AUTO açıkken GPS konumu ayardaki yerden 500 m'den çok uzaklaşırsa konum ayarı kendiliğinden yenilenir (en çok 30 saniyede bir). Bu yenilemeler flaşa yazılmaz, çünkü yazım ekranı titretir; açılışta GPS konumu yeniden bulur.
  - **OFF**'ta konum elle girildiği gibi kalır. Tek seferlik kopya için AUTO'ya alıp yeniden OFF yapın.
- **Saat:** WiFi yokken ya da internet saati alınamadığında cihaz saati GPS'ten kurulur: saat hiç kurulmamışsa ya da 2 saniyeden çok kaymışsa (en çok dakikada bir). UTC TIME satırının sonunda saati kimin kurduğu yazar: GPS ya da NTP (internet). İstasyon saati, defter ve uydu geçişleri bu saati kullanır.
- **SKY:** gökyüzü haritası. Dış çember ufuk, içtekiler 30° ve 60° yükseklik, kuzey yukarıda. Yeşil uydular konumda kullanılanlar, sarılar duyulanlar, halkalar görünen ama duyulmayanlar. Sağda sinyal gücü (SNR, dB-Hz; 35 ve üstü iyi). Antenin yerini seçerken işe yarar. NEO-6M yalnızca GPS uydularını verir; GLONASS ya da Galileo veren modüllerde onlar da R, E harfleriyle görünür.

<table><tr>
<td align="center"><img src="img/manual/gps-sky.png" width="240" alt="GPS SKY"><br>SKY (simülasyon verisi)</td>
</tr></table>

## <a id="10-boot-tusu"></a>10. BOOT tuşu

| Basış | İşlev |
|---|---|
| Kısa | Bulunduğunuz modun ana ekranına döner (HAM RADIO sayfalarında ve ortak ayarlarda HOME'a) |
| 1,5 saniye basılı | Dokunmatik testi |

## 11. Sorun giderme

| Belirti | Olası neden ve çözüm |
|---|---|
| Derleme `Bus_RGB` hatasıyla duruyor | Board olarak "ESP32S3 Dev Module" seçin |
| Ekran boş ya da bozuk | Tools > PSRAM: "OPI PSRAM" olmalı |
| Harita her açılışta yeniden iniyor | Partition Scheme: "16M Flash (3MB APP/9.9MB FATFS)" olmalı |
| APRS'te "unverified" | Çağrı işaretini HOME > SETTINGS > ACCOUNTS > CALLSIGN'dan kontrol edin |
| Giden mesaj "NO ACK" | Karşı istasyon o an ağa bağlı değil ya da mesaj almıyor |
| Uydularda "CELESTRAK: ERROR 403" | Veri çok sık istendi; birkaç saat sonra kendiliğinden düzelir. Cihazı tekrar tekrar yeniden başlatmayın |
| Uydu listesi boş, "Calculating passes..." | İlk hesap yarım dakikaya kadar sürebilir |
| Röle listesi boş | WiFi bağlantısını kontrol edip UPDATE'e basın |
| MESH'te "login refused" | MESH SETTINGS altında USER NAME ve PASSWORD'ü kontrol edin |
| Saatler `--:--` | Saat internetten alınır; WiFi bağlantısını kontrol edin |
| Kısa bir an ekran kararıyor | Cihaz belleğe yazıyor (mesaj, harita karosu, ayar); olağandır |

73
