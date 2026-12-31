# Veri kaynakları, teşekkür ve lisans

[← Ana sayfa](../README.md) · [Kullanım kılavuzu](KULLANIM.md) · [English](DATA_SOURCES.md)

## Veri kaynakları

Bu proje aşağıdaki servislerin verisini kullanır. Her birinin kendi kullanım koşulları vardır; cihazı kullanırken onlara uymak sizin sorumluluğunuzdadır.

| Kaynak | Ne için | Not |
|---|---|---|
| [adsb.fi](https://adsb.fi) | Uçak konumları | Kişisel, ticari olmayan kullanım; kaynak belirtmek zorunlu |
| [adsb.lol](https://adsb.lol) | Uçak konumları | |
| [VRS standing data](https://github.com/vradarserver/standing-data) ([adsb.lol](https://github.com/adsblol/vrs-standing-data) sunar) | Uçuş güzergâhları; yalnızca bir uçağın ayrıntı sayfası açılınca tek istek | CC0 |
| [Deutscher Wetterdienst (DWD)](https://maps.dwd.de) WMS, ICON-EU saatlik yağış | Uçak radarındaki yağış tahmini katmanı (kapalı gelir); yalnızca radar ekranı açıkken saatte bir, menzil ya da konum değişince bir görüntü daha | [CC BY 4.0](https://www.dwd.de/DE/service/rechtliche_hinweise/rechtliche_hinweise_node.html): "Deutscher Wetterdienst, modified"; ekranda yazar |
| [EUMETSAT](https://view.eumetsat.int) EUMETView, MTG Lightning Imager (Accumulated Flash Area) | Radardaki yıldırım katmanı ve STORM uyarısı (ikisi de kapalı gelir); son görüntünün saati ve yeni görüntü: radar ya da WEATHER > MORE açıkken 5 dakikada bir, STORM açıkken arka planda 10 dakikada bir (veri tasarrufunda 15); ilk açılışta son 30 dakikanın altı görüntüsü | CC BY 4.0 (EUMETSAT Data Policy, "Core" ürün): "Contains modified EUMETSAT data [yıl]"; ekranda yazar |
| [Open-Meteo](https://open-meteo.com) hava kalitesi (Copernicus CAMS) ve ayrıntılı tahmin | WEATHER > MORE | Ticari olmayan kullanım ücretsiz, CC BY 4.0; "Open-Meteo.com, CAMS ENSEMBLE" ekranda yazar; yalnızca sayfa açıkken 30 dakikada bir birer istek |
| [OurAirports](https://ourairports.com/data/) | Radar haritasındaki meydanlar ve pistler (yazılımın içinde, indirilmez) | Kamu malı |
| [adsbdb.com](https://www.adsbdb.com) | Güzergâh (VRS listesinde yoksa) ve uçak tipi | Gönüllülerin derlediği veritabanı; her zaman doğru değildir |
| [OpenStreetMap](https://www.openstreetmap.org/copyright) | Harita karoları | © OpenStreetMap katkıcıları. Karolar bir kez indirilip cihazda saklanır |
| [Open Glider Network](https://www.glidernet.org) | Planör, yamaç paraşütü ve hafif hava araçlarının konumu (yalnızca OGN açıkken ve RADAR modunda; alan en çok 150 km) | ODbL. Cihaz veritabanındaki gizlilik seçimlerine uyulur; veri saklanmaz ve aktarılmaz |
| OGN cihaz veritabanı (ddb.glidernet.org) | Görülen cihazların gizlilik seçimi ve tescili (yalnızca görülen kimlikler; en sık 20 saniyede bir, en çok 12 kimlik; her cihaz bir kez) | OGN ile aynı kurallar |
| [SondeHub](https://sondehub.org) | Yakındaki meteoroloji radyosondaları ve amatör balonlar; TRACK açıkken izlenen tek balonun canlı akışı | CC BY-SA 2.0. Düzenli sorgu istenmiyor: liste yalnızca UPDATE'e basınca, en çok 10 dakikada bir; canlı izleme önerdikleri WebSocket / MQTT akışından, tek konuya abonelikle. İniş tahmini (`/predictions`) yalnızca kullanıcı isteyince: TRACK'e basınca bir kez ve sayfada tahmin alanına dokununca, aynı balon için en çok 5 dakikada bir; kendiliğinden sorulmaz. Uçuş geçmişi istenmez |
| APRS-IS | APRS istasyonları ve mesajlar; VHF / UHF açılışlarında adı geçen istasyonların konum işareti (süzgece en çok 20 çağrı işareti eklenir); gelen paketlerdeki balonlar BALLOONS listesine de alınır (bunun için bağlantı ya da süzgeç eklenmez) | Lisanslı amatörler içindir |
| Projenin sitesi (hamdeck.serkantan.com.tr) | SITE DATA açıkken: çevredeki APRS istasyonları, bir istasyonun izi, sizi duyanlar (site APRS-IS'i salt okunur dinler) | **Varsayılan kapalı.** Giden: iki ondalığa yuvarlanmış konum ve yarıçap; TRAIL'de istasyonun adı; MY PACKETS'te çağrı işaretiniz. Harita APRS'e girişte bir kez (alan büyürse ya da 10 dakikadan uzun aradan sonra yeniden), duyanlar en çok 5 dakikada bir; hata alırsa 1, 5, 30 dakika bekler |
| Aynı site, cihaz günlüğü (ACCOUNTS > SITE > SEND LOGS) | Hata aramak için cihazın seri konsol satırları | **Varsayılan kapalı.** Giden: konsol satırları, cihazın sitedeki adı ve yazılım sürümü; Wi-Fi adı, mesaj metni, parola ve OGN verisi gitmez, konumlar bir ondalığa kesilir. 5 dakikada bir, hata satırında bir dakika içinde; cevap yoksa aralık 30 dakikaya kadar uzar. Site 14 gün saklar |
| BrandMeister | DMR etkinliği ve ses (Open Terminal) | Belgelenmemiş bir arayüz; değişirse bu mod çalışmaz |
| [CelesTrak](https://celestrak.org) | Uydu yörünge verisi | Aynı veri sık sık istenmemeli; cihaz 12 saatte bir ister, hata alırsa 6 saat bekler |
| [TA3UFS bant planı](https://github.com/firatsoygul/TurkiyeAmatorRadyoBandiPlani) | Türkiye VHF/UHF bant planı | v2024.02.28, GPLv3; yalnızca frekans bilgisi koda yazıldı. Bağlayıcı olan yürürlükteki mevzuattır |
| [IARU Bölge 1](https://www.iaru-r1.org) | HF (2020) ve 50 MHz (VHF Handbook v10.03) bant planı | Yalnızca frekans bilgisi koda yazıldı. Tavsiyedir; BTK tahsisleri bağlayıcıdır |
| [Open-Meteo](https://open-meteo.com) | Röleye görüş hattı ve istasyon yüksekliği için arazi yüksekliği (Copernicus DEM GLO-90); VHF DX tropo göstergesi için basınç seviyesi tahmini; WEATHER sayfası, HOME / saat hava satırı ve yıldırım uyarısı için hava tahmini | Ticari olmayan kullanım ücretsiz, CC BY 4.0 (sayfada "Open-Meteo.com" yazar); profil başına tek istek, yükseklik için konum başına tek istek, tropo için 3 saatte bir, hava tahmini için yalnızca WEATHER / HOME / saat açıkken ya da uyarı açıkken 30 dakikada bir |
| [PSK Reporter](https://pskreporter.info) (Philip Gladstone N1DQ), [MQTT akışı](https://mqtt.pskreporter.info) Tom Fanning M0LTE | VHF DX: 6 m ve 2 m duyum raporları | Yalnızca kendi lokatör karesi ve 8 komşusu, tek bağlantı; koparsa 2 dakikaya kadar artan aralıkla yeniden dener |
| [DXMAPS DX cluster](https://dxmaps.com/dxcluster.html) | DX CLUSTER spotları, RBN skimmer spotları | Telnet, kayıtsız okuma; cihaz spot göndermez. Başka bir küme seçilebilir |
| [rx.linkfanel.net](http://rx.linkfanel.net) (Pierre Ynard) ve [KiwiSDR](http://kiwisdr.com) alıcıları | HF dinleme: alıcı listesi ve ses (yalnızca KIWISDR sayfası açıkken) | Liste: sayfa açılınca 24 saatten eskiyse, elle en çok saatte bir. Ses: aynı anda tek alıcı, sayfadan çıkınca ya da 30 dakika dokunulmayınca kapanır. `*.proxy.kiwisdr.com` alıcılarına bağlanılmaz; sahibinin uygulamalara koyduğu sınıra uyulur |
| [radio-browser.info](https://www.radio-browser.info) ve istasyonların kendi sunucuları | İnternet radyosu: istasyon arama ve ses (WEB RADIO sayfası) | Arama: yalnızca siz isteyince, en çok 100 istasyon; ülke ve tür listeleri önce projenin sitesindeki günlük kopyadan alınır (ülke ve tür dışında bir şey gönderilmez). Çalmaya başlanan istasyon servise bir kez bildirilir (servisin ricası). Ses: aynı anda tek istasyon |
| [Natural Earth](https://www.naturalearthdata.com) | Radar haritası (kıyı, göl, sınır), dünya haritasının kara sınırları, Türkiye il sınırları, çağrı işareti öneklerinin yaklaşık ülke konumu | Kamu malı |
| [NOAA SWPC](https://www.swpc.noaa.gov) | Güneş akısı, Kp, güneş rüzgârı; GOES X-ışını sınıfı ve son patlama (`xray-flares-latest.json`) | Kamuya açık veri; dosya biçimi Mart 2026'da değişti, cihaz iki biçimi de okur; X-ışını dosyası ötekilerle birlikte, sayfa açıkken 30 dakikada bir |
| [WA7BNM Contest Calendar](https://www.contestcalendar.com) RSS akışı | CONTESTS sayfası için yarışma adları ve saatleri | Koşul otomatik erişimi, saydığı kullanımlar dışında yazılı izne bağlıyor; RSS için saydığı kullanım kulüp ve kâr amacı gütmeyen siteler (etiket ve bağlantıyla). Cihaz kullanımı açıkça yer almıyor: **proje sahibinin kararıyla açık**, izin istenmesi öneriliyor. Tek dosya, yalnızca sayfa açıkken ve liste 12 saatten eskiyse; elle en çok saatte bir. `CONTEST_RSS_ALLOWED 0` ile kapatılır |
| [TA73](https://ta73.com.tr/telsiz-cevrimleri) çevrim rehberi | NETS görünümü için Türkiye telsiz çevrimleri | Cihaz bu siteye gitmez: liste 2026-12-15'te elle derlenip depodaki `Code/cevrimler.csv` dosyasına yazıldı (site içeriğini kamuya açık kaynaklardan derlediğini ve ücretsiz sunduğunu yazıyor; yeniden kullanım koşulu yayımlamıyor). Cihaz dosyayı projenin kendi deposundan, yalnızca NETS açıkken ve 24 saatte bir indirir |
| [AFAD](https://deprem.afad.gov.tr) deprem veri servisi | QUAKES sayfası ve deprem uyarısı için son 24 saatin M3+ depremleri | Resmî, anahtarsız servis; AFAD ticari kullanım için kendisine başvurulmasını istiyor (proje ticari değil). ALERT açıkken arka planda 5 dakikada bir (veri tasarrufunda 15), kapalıyken yalnızca sayfa açıkken; elle dakikada en çok bir; DMR modunda istenmez |
| [Kandilli Rasathanesi](http://www.koeri.boun.edu.tr/scripts/lst0.asp) (Boğaziçi Üniversitesi KRDAE) | QUAKES sayfası için isteğe bağlı ikinci kaynak | Kaynak gösterilerek kullanılır; ticari kullanım Boğaziçi Üniversitesi Rektörlüğü'nün yazılı iznini ister ([koşullar](http://www.koeri.boun.edu.tr/sismo/2/copyright/)) |
| [TRT](https://radyo.trt.net.tr/frekanslar) Türkiye'nin Sesi Radyosu frekans tablosu | SWL görünümü için kısa dalgadaki Türkçe yayınlar | Cihaz TRT'ye gitmez: tablo elle derlenip depodaki `Code/yayinlar.csv` dosyasına yazıldı (dönem 25.10.2026 - 28.03.2027; her dönem başında güncellenir). Cihaz dosyayı projenin kendi deposundan, yalnızca SWL açıkken ve 24 saatte bir indirir |
| [BackToSSTV](https://backtosstv.org) | SSTV > EVENTS için etkinlik listesi | Veri [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/); listeye alınırken adlar kısaltılır, bitenler ve iptaller çıkarılır. Cihaz bu servise gitmez: projenin sitesi 6 saatte bir sorar, cihaz sitedeki dosyayı yalnızca EVENTS açıkken ve 12 saatte bir indirir |
| [ARISS](https://www.ariss.org/upcoming-sstv-events.html) ve [AMSAT-F](https://site.amsat-f.org) duyuruları | SSTV > EVENTS için etkinlik tarihleri | Cihaz bu sitelere gitmez: tarih, frekans ve mod elle derlenip depodaki `Code/sstv_etkinlik.csv` dosyasına yazılır. Site yanıt vermezse cihaz bu dosyayı projenin deposundan indirir |
| [GIRO](https://giro.uml.edu) iyonosondaları, [prop.kc2g.com](https://prop.kc2g.com) üzerinden | IONOSONDE sayfası için foF2, MUF(3000), hmF2 | GIRO verisi CC BY-NC-SA 4.0: eğitim ve ticari olmayan kullanım, kaynak gösterme (sayfada yazar). KC2G dosya için ayrıca koşul yayımlamıyor; proje ticari olmadığı için açık. Tek dosya, yalnızca sayfa açıkken 30 dakikada bir. Ticari kullanımda `KC2G_API_ALLOWED 0` ile kapatılır |
| Röle listesi (`Code/repeaters.csv`) | Türkiye röleleri | Telsizcilik.com, TA73, Amatör Telsizcilik, AKRAD ve TRAC sayfalarından derlendi; `scripts/validate_repeaters.py` ile doğrulanır (637 kayıt), sahada doğrulanmadı |
| [AMSAT](https://www.amsat.org/fm-satellite-frequency-summary/) | Uydu frekansları | Koda elle yazıldı (Kasım 2026); frekanslar ve çalışma düzenleri değişebilir |
| [POTA](https://pota.app) | Parklardan yayındaki istasyonlar | 3 dakikada bir (veri tasarrufunda 10 dakikada bir), yalnızca sayfa açıkken |
| [SOTA](https://www.sota.org.uk) | Zirvelerden yayındaki istasyonlar (`api2.sota.org.uk`) | **Kapalı:** SOTA izni gelene kadar hiç bağlanılmaz (`SOTA_API_ALLOWED 0`) |
| [APRS-Agent](https://aprsagent.com) (TA3HX) | VHF/UHF yayılım açılışları | TA3HX'in izniyle; 30 dakikada bir |
| [NOAA Aviation Weather Center](https://aviationweather.gov) | METAR / TAF | Kamuya açık veri; sayfa açıkken 10 dakikada bir. Uçuş planlaması için değildir |
| Sağlık Bakanlığı frekans tablosu | Acil durum frekansları sayfası | Standart ondalıklı CTCSS tonlarıyla; yalnızca dinleme için başvuru |

## Teşekkür

- [LovyanGFX](https://github.com/lovyan03/LovyanGFX) ve [ArduinoJson](https://arduinojson.org)
- Espressif: kart destek paketi ve ekran ile ses çipi sürücüleri (uçlar ve ayar dizileri buradan alındı)
- adsb.fi, adsb.lol, adsbdb ve OpenStreetMap gönüllüleri
- CelesTrak (T.S. Kelso) ve AMSAT; SGP4 için Vallado ve arkadaşlarının yayımladığı yöntem
- APRS-IS sunucu işletmecileri
- BrandMeister ekibi; `callrec` ve `pyspot_rx` projeleri (Open Terminal protokolü bunlardan öğrenildi)
- [OpenDMR](https://github.com/MW0MWZ/OpenDMR) (MW0MWZ), `mbelib-neo` / `mbelib` ve PFFFT geliştiricileri: DMR ses çözücüsü (`mbelib-neo`'nun yerleşik `ecc.c` Golay C0+C1 çözücüsü kullanılır; mükerrer G4KLX `cgolay24128` tabloları kaldırıldı)
- [Inter](https://github.com/rsms/inter) (The Inter Project Authors, SIL OFL 1.1) ve [DejaVu Sans Mono](https://dejavu-fonts.github.io) (Bitstream Vera lisansı): ekran yazı tipleri; lisans metinleri `EVBoard_AirRadar/src/arayuz/` klasöründe
- [micro-mp3](https://github.com/esphome-libs/micro-mp3) (ESPHome; OpenCORE MP3 çözücüsü, Apache-2.0), OpenCORE aacdec (PacketVideo / Android, Apache-2.0) ve [radio-browser.info](https://www.radio-browser.info) gönüllüleri: internet radyosu
- [APRS-Agent](https://aprsagent.com) (TA3HX): VHF/UHF yayılım açılışı verisi ve kullanım izni
- POTA, NOAA SWPC ve NOAA Aviation Weather Center: açık veri servisleri
- Costantino Cerrotta IC8TEM: ES CLOUDS sayfasının fikri ve 2 m kuralı ([E-LAYER ANALYZER](https://github.com/ic8tem/E-LAYER-ANALYZER); kod alınmadı)
- TA3OPS: hafızalı keyer fikri (ESP32-S3 Hafızalı Keyer kullanım kılavuzundan; kod alınmadı)

## Lisans

**GNU GPL v3.0 (`GPL-3.0-or-later`, [LICENSE](../LICENSE)).** `v5.20.0` sürümünden itibaren proje, GPLv3+ kaynak uyarlamaları (`mircemk`), GPLv3 bant planı verisi (`TA3UFS`) ve `GPL-2.0-or-later` lisanslı DMR ses çözücüsü (`EVBoard_AirRadar/src/ambe`, [OpenDMR](https://github.com/MW0MWZ/OpenDMR) / `mbelib-neo`, yerleşik `ecc.c` Golay C0+C1 ile) arasındaki tam lisans uyumu için bütünüyle **GNU GPL v3.0 (`GPL-3.0-or-later`)** ile dağıtılır. 5.8–5.19.1 sürümleri GPL v2.0, daha önceki sürümler MIT lisansıyla yayımlanmıştı.

Çözücü kodu eğitim amaçlı sunulmuştur; AMBE+2 yöntemi bazı ülkelerde patentle korunuyor olabilir. Kullanmadan önce bulunduğunuz yerin kurallarına bakın.
