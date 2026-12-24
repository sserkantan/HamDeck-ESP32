# Yapay zekâ yardımcıları için proje rehberi

Bu dosya, bu depoda çalışan yapay zekâ yardımcıları (Claude, Gemini ve ötekiler) içindir. Amaç: her oturumda 25 bin satırı baştan okumadan doğru yere gitmek ve projenin kurallarını çiğnememek. İnsanlar için belgeler: `README.md`, `docs/KULLANIM.md`, `CHANGELOG.md`.

Bir sürüm çıkarırken bu dosyayı da güncelle: dosya haritası, kurallar ve "kartta denendi mi" bölümü eskirse zarar verir.

## 1. Proje bir bakışta

- **Ne:** HamDeck ESP32 (eski adı EVBoard AirRadar), ESP32-S3-LCD-EV-Board için Arduino yazılımı. Modlar: uçak radarı (ADS-B), APRS, MESH (Meshtastic, MQTT üzerinden), uydular, DMR dinleme, HAM RADIO araçları, GPS.
- **Sahibi:** Sabri Serkan Tan, TA6SST. Türkçe yazar, çoğu zaman telefondan. Cevaplar kısa, sonuç başta olmalı.
- **Donanım:** ESP32-S3 N16R16 (16 MB flaş, PSRAM), SUB2 480×480 ekran (GC9503, FT5x06 dokunmatik). SUB3 800×480 desteği kodda var ama hiçbir kartta denenmedi. Ses: ES8311 (çıkış), ES7210 (mikrofon). GPS: NMEA, IO19, yalnızca alış.
- **Dil:** cihaz ekranındaki yazılar kodda İngilizce yazılır; kullanıcı Türkçe'yi seçebilir (5.60, `82_dil.ino`). Ekrana çizilen yeni SABİT metin `tr("...")` ile sarılır ve karşılığı `dil/tr.txt`'ye eklenir, sonra `python3 scripts/dil_uret.py` (kurallar `82_dil.ino` başında: aynı % belirteçleri, eş sesliler, iki baytlık harfler, `tr` adlı yerel değişken yok). Ağdan / kullanıcıdan gelen metin sarılmaz. Kod yorumları, belgeler ve commit iletileri Türkçe.
- **Lisans:** GPL-3.0-or-later. `src/ambe/` GPL-2.0-or-later (patent uyarısı README'de).
- **Sürüm:** `EVBoard_AirRadar.ino` içinde `FW_VERSION`. Sürüm geçmişi `CHANGELOG.md`.

## 2. Dosya haritası

```
EVBoard_AirRadar/
├── EVBoard_AirRadar.ino   ana dosya (~19.900 satır): aşağıdaki tabloya bak
├── 40_uydu_ekran.ino      uydu ekranları (geçiş listesi, geçiş sayfası, canlı izleme, alarm). Hesap çekirdeği (satLookAt, satFindPasses, SGP4) ana dosyada
├── 42_uydu_harita.ino     uydu haritası (SCR_SAT_MAP): kapsama alanı, yer izi, karşı istasyonla ortak görüş (satMutualScan), sunAzEl
├── 48_konum.ino           LOCATION sayfası ve istasyon yüksekliği: siteAltM() (MANUAL / GPS ortalaması / Open-Meteo arazi modeli), altService, altRun
├── 50_gps.ino             GPS sayfası, gökyüzü haritası, NMEA okuyucu; gpsHasFix, gpsAltitudeM (canlı), gpsMyPos
├── 55_mors_dtmf.ino       Mors çalıştırıcı, Mors çözücü, DTMF ekranları
├── 58_yardimci_ses.ino    hat üzerinden ses: sınama sayfası (SCR_HELPER_TEST, ht*); ses parçalarını alır / yollar, hoparlörden çalar; LISTEN'de sessizlik kapısı (htGateRun)
├── 58_yardimci_telsiz.ino telsizle konuşma (SCR_RADIO, rd*): kanal, bas-konuş (rdTxStart / rdTxStop, touchHeldMs), mikrofon düzeyi (rdMicFeed, ses görevinde), hafızalı keyer'in telsize gidişi (SCR_RADIO_KEYER, rdKeyStart), kanal listesi (SCR_RADIO_CHANS, NVS rdcn), hoparlör eşiği (NVS rdgt); güvenlik kuralları C6'da (c6_core.h txTick)
├── 58_yardimci_telsiz_kayit.ino  telsiz kaydı ve günlüğü (SCR_RADIO_LOG, HOME > RADIO > LOG; rl*): rlFeed (bağlantı görevinde) halkaya yazar, rlDrain (ana döngü) satır ekler; ses PSRAM'de 8 kHz mu-law, günlük /rlog.dat
├── 59_hesaplar.ino        ACCOUNTS sayfası (SCR_ACCOUNTS, acc*): giriş isteyen hesapların durumu ve kendi sayfalarına bağlantı; accReturn() ile dönüş
├── 58_yardimci_kart.ino   yardımcı kart (ESP32-C6) bağlantısı, S3 tarafı (SCR_HELPER, hk*): Serial2 921600, IO19 RX / IO20 TX; tanışma, nabız, C6 günlüğü
├── 56_keyer.ino           hafızalı keyer (SCR_KEYER): 5 CW metni (NVS kyt0..4, kycu, kywpm) ve 5 ses kaydı (FFat /key1.pcm..), çıkış hoparlör ya da (RADIO > KEYER) telsiz: kyRadioPart; kyWeb* web paneli için
├── 57_aprs_rf.ino         APRS RF çözücü: mikrofondan 1200 baud AFSK / AX.25 (yalnızca dinler)
├── 60_sstv.ino            SSTV alıcı, galeri, gönderme, ekranlar
├── 61_deprem.ino          depremler (SCR_QUAKE, HAM RADIO'da HOME'un solundaki düğme): AFAD servisi (qkJob ana dosyada / qkRun / qkParse), uyarı (qkCheckAlerts), HOME satırı (qkHomeLine)
├── 62_gunun_bilgisi.ino   günün bilgisi şeridi (TIPS[], tipText, tipDrawClock) ve saat haritasında ISS (issDrawOnMap); çevrimdışı
├── 63_yarismalar.ino      yarışma takvimi (SCR_HAM_CONTEST, HAM RADIO menüsünde HOME'un sağındaki düğme): WA7BNM RSS (ctJob ana dosyada / ctRun), zaman çözme (ctWindows), liste
├── 64_gzip.ino            gzip açıcı (gzipSize / gzipInflate: düz, sabit ve dinamik Huffman blokları, CRC-32 ve boyut denetimi); durum dosya düzeyinde, aynı anda tek çağrı
├── 65_qr.ino              QR kod üretici (sürüm 3-L, bayt kipi, maske 0; qrMake / qrDraw). OpenCV çözücüsüyle doğrulandı
├── 66_planor_balon.ino    planörler (OGN) ve balonlar (SondeHub): SCR_AIR_XTRA (RADAR MENU > GLIDERS), ognService / ognLine / ognDdbRun (gizlilik), sondeRun (yalnızca UPDATE ile), xtInject (radara ekleme, AircraftPoint.src), xtDrawSymbol
├── 67_balon_takip.ino     tek balonu canlı izleme (SCR_SONDE_TRACK): SondeHub MQTT / WebSocket (stConnect, stWsByte, stMqttByte, stFrame), uçuş kaydı (stHist), rüzgâr katmanları ve iniş tahmini (stPredict; stLanding = sabit rüzgârlı), SondeHub'ın kendi tahmini (spRequest / spRun / spParse / spService, model rüzgârı), ölçümler ve hava profili (saAdd / saAnalyse / sdNote, AIR PROFILE), durum satırı (stStatusText), radarda iz (stDrawRadar), GRAPH, uyarılar, MAP QR
├── 68_acilimlar.ino       VHF / UHF OPENINGS sayfaları: sayfalı liste (drawHamOpen, openTap, openBuildList) ve ayrıntı (SCR_HAM_OPEN_DET: drawOpenDetail, openDetTap, openStationLine); açılışlardaki istasyonların yeri için APRS-IS `b/` süzgeci ve konum belleği (openBudRebuild / openBudChanged / openBudApply, openBudLine, openPosTab). Veri ve indirme (openEvts, openRun, openService) ana dosyada
├── 69_dx_yeni_ulke.ino    DX CLUSTER'da defterime göre yeni ülke / yeni bant (dxnRefresh, dxnState, dxnColor, dxnSpotLine): PFX[] satırı başına bant maskesi, defter imzası değişince yeniden kurulur. Süzgeç bayrağı (dxcNewF) ve DXN_* ana dosyada
├── 70_vhfdx.ino           VHF DX: PSK Reporter MQTT, tropo göstergesi, APRS doğrudan duyum
├── 73_aprs_ag.ino         APRS ağı (SCR_APRS_NET, tek ekran + axView): PHG, frekans, bülten, telemetri (axLine), aktarıcı istatistiği ve kendi paket yolu (aprsNetPath), harita ekleri (aprsXDrawMap)
├── 74_arkadas.ino         arkadaş uyarısı (SCR_APRS_FRIENDS, NETWORK 7. kutu): friendLine (aprsHandleLine + 57_aprs_rf), köşe / HOME / harita uyarısı, NVS frnd / fral, web "friends"
├── 71_iyonosonda.ino      iyonosonda / NVIS (SCR_IONO, PROPAGATION 9. kutu): prop.kc2g.com stations.json (ionoJob / ionoRun), ağırlıklı foF2 / MUF, ionoBandState, ionoNvisBest, ionoLufEst (kaba tahmin). KC2G_API_ALLOWED 1 (açık; 0 ile derlenirse hiç bağlanmaz)
├── 72_rf_baglanti.ino     APRS RF bağlantıları (SCR_RF_LINKS): rfLinksLine yol çözümü, liste, APRS haritası katmanı (rfLinksDrawMap)
├── 76_hava.ino            hava durumu ve yıldırım uyarısı (SCR_FORECAST, PROPAGATION 8. kutu): Open-Meteo forecast (fcJob / fcRun indirme görevinde), fcService, HOME durum satırı (fcHomeText), STATION CLOCK satırı (fcClockLine / fcClockTap), köşe etiketi (fcBadge), NVS fcal
├── 77_yakinlik.ino        APRS yaklaşma alarmı (SCR_APRS_PROX, NETWORK 8. kutu): pxLine (aprsHandleLine + 57_aprs_rf, aprsP dolu), giriş kuralı, köşe / harita notu, NVS pxr / pxg / pxm / pxa
├── 75_tema_dongu.ino      renk temaları (GREEN / AMBER / RED / AUTO NIGHT) ve otomatik sayfa döngüsü
├── 78_kutu_menuler.ino    kutulu menüler: PROPAGATION (SCR_PROP_MENU), DX & LOG (SCR_DX_MENU), SETTINGS, mod menüleri; tileBox / tileIcon / tileAt
├── 79_yayilim_ozet.ino    yayılım özeti ALL VIEW (SCR_PROP_ALL), Ay / EME (çevrimdışı hesap), gösterge açıklama kartları
├── 80_web.ino             web paneli (WEB_PAGE, HTTP sunucusu, /api/...), Web OTA
├── 81_site.ino           site verisi (APRS SETTINGS > SITE DATA, varsayılan kapalı, NVS sited): siteJob / siteRun (görev), siteService (harita doldurma siteApplyNear, geri çekilme, 429), siteTrackOpen / siteDrawMap (istasyon sayfasında TRAIL), siteDrawHeard (MY PACKETS). packets == 0: yalnızca siteden bilinen istasyon
├── 82_dil.ino             arayüz dili (5.60): tr(), langLoad, langNext; tablo src/dil_tr.h (üretilir: dil/tr.txt + scripts/dil_uret.py)
├── 85_kiwisdr.ino         KiwiSDR ile HF dinleme (5.67; SCR_KIWI_LIST, SCR_KIWI): liste (KwListSink akarken çözer, /kiwi.dat, en çok 500 alıcı, uzaklık sırası), bağlantı fetchTask'ta (kwJob; bayrak kalkınca kapanır), IMA-ADPCM 12 → 16 kHz, kwService ses halkasını besler; kwOpenAt spottan açar; NVS kwf / kwm / kws
└── src/
    ├── ambe/              DMR AMBE+2 ses çözücü (mbelib-neo uyarlaması), dmr_ambe.cpp bağlayıcı
    ├── audio_dsp.h        8→16 kHz FIR, DMR tekrar tamponu
    ├── ham_extras.h       HF bant matrisi, FSPL, Koch/Farnsworth, önek ve izleme listesi yardımcıları
    ├── mesh_crypto.h      Meshtastic AES-CTR
    ├── storage_atomic.h   FsLockGuard, .tmp + rename + CRC32 kayıt, fsAtomicRecover
    ├── link_proto.h       S3 - C6 protokolü (COBS, CRC16, TLV, Deframer, SHA-256, güncelleme alanları); HamDeckC6/src/link_proto.h ile BİREBİR AYNI (CI diff ile denetler)
    ├── link_audio.h       ses akışı: ToneGen (sınama tonu) ve AudioMeter (kayıp, kesinti, boşluk, frekans); HamDeckC6/src/ ile BİREBİR AYNI (CI diff)
    └── c6_fw.h            gömülü C6 yazılımı; ELLE DÜZENLENMEZ, scripts/c6_embed.py üretir (boşsa sayfa "NO C6 FW" der)
Code/repeaters.csv         Türkiye röle listesi (cihaz bunu GitHub'dan indirir)
scripts/validate_repeaters.py
docs/KULLANIM.md, docs/MANUAL.md   kullanım kılavuzu (TR / EN), docs/img/manual/ ekran görüntüleri
sketch.yaml (kökte ve sketch klasöründe, aynı olmalı), platformio.ini, .github/workflows/build.yml
```

Ana dosyanın içi, sırayla (satır numaraları kayar; başlığı `grep` ile bul):

| Bölüm | Aranacak başlık ya da ad |
|---|---|
| Ayarlar, pinler, `FW_VERSION` | dosyanın başı |
| Ortak türler ve modüllerin paylaştığı değişkenler | `struct BandSeg` … `struct DxSpot`, "modülünün … tanımları" yorumları |
| APRS çözücü, hava geçmişi | `aprsParseLine`, `struct AprsStation` |
| ADS-B indirme ve çözme | `fetchFromSource` |
| Uydular: TLE, SGP4, geçişler | `satRun`, "Uydu: yörünge hesabı" |
| MESH bağlantısı, yayılım / POTA / açılış verisi | `meshConnect`, `propRun`, `potaRun`, `openRun` |
| **İndirme görevi** (çekirdek 0) | `fetchTask` |
| Radar çizimi, ekran yardımcıları | `drawRadar`, `uiButton`, `uiTitle` |
| WiFi, ayarlar, NVS | `saveSettings`, `loadSettings`, "Kayıtlı WiFi ağları" |
| APRS ekranları, mesajlar, gönderim | "APRS:" başlıkları |
| Ses: I2S, ES8311, mikrofon, DTMF süzgeçleri | `audioTask`, `micFeed`, `sndBegin` |
| DMR: BrandMeister Last Heard, Open Terminal, AMBE görevi | `dmrService`, `otHandle`, `ambeTask` |
| HAM RADIO: saat, işaret istasyonları, bant planı, araçlar | "HAM RADIO", "TOOLS:" başlıkları |
| LOGBOOK, EMERGENCY, DX CLUSTER, röleler, görüş hattı | `qsoLoad`, `dxcService`, `rptLoad`, `losRun` |
| Yayılım, aurora, açılış ekranları, METAR | `drawPropagation`, `drawAurora`, `metarService` |
| MESH ekranları ve mesajlar | "MESH:" başlıkları |
| Açılış ekranı, SYS INFO | `drawHome`, `drawSysInfo` |
| **Ekran geçişi ve dokunma dağıtımı** | `showScreen`, `handleTap` çevresi (`case SCR_…`) |
| `setup` ve `loop` | dosyanın sonu |

## 3. Arduino'nun birleştirme kuralı (modül eklerken ya da taşırken)

Arduino, sketch klasöründeki `.ino` dosyalarını şu sırayla **tek dosya gibi birleştirir**: önce klasörle aynı adlı ana dosya, sonra ötekiler ada göre. Bunun sonuçları:

- **İşlevler** her yerden çağrılabilir: araç bütün işlevler için kendiliğinden prototip üretir.
- **Değişkenler, sabitler ve türler** kullanılmadan önce tanımlanmış olmalıdır. Sekme dosyasındaki bir değişkeni ana dosya kullanıyorsa o tanım ana dosyanın başındaki ortak bloğa alınır. Sekme dosyası ana dosyadaki her şeyi görür.
- Kendi tanımladığın `struct` türünü işlev imzasında kullanma (prototip türden önce üretilir); dizin ya da temel tür geçir, sonucu dosya düzeyinde bir değişkene yaz (örnek: `moonCompute` -> `moonR`), ya da türü ana dosyanın başına koy.
- Sekme dosyaları ada göre sıralı birleşir: bir sekme yalnızca kendinden ÖNCEKİ dosyaların değişkenlerini görür (işlevler her yönde çağrılabilir). Sonraki dosyadaki bir değere ihtiyaç varsa onu veren küçük bir işlev yaz (örnek: `moonTileHint`).
- Tek satıra sığdırılmış işlev tanımı yazma (`static void f() { ... }`); bazı prototip üreteçleri atlıyor. Gövdeyi alt satıra aç.
- **Dosya düzeyindeki bir bildirim satırında, yorumunda bile, `(işlevAdı)` ya da `&işlevAdı` yazma.** Arduino bunu işlev göstericisi sanıp bütün prototipleri o satır numarasına koyar; sekme dosyasının 41. satırıysa ana dosyanın 41. satırına, yani türlerden önceye. Sonuç yüzlerce "was not declared" hatasıdır (5.64.0 ve 5.65.0 böyle derlenmedi). `sim/mkfull.py` bunu denetler.
- Varsayılan bağımsız değişkeni tanıma yazma; dosyanın başındaki bildirimlere yaz ("Varsayılan bağımsız değişkenli işlevler" yorumunun altı).
- Ana dosyayla modül arasındaki bağ yalnızca **işlev çağrısı** olsun. Örnek: `70_vhfdx.ino` için ana dosyada yalnızca `vhfJob` / `vhfWxJob` bayrakları, `SCR_HAM_VHFDX`, ve `vhfService`, `vhfConnect`, `vhfWxRun`, `drawVhfDx`, `vhfTap`, `vhfAprsLine` çağrıları vardır.
- Kod taşırken satırları değiştirme; yalnızca yerini değiştir ve gereken tanımları başa al. Doğrulama: derleme ve bütün testler.

## 4. Çalışma düzeni (bozulması kolay yerler)

- **İki çekirdek.** `loop()` çekirdek 1'de: ekran, dokunma, bütün `…Service()` işlevleri. Çekirdek 0'da `fetchTask` (bütün HTTP indirmeleri ve TCP bağlantı kurma), `audioTask`, `ambeTask`.
- **İndirme kalıbı:** ana döngü `xxxJob = true; xTaskNotifyGive(fetchTaskHandle);` der, `fetchTask` `xxxRun()` çağırır, sonuç `xxxPend…` değişkenlerine yazılır ve `xxxReady = true` olur, ana döngüdeki `xxxService()` sonucu alıp ekranı çizer. Yeni indirme eklerken bu kalıbı kopyala (`losRun` / `losService` en kısa örnek).
- **Ortak tampon:** `tileBuf` (256 KB, PSRAM) bütün indirmelerin tamponudur. `TileBufLock` almadan kullanma; `rptReady` ya da `tileInUse` iken bekle.
- **Kalıcı TCP bağlantıları** (APRS-IS, DX Cluster, MESH MQTT, PSK Reporter): bağlantıyı `fetchTask` kurar, okumayı ana döngü yapar (`dxcConnect` / `dxcService` örnek).
- **Flaşa yazmak ekranı titretir** (RGB panel PSRAM'den sürülür). Kayıtları seyrek yap; tek dokunuşta NVS yazıyorsan önce `lcd.fillScreen(TFT_BLACK)`.
- **Dosya sistemi:** FFat (~9,9 MB). Her erişim `FsLockGuard` ile. Kayıtlar `storage_atomic.h` üzerinden (`.tmp` + yeniden adlandırma + CRC32). **İçinde veri olabilecek bölüm asla kendiliğinden biçimlendirilmez**; biçimlendirme yalnızca FACTORY RESET'tedir. Okunamayan dosyanın üstüne yazma (bkz. `/qso.bad`).
- **Ayarlar:** NVS, ad alanı `airradar`, kısa anahtarlar (ör. `vhfal`, `aual`, `dxch`). Yeni anahtar eklersen FACTORY RESET ve (gizli değilse) web yedeği kapsamını düşün.
- **Bellek:** büyük diziler `ps_malloc` ile PSRAM'e. İç bellek TLS için gereklidir; `String` ile büyük gövde okuma. Birkaç yüz bayttan büyük her tablo modülün `memInit_...` işlevinde `memTab()` ile PSRAM'e ayrılır (`sizeof(Tür) * SAYI`); iç RAM bütçesini (`scripts/bellek_butcesi.txt`) otomatik derleme denetler.
- **Mikrofon:** örnekler ses görevinde `micProcess`'e gelir; hangi çözücünün alacağını `sstvOn` / `dtmfOn` / `afskOn` bayrakları belirler. Mikrofon kullanan yeni bir ekran eklersen `cwService` içindeki "bu ekranlarda mikrofonu kapatma" koşuluna ve ekran uykusunu engelleyen koşula da ekle.
- **Ses:** SSTV gönderimi sırasında (`sstvTxOn || sstvTxCountMs`) başka hiçbir ses çalınmaz ve kodek kazancı değişmez. `sndBegin()` bunu denetler; atlama.
- **`lcd.pushImage`** bayt sırası çevrilmiş RGB565 ister.
- **Renkler tema süzgecinden geçer.** Arayüz rengi üretirken `lcd.color565(r,g,b)` yazma, `uiRgb(r,g,b)` yaz; `TFT_WHITE`, `TFT_YELLOW`, `TFT_CYAN` zaten süzgeçli tanımlardır ve hazır `green…` değişkenleri temaya göre kurulur. Renkleri dosya düzeyinde sabit dizilere koyma (tema değişince güncellenmez). Resim içeriği (SSTV) süzgeçten geçmez. Tema bloğu ana dosyada türlerden sonra, ilk işlev olarak durur: Arduino bütün prototipleri ilk işlevin önüne koyduğu için türlerden önceye işlev yazma.
- **Bellek ayırma.** 4 kB'tan büyük ve yalnızca bir ekranda / özellikte gereken hiçbir şey açılışta ayrılıp tutulmaz; o ekrana girerken ayrılır, çıkarken bırakılır. İç bellekten büyük bir blok alan her yer, sonrasında en az 64 kB kalacağını denetler; kalmıyorsa PSRAM'e gider. Birkaç yüz bayttan büyük her yeni tablo PSRAM'de tutulur (işaretçi + ilk kullanımda `ps_malloc`; örnek `ctMem`, `qkMem`, `xtMem`); `sizeof(dizi)` yerine `sizeof(Tür) * SAYI` yazılır. Simülatör ve CI bunu yakalamaz: bilgisayar derlemesinde `nm -S --size-sort` ile büyük `b` simgelerine bakılır. TLS tamponları PSRAM'e alınmaz (sayfa değişirken ekran kayıyordu).
- **Seri port ve ses yolu.** Yüksek hızlı seri port bayt bayt okunmaz; `read(buf, n)` ile öbek okunur. Ses yolundaki görevlerin öncelik sırası: okuma 3, ses 2; üstteki görev hafif kalmalı.
- **Kesmesi dar sürücüler çekirdek 0'da kurulur.** Ekran çizimi (çekirdek 1) kesmeleri milisaniyelerce kapatır. Zamanı dar kesmesi olan her sürücü (yüksek hızlı UART, ileride I2S / telsiz) çekirdek 0'daki bir görevden kurulur (örnek: `hkRxTask` `hkPortBegin()`'i çağırır).
- **Bağlantı görevi** (`hkRxPump`, `htHandle`'ın akış dalı) ekrana, ayarlara, dosyaya, `Serial.printf`'e dokunmaz; yalnızca ölçer ve `audioPush` çağırır. Görevle ana döngünün ortak değişkenleri `volatile`; sıra başı yazma bittikten sonra ilerletilir.
- **Mesh kaydı (5.63):** iki dosya. Mesajlar `/meshmsg.dat` (sona eklenen sabit boylu `MeshRec`; aynı numaralı sonraki kayıt öncekinin yerine geçer; `meshMsgsSave`), düğümler `/mesh.dat` (sürüm 3; `meshNodesSave`). Mesajın bir alanını değiştiren kod hem `dirty = 1` hem `meshStoreDirty = true` yapar (ilk sayfa değişiminde yazılır); `MeshMsg` alanları değişirse `MESH_REC_MAGIC` değişmeli ve eski kayıt çevrilmeli; düğüm / konum / telemetri değişince `meshMarkNodesDirty()` (15 dakikada bir, uykuda ve OTA öncesi; sayfa geçişini bekletmez). Yeni bir mesh alanı eklerken hangisi olduğuna karar ver.
- **Radar arka planı (5.60.5):** ızgara, halkalar, çapraz, mesafe yazıları ve açı ölçeği `radarBg`'de bir kez çizilir; bunlara yeni bir girdi bağlanırsa `radarBgKeyChanged`'e ekle. Taramanın üstünde kalan katman maskeyle geri yazılır; her karede değişen bir şeyi arka plan işlevlerine koyma.
- **Zaman damgaları.** Dokunma ya da çizim içinde `x = millis()` yazılan bir damga, servis işlevinde `now` ile karşılaştırılacaksa fark işaretli hesaplanır (`(int32_t)(now - x) > N`) ya da damga `now`'dan yazılır. Simülatörde saat tur içinde ilerlemez: yeni servis için testte `xxService(millis() - 7)` çağrısı ekle.
- **C6 güncellemesi** kendiliğinden başlamaz, ekrandan iki dokunuşla onaylanır (UPDATE C6 -> CONFIRM?). "Farklı mı" diye bakılır, "eski mi" diye değil (S3 yazılımı ölçüdür).
- **Kayıt güvenliği.** Kurtarma kopyası silinmez: okunamayan `/qso.dat` boş bir ada taşınır (`/qso.bad`, `/qso.bad1` .. `9`). Eskiyi silmeden önce yeniyi doğrula (`sstvGalAdd` önce dizini yazar, eski dosyalar ancak sonra silinir). Eksik veriyi tam gibi sunma (kısa BMP reddedilir; eski deprem listesi `NOT CURRENT`; yetersiz veride `SD_NONE`). Deprem uyarıları AFAD olay kimliğiyle ayrılır (`qkSeen`), olay saatiyle değil.
- **APRS-IS süzgeci:** `r/` konum ve nesne paketlerini, bir de göndericisinin bilinen konumu alanda olan konumsuz paketleri geçirir. Bültenler `g/BLN*` ile istenir ve dünyadan gelir; `axBulletinWanted` yakın / aynı ülke olanları tutar, `aprsNetPath(..., local)` uzak paketleri istatistiğe katmaz. Süzgece yeni bir küresel öğe eklerken aynı ayıklamayı düşün. `openBudLine()` `aprsHandleLine`'ın başında çağrılır ve alan dışındaki (ya da yeri bilinmeyen) istasyonun paketini yutar; mesajları asla yutmaz, yuttuğu satırı yine `friendLine`'a verir. Bu sırayı bozma.
- **Dünya haritası:** `worldMapBase(x0, y0, unix)` gece tarafını, kıyıları, Güneş'i ve ev konumunu çizer (440×220); STATION CLOCK ve uydu haritası ortak kullanır. Yeni harita sayfası bunu çağırıp üstüne çizsin.
- **Yükseklik:** hesaplarda istasyon yüksekliği gerekiyorsa `siteAltM()` kullan (`gpsAltitudeM()` yalnızca o anki GPS ölçümüdür). Arazi yüksekliği konum başına tek istekle alınır; bu aralığı sıklaştırma.
- **Menüler:** bir menüde hedef yedi, en çok sekiz kutu. Sekize sığmıyorsa alt menü ya da ikinci sayfa ancak proje sahibinin onayıyla yapılır. Dokuzuncu kutu ve menülere alt düğme sıkıştırmak yok. Ağaç `docs/KULLANIM.md` "Menü ağacı" başlığındadır.
- **Simülatör testleri:** görevi beklemek için `usleep` kullanma, `simYield()` ya da `run()` kullan; yeni bir bekleme ilkelini (kuyruk, olay grubu) `simTaskWait` ile bağla. İki çalıştırmanın `run.log` özeti farklıysa belirlenimsizlik geri gelmiştir: önce onu bul. Test sunucusu kendiliğinden APRS canlılık satırı yollamaz; 90 saniyeyi aşan beklemelerde `# aprsc keepalive` satırı ekle.

### Yeni ekran eklemek için denetim listesi

1. `enum` listesinin **sonuna** `SCR_…` ekle (sıra NVS'te ya da testlerde kullanılıyor olabilir).
2. `drawXxx()` yaz: `uiTitle("…")`, içerik, `uiButton(…)`. Renkler: `green`, `greenBright`, `greenDim`, uyarı `TFT_YELLOW`, özel renk `uiRgb(…)`.
3. `xxxTap(int x, int y)` yaz: `inRect(…)` ile düğmeler; BACK bir üst sayfaya `showScreen(…)`.
4. `showScreen` içindeki çizim zincirine ve dokunma `switch`'ine birer satır ekle.
5. Arka planda işi varsa `xxxService(now)` yaz ve `loop()` içine ekle.
6. Sayfaya girişi üst sayfaya ekle. Menüler kutu düzenindedir: yeni bir yayılım sayfası `drawPropMenu` / `propMenuTap`'e, moda özgü sayfa `menuItems` + `drawMenuTiles`'a kutu olarak eklenir (`tileBox`, simge `tileIcon`). Alt alta düğme sırası ekleme.
7. Kılavuzlara (TR ve EN) bölüm, ekran görüntüsü, CHANGELOG, gerekiyorsa README veri kaynakları tablosu.

## 5. Değişmez kurallar

Bunlar proje sahibinin kararlarıdır; gerekçesini bilmesen de uy.

**Gizlilik ve güvenlik**
- Şifreler (WiFi, MQTT, DMR hotspot) ve MESH kanal anahtarı (PSK) yalnızca cihazın kendi klavyesinden girilir. Web paneli bunları göstermez, değiştirmez, yedeğe koymaz. Kullanıcıdan sohbete şifre yapıştırmasını isteme.
- Web paneli yalnızca WEB SETUP sayfası açıkken çalışır; PIN, `Host`/`Origin` denetimi ve gövde sınırı (12 KB, yüklemeler 8 KB'lık parçalarla) korunur.
- Web'den gelen SSTV gönderme isteği ve Web OTA cihazda elle onaylanır.

**Veri servisleri**
- Yeni bir servis eklemeden önce kullanım koşullarını oku; README'deki "veri kaynakları" tablosuna kaynağı ve istek sıklığını yaz. Sayfa kazıma yok; tarayıcı ya da `Origin` taklidiyle engel aşma yok.
- **SOTA** verisi SOTA yönetiminin izni gelene kadar kapalıdır (`SOTA_API_ALLOWED 0`). Açma.
- **İyonosonda (GIRO, prop.kc2g.com üzerinden)** açıktır (`KC2G_API_ALLOWED 1`, 71_iyonosonda.ino): **kullanıcı kararı, 2026-12-13** ("ticari bir ürün değil, eğitim amacıyla geliştiriyoruz"). Dayanak: GIRO verisi CC BY-NC-SA 4.0, eğitim ve ticari olmayan kullanım, kaynak gösterme. Bilinen belirsizlik: KC2G'nin sayfası GIRO erişiminin kendi sitesi için verildiğini yazıyor ve `stations.json` için koşul yayımlamıyor (2026-12-13'te okundu). Koşullar: kaynak yazısı sayfada kalır; istek yalnızca sayfa açıkken, 30 dakikada bir (sıklaştırma, arka planda çekme, başka sayfalara taşıma yok); proje ticarileşirse ya da servis itiraz ederse 0 yapılır.
- **APRS-Agent** (OPENINGS) verisi TA3HX'in izniyle kullanılıyor.
- **PSK Reporter MQTT:** yalnızca 6 m ve 2 m, kendi lokatör karesi ve 8 komşusu, tek bağlantı, artan aralıkla yeniden deneme, ekranda kaynak gösterimi. Bant ya da ülke genelinde abonelik açma.
- **RBN:** doğrudan RBN sunucularına bağlanma; kümenin `set/skimmer` komutunu kullan.
- **TA Mesh** sunucusuna hesap girilmeden bağlanma. Anonim bağlantı yalnızca kullanıcının kendi yazdığı başka sunucuda.
- **Hepburn tropo haritaları** yeniden yayımlanamaz; cihaza alma, yalnızca adres ver.
- **OGN** (glidernet.org/ogn-data-usage): hedef DDB'ye sorulmadan gösterilmez; DDB'ye ulaşılamazsa gizli kalır; stealth / no-track bayraklı paket atılır; cihaz adresi hiçbir alana yazılmaz; OGN verisi saklanmaz, web paneline ya da başka servise aktarılmaz. Varsayılan kapalı.
- **SondeHub** ("do NOT perform regular polls"): `/sondes` yalnızca kullanıcı UPDATE'e basınca, en çok 10 dakikada bir; tahmin yalnızca kullanıcı eylemiyle (`spRequest`); canlı akışta tek konu (asla `sondes/#`), yeniden deneme en erken 60 s, beş hatada kapanır, en çok 6 saat. Uçuş geçmişi istenmez. Balonlar için APRS'e yeni bağlantı ya da süzgeç eklenmez.
- **KiwiSDR:** `*.proxy.kiwisdr.com` ve `*.kiwisdr.com` adreslerine bağlanma (izin listesinde olmayan uygulamanın IP'si 24 saat engellenir). Bağlantı yolu `/<zaman>/SND`: `/kiwi/` ya da `/ws/kiwi/` kullanma, sunucu bunları kendi web sayfası sayar ve sahibinin uygulama sınırı atlanmış olur. Kimlik `HamDeck`; tek bağlantı; kendiliğinden yeniden bağlanma yok; sayfadan çıkınca ve 30 dakika dokunulmayınca kapanır; hareketsizlik sınırını aşan yalancı komut gönderilmez. Liste yalnızca rx.linkfanel.net'ten: sayfa açılınca 24 saatten eskiyse, elle en çok saatte bir; kiwisdr.com/public okunmaz.
- **Yarışma takvimi (WA7BNM RSS):** yalnızca sayfa açıkken ve liste 12 saatten eskiyse istenir; elle en çok saatte bir; arka planda istenmez; ayrıntı sayfaları ayrıştırılmaz; sayfada kaynak adı ve adresi kalır. `CONTEST_RSS_ALLOWED 0` ile kapanır.
- **Proje web sitesi:** cihaz için alınan veri izinleri (APRS-Agent, PSK Reporter vb.) herkese açık bir siteyi kapsamaz; her servisin koşulu ayrıca netleşmeden sitede canlı veri sunma. APRS-IS ve DX Cluster'a kısa aralıklarla bağlanıp kopan vekil yazma.
- ALL VIEW sayfası yeni istek üretmez: alt sayfaların servisleri onu "sayfa açık" sayar ve kendi aralıklarını kullanır. Özet sayfalarına ayrı indirme ekleme.
- Harita karoları (OSM), CelesTrak, adsb.fi, NOAA, pota.app, aviationweather.gov, Open-Meteo: mevcut istek aralıklarını sıklaştırma.

**Radyo ve mevzuat**
- Acil durum frekansı uydurma; kaynağı belli olanları yaz.
- Bant planlarında Türkiye mevzuatı (BTK / KEGM) bağlayıcıdır.
- **Ses yolu (karar 2026-12-12, kullanıcı):** telsiz sesi C6'da sayısallaştırılıp hattan S3'e gider; sesin işlenmesi (hoparlör, mikrofon, AFSK / SSTV / DTMF çözücü ve üreteçleri) EV-Board'da. C6 yalnızca örnekler ve çalar. Ayrıntı `docs/BAGLANTI_PROTOKOLU.md` bölüm 5.1.
- **Yardımcı kart (plan):** ESP32-C6 + S3 arası protokolün tasarımı `docs/BAGLANTI_PROTOKOLU.md` dosyasındadır (taslak, kod yok; açık kararlar bölüm 10). Donanım işine başlamadan önce onu oku; karar değişirse belgeyi güncelle.
- **Radyodan APRS (plan):** incelenen kaynakların notları `docs/BAGLANTI_PROTOKOLU.md` bölüm 12'de. Özet: Esp32AprsAIO GPL-3.0 (ESP32IGate + LibAPRS_ESP32 tabanlı; kod alınabilir ama modem klasik ESP32'nin iç DAC / I2S-ADC'sine bağlı, C6 ve S3'te yok); ESP32s3APRS (F4JMZ) GPL-3.0-or-later ve ESP32-S3 üzerinde: telsiz aşamasında ilk okunacak kaynak (SA868, gönderme I2S PDM TX tek uç + RC, alma adc_continuous 52800 Hz, TXDELAY 900 ms, KISS + USB ses; her dosyada SPDX başlığı); BravoDIGI kapalı (yalnızca ayar fikirleri, KISS); SA818 AT komutları ve aktarıcı / iGate kuralları orada yazılı. Gönderme işlevi eklenirken BTK band planı ve PTT güvenlik kuralları (bölüm 6) geçerli.
- **Ad (5.30.0):** proje **HamDeck ESP32** (eski adı EVBoard AirRadar). Programın kendini tanıttığı bütün yazılar değişti (ekran, web paneli, User-Agent, APRS-IS `vers HamDeckESP32`, PSK Reporter / MESH / BrandMeister kimlikleri, ADIF, dosya adları). **Bilerek değişmeyenler:** NVS ad alanı `airradar` (değişirse ayarlar silinir), sketch klasörü ve `.ino` adı `EVBoard_AirRadar`, `LGFX_EVBoard` sınıfı. **Depo (5.31.0, kullanıcı 2026-12-12):** `sserkantan/HamDeck-ESP32` (eski `ESP32-S3-LCD-EV-Board`); `RPT_URL` ve `USER_AGENT` yeni adrestir. Eski sürümlerdeki cihazlar eski ham adresi kullanır ve GitHub yönlendirmesiyle çalışır: aynı hesapta `ESP32-S3-LCD-EV-Board` adlı yeni bir depo açılırsa bu yönlendirme bozulur. **Yazım (kullanıcı, 2026-12-12):** iki biçim de doğrudur. "HamDeck ESP32" (cihazdaki ve belgelerdeki yazılar) ve "HamDeck-ESP32" (depo adı, web simülatörü). Metinde tam ad bir kez geçtikten sonra kısaca "HamDeck" yazılabilir (sitede "HamDeck'i tarayıcıda deneyin" gibi). Bir yazının içinde tek bir biçim kullanılır.
- **Web simülatörü:** https://hamdeck.serkantan.com.tr/ (başlık "HamDeck-ESP32 Web Simülatörü"). Kaynağı `sim/web/` (5.68.0, 2026-12-24; eski kaynak depoda yoktu, yeniden yazıldı), derlenmişi siteye konur; derleme `sh sim/web/derle.sh` (emscripten 4.0.23). Örnek veriler uydurmadır, saat 2026-12-20 14:50 UTC'den başlar. Kullanıcı istemeden siteye yazılmaz. Ekrana yeni bir servis eklenince `sim/web/web_ana.inc` ve `ornek_uret.py`'ye örneği de eklenir. İki README'de sürüm satırının altında bağlantısı var; README'deki açıklama sitedeki metinle uyumlu tutulur. Sitenin metni değişirse ya da ekrandaki bir özellik değişirse kullanıcıya hatırlatılır.
- **NanoVNA (plan):** USB host ile (çekirdekte `usb/usb_host.h` var; CDC-ACM sınıf sürücüsü yok, yazılacak). GPIO19 şu an GPS RX (`PIN_GPS_RX`): USB hatlarıyla çakışır. Model öğrenilmeden protokol yazılmaz. Fikir: NanoAnaliz (TA1PB; kaynak ve lisans yok, kod alınmaz).
- SA868S / SA818 eklenirse yazılımda 430–440 MHz ile sınırlanır. İki modül de geliyor (VHF + UHF, kullanıcı bildirimi 2026-12-12): VHF modül için frekans kuralı kullanıcıyla kararlaştırılmadan gönderme kodu yazılmaz. Donanım notu (plan): modül çıkışında alçak geçiren süzgeç, PTT / COS LED'leri, kendini sıfırlayan sigorta.
- DMR'da cihaz yalnızca dinler. AMBE kodlayıcı ekleme.
- Deprem sayfası "erken uyarı" demez; ekranda ve belgede "not an early warning" kalır. Yıldırım uyarısı anten / kablo sökmeyi önermez (`do not touch the antenna or its cables`).

**Lisans**
- Lisansı GPL-3.0-or-later ile bağdaşmayan koddan (NC, kapalı, belirsiz lisans) satır kopyalama; yalnızca fikir alınabilir. Başka projelerin ve uygulamaların metinlerini birebir alma.

**Depo**
- README ve kullanıcının yüklediği dosyalar kullanıcınındır: bütününü yeniden yazma, hedefli düzelt.
- `docs/img/mode-page.png` depoda durur, dokunma.
- GitHub'a yalnızca kullanıcı açıkça isteyince gönder.
- Kullanıcıya birleşik (factory / merged) .bin verilmez ve 0x0'a yazdırılmaz: boşlukları 0xFF ile doldurur ve 0x9000'deki NVS'i (bütün ayarları) siler. Yalnızca uygulama 0x10000'e, gerekirse `boot_app0` 0xe000'e. Bir yükleme yolunun neyi sildiğinden emin değilsen söyle.

## 6. Derleme ve doğrulama

- **Çekirdek sürümü uyarısı:** 5.29.1'e kadarki yerel ESP derlemeleri çekirdek **4.0.0** (esp-idf 6.1.1) ile yapıldı; depo ve CI **3.3.13** kullanır. Yerel derleme yalnızca sözdizimi / uyarı denetimidir; ölçüt CI'dır. Yeni ortamda `arduino-cli` + `sketch.yaml` profili tercih edilir.
- **Depodaki derleme:** `arduino-cli compile --profile sub2 EVBoard_AirRadar` (SUB3 için `--profile sub3 --build-property "compiler.cpp.extra_flags=-DFORCE_SUBBOARD=3"`). Kart paketi `esp32:esp32 3.3.13`, LovyanGFX 1.3.1, ArduinoJson 7.4.3; bölümleme `app3M_fat9M_16MB`, PSRAM OPI.
- **GitHub Actions** (`build.yml`) her gönderimde iki profili derler, `scripts/validate_repeaters.py` çalıştırır ve çıktıyı `scripts/ci_paket.sh` ile paketler (birleşik dosya ve bootloader pakete girmez). GitHub Actions her gönderimde derler ve simülatörü çalıştırır; sonucu yeşil olmayan sürüm yayınlanmaz.
- **GitHub Releases** (`build.yml` `release` işi): `main`e gönderimde bütün işler yeşilse `scripts/surum_paketi.py` üç paketi zip yapar (HamDeck S3 SUB2 / SUB3, HamDeck C6), sürüm notunu `CHANGELOG.md`'nin o sürüm bölümünden alır. Yayın yalnızca `sserkantan/HamDeck-ESP32` deposunda ve o `FW_VERSION` daha önce yayınlanmadıysa yapılır; `CHANGELOG.md`'de bölümü olmayan sürümde iş durur.
- **Simülasyon:** davranış testleri (2517 denetim: dokunma akışları, kayıt dosyaları, çözücüler, ağ servislerinin taklitleri, web paneli) **depodadır (2026-12-20): `sim/` klasörü, `sh sim/calistir.sh`** (ayrıntı `sim/README.md`). Son satır `checks passed=N failed=0`; N `sim/denetim_sayisi.txt`'de yazar ve GitHub Actions her gönderimde çalıştırıp karşılaştırır. Yeni test `sim/sim_impl.inc`'e eklenir; sayı değişince `denetim_sayisi.txt`, bu satır ve iki README güncellenir. Test dosyalarının tek kaynağı depodur.
- **Web sayfası:** `WEB_PAGE` içindeki JavaScript değişirse `node --check` ile sözdizimini denetle.
- **Dürüst raporlama:** "derlendi", "simülasyonda geçti" ve "kartta denendi" ayrı şeylerdir. Hangisi yapıldıysa onu yaz. Yapmadığın bir doğrulamayı yapılmış gibi yazma.

