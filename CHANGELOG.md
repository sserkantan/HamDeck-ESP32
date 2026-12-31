# Sürüm geçmişi

Yeni sürümler üstte. Sürüm numarası cihazda HOME ekranının altında (ve HOME > SETTINGS > SYS INFO sayfasında) yazar.

## 5.84.0
Sporadik E bulutları sayfası. C6 yazılımı 5.83.2 ile aynı (0.8.1); 5.82.1 - 5.83.2 değişiklikleri de bu sürümün içinde.
- **VHF DX > ES CLOUDS (yeni düğme):** VHF DX'e gelen 6 m ve 2 m duyumlarından sporadik E bulutlarının yeri. Haritada bulutlar ve duyulan yollar; listede her bulutun karesi, uzaklığı ve yönü, en az foEs, 2200 km için MUF, sizin o bulutla ulaşabileceğiniz en yüksek frekans ve sinyalin ineceği uzaklık, duyum sayısı ve gidişi (`NEW`, `RISING`, `STEADY`, `FADING`).
- 6 m'de 450 - 500 km'lik kısa bir atlama duyulursa ya da aynı bulutta 2 m sinyali varsa sayfa 2 m'yi ayrıca yazar. VHF DX'teki bant kutuları da bulutu gösterir.
- Değerler hesaptır, ölçüm değildir ve alt sınırdır. Tek duyum bulut sayılmaz. Yalnızca bölgenize gelen ya da bölgenizden duyulan sinyaller kullanılır; başka yerdeki bulutlar görünmez.
- Yeni bir servise bağlanılmaz, istek sayısı değişmedi.
- Fikir ve 2 m kuralı: Costantino Cerrotta IC8TEM, E-LAYER ANALYZER (kod alınmadı).
- Simülasyon: 3025 denetim geçti. GitHub Actions'ta derlendi (SUB2, SUB3 ve C6). **Kartta denendi (kullanıcı, 2026-12-31, SUB2): çalışıyor.** Aşağıdaki 5.82.1 - 5.83.2 değişiklikleri için de geçerlidir. ES CLOUDS'taki değerler gerçek bir açılışla karşılaştırılmadı.

## 5.83.2
Telsize giden ses daha gür. C6 yazılımı 0.8.1: **C6'yı da güncelleyin** (SETTINGS > C6 BOARD > UPDATE C6).
- **PCM5102:** çıkış düzeyi iki katına çıktı (+6 dB). MIC LEVEL 5 artık eskiden 10'un verdiği düzeyi verir. Ses bozuk gelirse MIC LEVEL'ı düşürün. GPIO18 çıkışı değişmedi.
- **RADIO KEYER > VOICE:** kayıtlar mikrofondaki gibi yükseltiliyor; önceden mikrofondan kısık gidiyordu.
- Simülasyon: 3003 denetim geçti. **Kartta denenmedi.**

## 5.83.1
Telsize giden konuşma daha gür. C6 yazılımı değişmedi (0.8.0).
- **RADIO > HOLD TO TALK:** deneme tonu iyi duyulurken konuşma az ve derinden geliyordu, çünkü konuşmanın ortalaması tepesinin çok altındadır. Kısık heceler artık daha çok yükseltiliyor (en çok 16 dB), 250 Hz'in altı kesiliyor ve konuşmanın tepesi 2,5 dB artıyor. Yapay konuşma sesiyle hesapta ortalama düzey yaklaşık 6 dB (iki kat) arttı.
- Konuşma aralarında oda sesi de daha çok duyulur. Rahatsız ederse MIC LEVEL'ı düşürün.
- Deneme tonu ve KEYER değişmedi.
- Simülasyon: 3003 denetim geçti. **Kartta denenmedi.**

## 5.83.0
Telsize giden ses harici PCM5102 ses çeviricisinden de verilebilir. C6 yazılımı 0.8.0: **C6'yı da güncelleyin** (SETTINGS > C6 BOARD > UPDATE C6).
- **SETTINGS > C6 BOARD > RADIO MIC OUTPUT:** GPIO18 (hazır değer, eski devre) ya da PCM5102. Seçim saklanır, sonraki göndermede geçerli olur. PCM5102 takılı değilse GPIO18'de bırakın.
- **Neden:** GPIO18'in sesi kartın 3,3 V hattındaki gürültüyü de taşıyordu; yayında 1000 Hz civarında bir ses duyuluyordu. R2 sökülünce parazit kesildi, yani yol buydu.
- **Bağlantı:** VIN > 5V, GND ve SCK > GND, BCK > GPIO6, LCK > GPIO7, DIN > GPIO2; L çıkışı 470 Ω ile C3'e, R2 sökülür. Ayrıntı kılavuzda.
- Ses düzeyi iki çıkışta yakındır, PCM5102'de tizler biraz daha açık gelebilir.
- Simülasyon: 3002 denetim geçti. **Kartta denendi (kullanıcı, 2026-12-30): PCM5102 modülün R çıkışından ses verdi, L çıkışından gelmedi.**

## 5.82.1
Telsize giden mikrofon sesi daha dolgun ve daha anlaşılır. C6 yazılımı değişmedi (0.7.0).
- **RADIO > HOLD TO TALK:** ses karşıda derinden geliyordu. Tizler artık biraz açılıyor (çıkıştaki süzgeç 3 kHz'i hesapla 8 dB kadar kısıyordu, bunun 5 dB'i geri veriliyor) ve kısık heceler en çok 6 dB yükseltiliyor. En yüksek düzey aynı: onu yine MIC LEVEL belirler.
- Deneme tonu ve KEYER değişmedi.
- Simülasyon: 2993 denetim geçti. **Kartta denenmedi.**

## 5.82.0
Birim ve saat dilimi için seçim sayfaları, hızlı uydu geçiş hesabı, ADSB.LOL düzeltmesi. 5.81.0 ve 5.81.1 de bu sürümün içinde. C6 yazılımı değişmedi (0.7.0).
- **SETTINGS > UNITS ve TIME ZONE artık seçim sayfası açar.** Eskiden kutuya her dokunuş sıradaki seçeneğe geçiyordu, yanlışlıkla dokununca değişiklik fark edilmiyordu. Şimdi seçenekler birlikte görünür, seçili olan doludur; seçilmeden hiçbir şey değişmez.
- **Uydu geçiş hesabı hızlandı; yöntemi seçilebilir.** SATELLITE SETTINGS > PASS CALCULATION: `FAST` (yeni, açık gelir) ya da `PRECISE` (önceki yöntem). Kart günlüğünde önceki hesap 8 uydu için 30,0 saniye ölçüldü ve bu sürede öteki indirmeler bekliyordu; işlem sayısı yaklaşık 6,5 kat azaldığı için FAST'ın 5 saniye kadar sürmesi bekleniyor (kartta ölçülmedi).
- Bilgisayarda iki yöntem 11.522 geçişte karşılaştırıldı: eksik ya da fazla geçiş yok; doğuş, batış ve tepe saatleri en çok 1 saniye, en yüksek açı en çok 0,11° ayrılıyor.
- Seri günlükteki `Uydu gecisleri` satırı yöntemi de yazar (`hizli` / `hassas`).
- **Düzeltme (kart günlüğünde görüldü, 2026-12-29): ADSB.LOL yaklaşık 1,5 saat sonra kesiliyordu.** Sunucu bir adrese günde 500 istek veriyor, kart 10 saniyede bir soruyordu; hak bitince `429` geliyordu. ADSB.FI cevap verirken artık 3 dakikada bir sorulur (günde en çok 480 istek); ADSB.FI cevap vermezse ya da yer / menzil değişirse beklenmez. Yalnızca ADSB.LOL'da görünen uçak son cevaptan sonra 90 saniye tahmini konumla sürer, sonra bir sonraki soruya kadar listeden düşebilir.
- Simülasyon: 2991 denetim geçti.
- GitHub Actions'ta derlendi (SUB2, SUB3 ve C6). **Kartta denendi (kullanıcı, 2026-12-29, SUB2):** seçim sayfaları, uydu geçiş hesabı, yağış ve yıldırım katmanları, WEATHER > MORE çalışıyor. ADSB.LOL'un saatler sonra da `429` vermediği henüz görülmedi (deneme kısa sürdü).

## 5.81.1
Radardaki yağış artık hava modelinden geliyor. C6 yazılımı değişmedi (0.7.0).
- **Yağış yanlış yerde görünüyordu:** RAIN katmanı EUMETSAT'ın uydu tahminini çiziyordu ve bu tahmin yağışı çoğu yerde kaçırıyordu. Yerine Alman Meteoroloji Servisi'nin (DWD) ICON-EU modelinden içinde bulunulan saatin yağış tahmini geldi. 29 Aralık 2026 10.24'teki Meteoroloji radar görüntüsüyle karşılaştırınca uydu yağışın %29'unu, model %85'ini yakaladı; modelin yağış gösterdiği yerlerin %37'sinde radarda yağış yoktu (tek an, tek görüntü).
- Satırın adı RAIN (FORECAST) oldu. Sol altta tahminin saati yazar (`RAIN 10-11`). Renkler: seyrek mavi 2 mm'den az, sık mavi 2 - 5, sarı 5 - 10, kırmızı 10 mm ve üstü.
- Tahmindir, hava radarı ölçümü değildir; tek bir sağanağın yeri sapabilir.
- Saatte bir küçük görüntü iner (önceden 10 dakikada bir).
- Simülasyon: 2970 denetim geçti.
- Ayrı yayınlanmadı; 5.82.0 ile birlikte çıktı ve kartta onunla denendi.

## 5.81.0
Uydunun gördüğü yıldırımlar radarda ve uyarıda; hava sayfasında yeni ayrıntılar. C6 yazılımı değişmedi (0.7.0).
- **Radarda yıldırım (kapalı gelir):** RADAR SETTINGS ikinci sayfa > LIGHTNING (SATELLITE). Meteosat-12 uydusunun son 30 dakikada gördüğü şimşekler: sarı son 15 dakika, yeşil daha eski. Altta son görüntünün saati yazar.
- **Yakında şimşek görülünce uyarı:** WEATHER > STORM açıksa, 50 km içinde şimşek görüldüğünde ses verir; uzaklığı, yönü ve kaç dakika önce olduğu WEATHER, HOME ve saat sayfasında yazar. STORM şimdiye kadar yalnızca tahmine bakıyordu. Açıkken arka planda 10 dakikada bir küçük bir görüntü indirilir.
- **WEATHER > MORE (yeni düğme):** çiy noktası, bulut, görüş; önümüzdeki 24 saatin en düşük görüşü, karı ve fırtına enerjisi (CAPE); Avrupa hava kalitesi endeksi, PM2.5 / PM10 ve çöl tozu. Yalnızca sayfa açıkken indirilir.
- Uydu görüntüsü 10 - 15 dakika geriden gelir ve buluttaki ışığı gösterir: erken uyarı değildir, yere düşen nokta değildir.
- Veri: EUMETSAT (CC BY 4.0), Open-Meteo ve Copernicus CAMS. Fikir: Hava Forum PRO (veri ya da kod alınmadı).
- Simülasyon: 2967 denetim geçti (32'si yeni).
- Ayrı yayınlanmadı; 5.82.0 ile birlikte çıktı ve kartta onunla denendi.

## 5.80.0
SSTV sayfasında etkinlik listesi. C6 yazılımı değişmedi (0.7.0).
- **SSTV > EVENTS (yeni sekme):** uydulardan ve ISS'ten duyurulan SSTV yayınları; ad, frekans, mod, tarih (UTC) ve kaynak. Süren etkinlik sarı ve en üsttedir, kalan süresi yazar; biten etkinlik listeden düşer. Saati duyurulmamış etkinlikte geri sayım yapılmaz, yalnızca gün yazar.
- **İlk liste (2026-12-28'de derlendi):** QMR-KWT-2 (RS95S) birinci yıl yayını 28 - 29 Aralık; ISS'ten ARISS Series 36, 31 Aralık - 7 Ocak; UmKA-1 (RS40S) 1 - 3, 6 - 7 ve 9 - 10 Ocak.
- **Liste kendiliğinden güncellenir:** projenin sitesi 6 saatte bir [BackToSSTV](https://backtosstv.org)'nin açık listesini (CC BY 4.0) ve depodaki elle derlenen `Code/sstv_etkinlik.csv` dosyasını birleştirir; iptal edilen yayın listeden düşer. Cihaz listeyi siteden, site yanıt vermezse depodan alır; yalnızca EVENTS açıkken, 12 saatte bir. Yeni etkinlik için yazılım güncellemesi gerekmez.
- SSTV sekmeleri dörde çıktı, bu yüzden daraldı.
- 5.79.1'in düzeltmeleri de bu sürümdedir: ADSB.LOL'dan uçak yeniden gelir, yanlış `BELLEK ALINAMADI` satırı kalktı.
- Simülasyon: 5.79.1 ile birlikte 2935 denetim geçti (29'u bu sürümde yeni).
- Derlemeyi GitHub Actions yapar (SUB2, SUB3 ve C6). **5.79.1 ve 5.80.0 kartta denenmedi.**

## 5.79.1
Uçak verisinin ikinci kaynağı yeniden çalışıyor, günlükteki yanlış bellek alarmı kalktı. C6 yazılımı değişmedi (0.7.0).
- **Düzeltme (kart günlüğünde görüldü): ADSB.LOL'dan uçak gelmiyordu.** Sunucu HTTP/1.0 isteğini `426 Upgrade Required` ile geri çeviriyor; bu kaynağa artık HTTP/1.1 ile sorulur. Radar iki ağın uçaklarını yeniden birleştirir.
- **Düzeltme: radara her girişte yazılan `BELLEK ALINAMADI: 180736 bayt` satırı hata değildi.** Kod yalnızca iç bellekte yer var mı diye bakıyordu. Böyle denemeler artık günlüğe ve siteye giden hata satırlarına yazılmaz; gerçek bellek hataları yazılır.
- Simülasyon: 2906 denetim geçti (6'sı yeni). Sunucunun 1.0'a 426, 1.1'e uçak listesi verdiği gerçek sunucuyla doğrulandı.
- Ayrı yayınlanmadı; 5.80.0 ile birlikte çıktı. **Kartta denenmedi.**

## 5.79.0
Uçak radarının altında harita, daha doğru güzergâhlar ve ekran kaymasına karşı bir deneme. C6 yazılımı değişmedi (0.7.0).
- **Radar haritası:** kıyılar ve göller, ülke sınırları, Türkiye il sınırları, meydanlar (ICAO kodu) ve pistler. Veri yazılımın içindedir, internetten bir şey istenmez. RADAR SETTINGS > MAP: MAP + AIRPORTS (ilk hâli) / ON / OFF.
- **Yağış katmanı (kapalı gelir):** RADAR SETTINGS ikinci sayfa > RAIN (SATELLITE). EUMETSAT'ın uydudan yağış tahmini haritanın altına noktalı çizilir: seyrek mavi hafif, sık mavi orta, sarı kuvvetli, kırmızı çok kuvvetli. Sol altta görüntünün saati yazar. Açıkken 10 dakikada bir, yalnızca radar ekranında indirilir. Hava radarı ölçümü değildir; en son görüntü yaklaşık 20 dakika öncesine aittir.
- **Güzergâh:** önce VRS listesine (CC0, adsb.lol sunuyor), orada yoksa ya da uçağın yönüyle bağdaşmıyorsa adsbdb'ye sorulur. Aktarmalı uçuşta bütün meydanlar yazılır (ör. `DXB > IST > CGN`). Listeye ulaşılamadığında artık "kayıt yok" yerine "sorgu başarısız" yazar.
- **Bellek denetimi:** "en büyük boş blok" sorgusu belleği kilitleyip baştan sona geziyordu; 5 saniyede bir ve şifreli bağlantıların her bellek isteğinde yapılıyordu. Yerine kısa bir deneme isteği kondu. Ara sıra görülen ekran kaymasına karşı; kart denemesinde kayma sorunu görülmedi.
- Tarama izinin tonu 7'den 6'ya indi (boşalan renk kıyı çizgisinin).
- Fikirler: delphicchen/esp32_flight_radar (CC BY-NC-SA; kod alınmadı). Harita verisi: Natural Earth ve OurAirports (kamu malı); flaşta yaklaşık 142 kB.
- Simülasyon: 2900 denetim geçti (46'sı yeni).
- Gerçek derleme: Actions'ta derlendi (SUB2 ve SUB3).
- **Kartta denendi (kullanıcı, 2026-12-28, 5.79.0 ile):** açılış, radar haritası, güzergâh, ekran kayması ve yağış katmanı sorunsuz.

## 5.78.0
Yeni görünüm, görünüm ayarları ve üst kenardan çekilen hızlı ayar paneli. C6 yazılımı değişmedi (0.7.0).
- **Bütün sayfalar yeni görünümde:** yumuşak kenarlı yazı, dolgulu kutu ve düğmeler, ON / OFF anahtarları. Sayfaların düzeni, düğmelerin yeri ve menüler aynı.
- **LOOK sayfası (SETTINGS > DISPLAY > THEME & CYCLE > LOOK):** biçim (FILLED / OUTLINE), köşe (ROUND / SQUARE), yazı tipi (MODERN / MONO / CLASSIC) ve renk teması seçilir, altta örneği görünür. OUTLINE ile CLASSIC birlikte eski görünüme döner. Seçim saklanır.
- **Hızlı ayar paneli:** ekranın en üst kenarından aşağı çekince açılır; sayfadan çıkmadan ses düzeyi değişir. MUTE, saat, Wi-Fi gücü, SOUND, LOOK, SCREEN OFF ve HOME düğmeleri de oradadır. Yukarı çekince, altına dokununca ya da 15 saniye dokunulmayınca kapanır. Klavyede, telsize ya da SSTV gönderirken ve Wi-Fi kurulumunda açılmaz.
- **KIWISDR:** S ölçeği yazıldı, çalınan frekansın bandı dolu düğmeyle gösteriliyor.
- Görünüm tek yerden değişir: `src/arayuz/arayuz.h` ve `05_arayuz.ino`.
- Radar ekranının yazıları eski yazı tipinde kaldı (radar 16 renkli ayrı bir tuvale çizilir); radar üstünde panel açıkken radar durur, kapanınca sürer.
- Üst kenardaki (ilk 26 piksel) dokunuş artık parmak kalkınca işlenir.
- Yazı tipleri: Inter (SIL OFL 1.1) ve DejaVu Sans Mono; flaşta yaklaşık 170 kB.
- Simülasyon: 5.77.0 ile birlikte 2854 denetim geçti (48'i yeni).
- Gerçek derleme: burada derlenmedi; Actions'ta denetlenecek.
- **Kartta denendi (kullanıcı, 2026-12-28, 5.79.0 ile):** yeni görünüm, hızlı ayar paneli ve LOOK sayfası sorunsuz.

## 5.77.0
İkinci deprem kaynağı ve tahminden hava uyarısı. C6 yazılımı değişmedi (0.7.0).
- **QUAKES > AFAD / KANDILLI (sağ üstte):** deprem listesi istenirse Boğaziçi Üniversitesi Kandilli Rasathanesi'nden gelir. İlk hâli AFAD.
- **WEATHER > WARN (OFF / SOUND / SILENT; kapalı gelir):** önümüzdeki 24 saatin tahmininde kuvvetli rüzgâr (hamle 60 km/h), yoğun yağış (saatte 10 ya da günde 30 mm) ya da don varsa sayfada ve HOME'un alt satırında yazar. Resmî uyarı değildir, ölçütler bu projenindir.
- WEATHER sayfasındaki STORM ALERT düğmesinin adı STORM oldu.
- Simülasyon: 2806 denetim geçti (25'i yeni).
- Kandilli sayfası geliştirme ortamından açılamadı: biçimi arama sonuçlarındaki kopyadan bilindi, gerçek sayfayla denenmedi.
- Gerçek derleme: Actions'ta denetlenecek.
- **Kısmen kartta denendi (kullanıcı, 2026-12-28, 5.79.0 ile):** Kandilli listesi sorunsuz. Hava uyarısı (WARN) denenmedi.

## 5.76.0
SSTV alıcısında otomatik eğim düzeltme. C6 yazılımı değişmedi (0.7.0).
- **AUTO SLANT (HAM RADIO > TOOLS > SSTV, sağ altta; açık gelir):** resim bitince bütün satırların eşzamanından tek bir zaman eğrisi çıkarılır ve resim yeniden çizilir. Saat farkından gelen eğim, uydu geçişindeki Doppler kıvrımı ve gürültüde titreyen satırlar düzelir. Galeriye düzeltilmiş resim girer; düğmede ölçülen fark (ppm) yazar.
- Ses arada kesildiyse ya da eşzaman çok zayıfsa resme dokunulmaz (`NO FIX`).
- Resim süresince PSRAM'de en çok 2,2 MB geçici yer kullanılır, resim bitince bırakılır; yer yoksa alıcı eskisi gibi çalışır.
- Simülasyon: 2781 denetim geçti (10'u yeni). 10 modun hepsi saat farkı, ISS benzeri Doppler ve gürültü eklenmiş yapay sinyalle ayrıca denendi.
- Gerçek derleme: Actions'ta denetlenecek.
- **Kartta denenmedi (kullanıcı, 2026-12-28, 5.79.0 ile):** AUTO SLANT menüde görünüyor, resim alınarak denenmedi.

## 5.75.0
Sitedeki cihaz hesabıyla sürüm haberi, ayar yedeği ve radyo favorileri. Haber kapalı gelir, ötekiler yalnızca düğmeyle çalışır. C6 yazılımı değişmedi (0.7.0). Sitede hdapi 0.7 gerekir.
- **SETTINGS > ACCOUNTS > SITE > MORE (yeni sayfa).**
- **NEW VERSION NOTICE:** açıkken cihaz günde bir sorar; daha yeni sürüm varsa HOME'un alt satırında yazar. Kurulum elle yapılır.
- **SEND SETTINGS BACKUP / RESTORE SETTINGS:** web panelindeki yedekle aynı içerik siteye gider ve geri alınır. Parolalar yedekte yoktur; konum, çağrı işareti ve Wi-Fi adları vardır.
- **SEND / GET RADIO FAVORITES:** favoriler sitede sıralanır, elle eklenen istasyonlar listeye katılır ve cihaza geri alınır.
- Yanıtlar da imzalıdır: imza tutmazsa ayar ya da liste kullanılmaz. Site cihazda kendiliğinden bir şey değiştiremez.
- **SEND LOGS** gönderilerine boş bellek, Wi-Fi gücü ve çalışma süresi eklendi; yönetim sayfası bunları gösterir.
- Sitede elle eklenen istasyonlar çalınınca radio-browser.info'ya bildirilmez.
- Simülasyon: 2771 denetim geçti (28'i yeni). Site testi (yerel PHP): 153 geçti.
- Gerçek derleme: Actions'ta derlendi (SUB2 ve SUB3).
- **Kısmen kartta denendi (kullanıcı, 2026-12-28, 5.79.0 ile):** SITE > MORE'dan ayar yedeği gönderme sorunsuz. Geri yükleme, favoriler ve sürüm haberi denenmedi.

## 5.74.0
Cihazın günlüğü projenin sitesine gönderilebilir, röle listesi siteden alınabilir. İkisi de kapalı gelir. C6 yazılımı değişmedi (0.7.0).
- **SETTINGS > ACCOUNTS > SITE (yeni sayfa):** sitenin adresi, cihazın sitedeki kullanıcı adı ve parolası, SEND LOGS ve REPEATER LIST. TEST düğmesi hesabı dener ve sonucu yazar. SITE DATA ve hazır radyo listeleri de aynı adresi kullanır.
- **SEND LOGS (OFF / ERRORS / ALL):** seri konsola yazılan satırlar 5 dakikada bir, hata satırları bir dakika içinde siteye gider. Cihaz çökerse çökmeden önceki son satırlar yeniden açılınca gönderilir. Site cevap vermezse aralık uzar; radar ve APRS beklemez.
- **Gönderilmeyenler:** Wi-Fi adları, mesaj metinleri, parolalar, GPS cümleleri, dokunma yerleri ve planör (OGN) verisi satırlardan çıkarılır; konumlar bir ondalığa (yaklaşık 10 km) kesilir.
- **Parola ağdan geçmez:** her gönderi parolayla imzalanır.
- **REPEATER LIST (GITHUB / SITE):** SITE seçiliyken liste siteden gelir, site cevap vermezse GitHub'dan alınır. Web panelinden yüklenen özel liste önceliğini korur.
- Simülasyon: 2743 denetim geçti (56'sı yeni). İmza, sitedeki PHP kodunun hesabıyla karşılaştırıldı.
- Gerçek derleme: burada derlenmedi; Actions'ta denetlenecek.
- **Kısmen kartta denendi (kullanıcı, 2026-12-28, 5.79.0 ile):** SITE sayfasındaki TEST sorunsuz. SEND LOGS ve siteden röle listesi denenmedi.

## 5.73.1
WEB RADIO'da istasyon listesi indirilirken bildirilen sıfırlanma için. C6 yazılımı değişmedi (0.7.0).
- **Liste parça parça işlenir:** 150 istasyonun cevabı (yaklaşık 175 kB) önce bütün olarak indirilip tek seferde çözülüyordu ve bu sırada işlemci çekirdeği hiç bırakılmıyordu; 5 saniyeyi bulursa kartın bekçisi yeniden başlatır. Artık istasyonlar inerken tek tek çözülür, her parçada çekirdek bırakılır.
- **Hazır liste:** ülke ve tür listeleri önce projenin sitesinden, günde bir hazırlanan küçük dosyadan alınır (Türkiye listesi 173 kB yerine 21 kB). Dosya yoksa, bir haftadan eskiyse ya da site cevap vermezse eskisi gibi radio-browser.info'ya sorulur; ada göre arama hep oraya gider.
- **Seri günlük:** kart çökme ya da bekçi yüzünden yeniden başladıysa açılışta `Son cokme kaydi` satırı hangi görevde ve nerede durduğunu yazar. `Radyo listesi` satırında boyut, süre, iç bellek ve yığın payı var.
- Sıfırlanmanın nedeni günlükle doğrulanmadı: gelen günlükte sıfırlanma anı yoktu.
- Simülasyon: 2687 denetim geçti (10'u yeni).
- Gerçek derleme: Actions'ta derlendi (SUB2 ve SUB3).
- **Kartta denendi (kullanıcı, 2026-12-27): sorun çözüldü.**

## 5.73.0
Arayüz dili tamamlandı (İngilizce / Türkçe). C6 yazılımı değişmedi (0.7.0).
- **Cihaz ekranı:** çevrilmemiş ayrıntı satırları, tablo başlıkları, durum ve hata yazıları Türkçe (tablo 1593 satırdan 2377 satıra çıktı). Ülke ve DXCC adları, çağrı işaretleri, birimler, servis adları ve ağdan gelen metinler olduğu gibi kalır.
- **Web paneli:** cihazın dilini izler; Türkçe seçiliyse başlıklar, açıklamalar, düğmeler, onay soruları ve hata iletileri Türkçedir.
- **Web paneli, telefonda:** arkadaş uyarısının sekiz kutusu dar ekranda artık taşmıyor, alt satıra geçiyor.
- **Türkçe Q klavye:** arayüz Türkçeyken MESH mesajında ve internet radyosu istasyonu aramasında açılır (ğ ü ş ı i ö ç). Çağrı işareti, APRS mesajı, konum adı ve parola alanları İngilizce klavyeyle kalır.
- **800x480 ekran (SUB3):** yan paneldeki yazıların iki dilde de sığdığı simülatörde ölçüldü.
- Simülasyon: 2677 denetim geçti (18'i yeni). Panel ayrıca tarayıcıda örnek veriyle denendi.
- Gerçek derleme: burada derlenmedi; Actions'ta denetlenecek.
- **Kartta denenmedi.**

## 5.72.0
Menü düzeninden kalanlar. C6 yazılımı değişmedi (0.7.0).
- **Mod menüleri:** RADAR, APRS, DMR, SATELLITES ve MESH menülerinde HOME ve SETTINGS artık kutu değil, BACK'in yanında alt düğme. Kutular yalnızca o modun sayfaları.
- **GLIDERS ve BALLOONS ayrıldı:** RADAR MENU'de iki ayrı kutu ve sayfa. Her listede en çok 12 satır görünür (önceden 5); alttaki düğme öteki listeye geçirir.
- Simülasyon: 2659 denetim geçti (5'i yeni).
- Gerçek derleme: burada derlenmedi; Actions'ta denetlenecek.
- **Kartta denenmedi.**

## 5.71.0
İnternet radyosunda AAC, KiwiSDR'da mors okuma. C6 yazılımı değişmedi (0.7.0).
- **WEB RADIO, AAC ve AAC+:** MP3'ün yanında bu yayınlar da çalar ve listeye girer; biçim yayının kendisinden tanınır. HLS, OGG ve Opus yine yok. Hoparlör yolu 16 kHz mono olduğu için AAC+'ın üst bandı çözülmez (işlemci ve bellek yarıdan aza iner).
- **KIWISDR, mors okuma:** CW'deyken CW'ye yeniden dokununca bant düğmelerinin yerinde çözülen yazı, durum satırında hız görünür. TOOLS > MORSE DECODER'daki çözücü kullanılır; mikrofon gerekmez.
- Yeni parça: OpenCORE aacdec (Android 2.3.7 kaynağından, Apache-2.0), yalnızca AAC-LC çekirdeği. Bozuk yayınlarla yapılan denemede bulunan bellek hataları düzeltildi (değişen yerlerde `HamDeck` notu var).
- Simülasyon: 2654 denetim geçti (20'si yeni). AAC çözücü ayrıca bilgisayarda FFmpeg'in çıktısıyla karşılaştırıldı ve bozulmuş yayınlarla, bellek denetimi açıkken denendi.
- Gerçek derleme: burada derlenmedi; Actions'ta denetlenecek.
- **Kartta denenmedi.**

## 5.70.0
Yarım kalan özelliklerin ilk parçası: KiwiSDR, telsiz kayıtları ve yedek. C6 yazılımı değişmedi (0.7.0).
- **POTA'dan dinleme:** 30 MHz'in altındaki POTA spotunun sayfasında LISTEN düğmesi; frekans ve mod hazır gelir.
- **Alıcı önerisi:** DX CLUSTER ya da POTA spotundan açılan KIWISDR listesi, istasyonu duyması beklenen alıcıları üste dizer. DX spotunda spotu veren istasyona yakın alıcılar, POTA'da o bant ve saatte tek sıçramada duyulabilecek uzaklıktakiler önce gelir; alıcının SNR'ı ve doluluğu da hesaba katılır. Kaba bir tahmindir, alıcıyı siz seçersiniz. Menüden açılınca liste yine size uzaklığa göredir.
- **Kendi alıcınız:** listede ADD ile en çok 4 KiwiSDR adresi eklenir (`ad:kapı`); listenin başında durur, DEL iki dokunuşla siler.
- Listede alıcının SNR değeri de yazar.
- **Telsiz kayıtları web panelinde:** RADIO RECORDINGS bölümünde günlük görünür; sesi duran son 10 konuşma tarayıcıda dinlenir (PLAY) ya da WAV olarak indirilir.
- **Yedek:** keyer'in CW metinleri ve hızı ile kendi KiwiSDR alıcılarınız DOWNLOAD BACKUP dosyasına girer. Keyer ses kayıtları yedeğe girmez.
- Simülasyon: 2634 denetim geçti (48'i yeni). Web panelindeki dinleme ayrıca masaüstü tarayıcısında (Chromium) denendi.
- Gerçek derleme: burada derlenmedi; Actions'ta denetlenecek.
- **Kartta denenmedi.**

## 5.69.0
İnternet radyosu. C6 yazılımı değişmedi (0.7.0).
- **HAM RADIO > WEB RADIO (RADYO):** istasyonlar ülke, tür ve ada göre aranır (radio-browser.info); dokununca çalar. İstasyonun adı, çalan parça ve ön belleğin doluluğu yazar.
- **Favoriler:** en çok 24 istasyon cihazda saklanır.
- **Arkada çalar:** başka sayfaya geçince susmaz; menüde kutusu sarı yanar. Uyarı sesinde kısa süre susar. DMR dinleme, telsiz sayfaları, KIWISDR, SSTV ve mikrofon kullanan sayfalar açılınca durur.
- Yayın kesilince kendiliğinden yeniden bağlanır (en çok beş kez).
- Yalnızca MP3 yayınları (HTTP ve HTTPS). AAC ve HLS sonraki işlere kaldı. Ses 16 kHz mono.
- MP3 çözücü: micro-mp3 0.6.2 (Apache-2.0), `src/micro_mp3/`.
- HAM RADIO menüsü sekiz kutu oldu.
- Simülasyon: 2588 denetim geçti (71'i yeni), iki koşu birebir aynı. İstasyon listesi radio-browser sunucusunun gerçek cevabıyla da denendi; gerçek bir istasyonun akışıyla denenmedi.
- Gerçek derleme: burada derlenmedi; Actions'ta denetlenecek.
- **Kartta denenmedi.**

## 5.68.0
Telsiz sayfasına hafızalı keyer, hoparlör eşiği ve kanal listesi. C6 yazılımı 0.7.0: yükledikten sonra SETTINGS > C6 BOARD > UPDATE C6 gerekir.
- **RADIO > KEYER:** beş CW metni ve beş ses kaydı doğrudan telsize gider, PTT'ye cihaz basar. Tek dokunuş gönderir, ikinci dokunuş durdurur, ileti bitince PTT bırakılır. En çok 30 saniye; sığmayan ileti hiç gönderilmez, süresi yazar. Bas-konuşta 10 saniye sınırı sürer.
- TOOLS > KEYER eskisi gibi hoparlörden çalar. Hafızalar ortaktır.
- **THRESHOLD:** hoparlörün açılma eşiği RADIO sayfasında 2-150 mV arasında ayarlanır (sabit değer 20 mV idi). Sayfa gelen sesin düzeyini ve hoparlörün açık olup olmadığını gösterir. LOG kaydı da bu eşiğe uyar.
- **Kanal listesi:** kanal yazısına dokununca açılır; dokunarak kanal seçilir, EDIT ile ad ve frekans yazılır. Frekans nottur, telsizi ayarlamaz.
- RADIO sayfasında satırlar sıkıştırıldı, HOLD TO TALK düğmesi biraz kısaldı, TEST TONE düğmesinin adı TONE oldu.
- Simülasyon: 2517 denetim geçti (47'si yeni).
- Gerçek derleme: GitHub Actions'ta geçti (S3 SUB2 / SUB3 ve C6).
- **Kartta denendi (kullanıcı, 2026-12-24):** hepsi çalışıyor; keyer telsizden gönderdi, kanal listesi çalışıyor, yeniden başlatınca kanal listesi ve günlük geri geliyor.

## 5.67.1
KiwiSDR: bazı alıcılar bağlandıktan 4-5 saniye sonra bağlantıyı kapatıyordu ("the receiver closed the connection").
- **Bağlantı komutları artık beklemeden gönderiliyor.** Alıcı, ses hızının onayını beşinci "buradayım" iletisine kadar almazsa kapatıyor. HamDeck onayı, on kilobaytlarca yapılandırmanın arkasından gelen bir iletiden sonra gönderiyordu; hat yavaşsa geç kalıyordu.
- Yavaş hatta sesin başlaması 30 saniyeye kadar beklenir (hiç veri gelmiyorsa yine 10 saniye).
- Günlükte bağlantının neden açılmadığı (adres bulunamadı / cevap vermedi), kaç saniye sürdüğü ve ses gelip gelmediği yazar.
- 5.67.0 kartta denendi (SUB2, 2026-12-24): liste indi (819 alıcı, 325 uygun), ilk alıcı dinlendi, sonraki alıcılarda hata alındı.
- Simülasyon: 2470 denetim geçti (4'ü yeni), iki koşu birebir aynı. Yeni denetimler 5.67.0 koduyla kalıyor.
- Gerçek derleme: GitHub Actions'ta geçti (S3 SUB2 / SUB3 ve C6).
- **Kartta denendi (kullanıcı, 2026-12-24):** KiwiSDR çalışıyor, 5.67.0'da kapanan alıcı dahil.

## 5.67.0
Dünyadaki herkese açık KiwiSDR alıcılarından internet üzerinden HF dinleme.
- **HAM RADIO > DX & LOG > KIWISDR:** alıcı listesi, en yakın üstte. Satırda ad, uzaklık, frekans aralığı ve kaç kişinin dinlediği yazar; dolu alıcı sarıdır. Liste hazır bir kaynaktan (rx.linkfanel.net) iner, cihazda saklanır.
- **Dinleme sayfası:** AM, LSB, USB, CW; frekans (dokununca tuşlarla yazılır), adım, on bant düğmesi, S-metre, ses düzeyi.
- **DX CLUSTER spotundan dinleme:** 30 MHz'in altındaki spotun ayrıntısında yeni **LISTEN** düğmesi; o frekans, seçeceğiniz alıcıda açılır.
- Alıcı sahiplerinin yeri azdır: sayfadan çıkınca ya da 30 dakika dokunulmayınca bağlantı kapanır, kopan bağlantı kendiliğinden yeniden kurulmaz. Alıcı doluysa, parola istiyorsa ya da uygulama kabul etmiyorsa sayfada yazar.
- `*.proxy.kiwisdr.com` alıcıları listede yoktur: KiwiSDR'ın sahibi, izin vermediği uygulamaların adresini 24 saat engelliyor.
- Çalışırken DMR, telsiz dinleme ve MORSE / DTMF / SSTV ile aynı anda çalışmaz.
- Simülasyon: 2466 denetim geçti (83'ü yeni), iki koşu birebir aynı. Alıcı ve liste taklittir; gerçek bir KiwiSDR'a bağlanılmadı.
- Gerçek derleme: GitHub Actions'ta geçti (S3 SUB2 / SUB3 ve C6).
- **Kartta denendi (2026-12-24):** ilk alıcı çalıştı, sonrakilerde hata; 5.67.1'de düzeldi.

## 5.66.0
Telsiz ana menüde; gelen konuşmalar kaydediliyor, listeleniyor ve karttan dinlenebiliyor.
- **RADIO kutusu ana menüde** (boş duran sekizinci yer): kanal, konuşma, dinleme ve kayıtlar orada. C6 bağlantısı, testleri ve güncellemesi SETTINGS > C6 BOARD'da kaldı; oradaki RADIO düğmesi kalktı.
- **RADIO > LOG:** telsizden gelen her konuşma tarih, saat, kanal ve süreyle bir satır. Son 200 satır saklanır ve cihaz kapanınca kaybolmaz.
- **Son 10 konuşma dinlenebilir:** satıra dokununca hoparlörden çalar, yeniden dokununca durur. Toplam yer 4 dakika 22 saniye; ses yalnızca bellekte durur, cihaz kapanınca silinir.
- Kayıt telsiz dinlenirken kendiliğinden yapılır (RADIO, RADIO LOG ya da LISTEN açıkken). Çalarken gelen konuşma duyulmaz ama kaydedilir. Kendi gönderdikleriniz kaydedilmez.
- 20 mV'den zayıf gelen ses kaydedilmez (LISTEN'deki sessizlik kapısı): telsizin sesini açın.
- C6 yazılımı değişmedi (0.6.1).
- Simülasyon: 2383 denetim geçti (39'u yeni), iki koşu birebir aynı.
- Gerçek derleme: ayrıca yapılmadı; kodu 5.67.0 ile birlikte GitHub Actions'ta derlendi.
- **Kartta denendi (kullanıcı, 2026-12-24, 5.67.1 ile):** telsiz sayfası, kayıt ve günlük çalışıyor.

## 5.65.3
Deneme tonu artık iki sesli.
- **TEST TONE** 800 ve 1300 Hz arasında 90 ms'de bir gidip gelir ("dilidilidili"): karşı telsizde sabit bir bip ya da ötmeyle karışmaz. C6'ya bağlı değildir, 0.6.0 ile de çalışır.
- **RADIO sayfası bekleyen C6 güncellemesini yazar** ("C6 update waiting").
- Simülasyonda 2344 denetim geçti, S3 derlendi (çekirdek 3.3.13).
- **Kartta (SUB2, TYT-5000):** bas-konuş, kanal seçimi ve deneme tonu çalıştı. **Mikrofonla konuşmanın karşıdan anlaşılırlığı henüz doğrulanmadı:** gönderirken sese parazit giriyor. Mikrofon teli çıkıkken de sürüyor; en olası neden antenden kablolara giren RF.
- 5.61.1 - 5.64.0'ın yenilikleri bu sürümün içindedir ve kartta ayrıca denenmedi.

## 5.65.2
Telsize ses (C6 yazılımı 0.6.1): kartta deneme tonu gidiyor, mikrofona geçince ton sürüyor ve konuşma duyulmuyordu.
- **C6 ses çıkışı yalnızca gönderirken açık** ve her gönderimde baştan kuruluyor: önceki ton çıkışta kalamaz, telsizin kendi mandalına basılınca C6'dan ses gitmez. Çıkış açılamazsa verici basılmaz.
- **RADIO sayfası ne gönderdiğini yazar:** gönderirken "SENDING THE TONE" ya da "TRANSMITTING"; bırakınca mikrofonun en yüksek düzeyi, mikrofondan hiç ses gelmediyse o.
- TEST TONE sayfadan çıkınca kapanır.
- Nedeni kartta doğrulanmadı; simülasyonda 2343 denetim geçti (8'i yeni), S3 ve C6 derlendi (çekirdek 3.3.13). **Kartta denenmedi.**

## 5.65.1
Arduino IDE derleme hatası düzeltildi; işlevlerde değişiklik yok.
- 5.64.0 ve 5.65.0 Arduino IDE'de `'SatOrbit' was not declared in this scope` ve benzeri hatalarla derlenmiyordu. Neden: `58_yardimci_ses.ino` içindeki bir yorumda işlev adı parantez içindeydi; Arduino bunu işlev göstericisi sanıp prototipleri türlerin önüne koyuyordu.
- Simülatör artık bu durumu yakalar ve durur (`sim/mkfull.py`).
- Arduino IDE'nin kendi prototip aracıyla (arduino-cli 1.3.1 ve ctags) denendi: eski kod aynı hatayı verdi, yeni kod derlendi (çekirdek 3.3.13). Kartta denenmedi.

## 5.65.0
Telsizle konuşma: HamDeck'ten kanal seçilir, düğme basılı tutulurken kartın mikrofonundan gönderilir (C6 yazılımı 0.6.0).
- **RADIO sayfası** (SETTINGS > C6 BOARD > RADIO): kanal (1-16), mikrofon düzeyi (1-10) ve büyük **HOLD TO TALK** düğmesi. Sayfa açıkken telsiz kendiliğinden dinlenir; gönderirken susar, bırakınca sürer.
- **TEST TONE:** açıkken düğme konuşma yerine 1000 Hz ton gönderir; düzey ayarı için.
- **Güvenlik (C6 uygular):** tek gönderim en çok 10 saniye; düğme bırakılınca, parmak düğmeden kayınca, sayfa değişince, ses yarım saniye kesilince, HamDeck 2 saniye susunca ya da güncelleme başlayınca verici bırakılır. Kanal yalnızca göndermezken değişir. Gönderirken C6'nın döngüsü takılırsa C6 yeniden başlar; 74HC595'in OE ucundaki 10 kΩ direnç o sırada vericiyi kapalı tutar.
- Web panelinden gönderme yoktur. Kanallar yalnızca numarayla görünür; telsize programlanmış frekansları cihaz bilmez.
- **C6 0.6.0 gerekir:** C6 BOARD sayfasında UPDATE C6. Bağlantı: 74HC595 GPIO19 / 20 / 21 / 11, mikrofon sesi GPIO18 (`docs/BAGLANTI_PROTOKOLU.md`, bölüm 5.3).
- Simülasyon: 2335 denetim geçti (47'si yeni), iki koşu birebir aynı.
- Gerçek derleme (çekirdek 3.3.13): S3 (SUB2) ve C6 derlendi, iç RAM 90 832.
- **Kartta denenmedi.**

## 5.64.0
LISTEN: konuşma yokken hoparlör susuyor, arkadaki sürekli ince ton duyulmuyor.
- **Sessizlik kapısı** (SETTINGS > C6 BOARD > TEST > LISTEN): girişteki ses 20 mV'yi geçince hoparlör açılır; 15 mV'nin altında yarım saniye kalınca susar. Kartta ölçülen ton 9-11 mV, konuşma 142-247 mV.
- Konuşmanın başı kesilmez: ses kapıdan 40 ms gecikmeli geçer (toplam gecikme ~0,24 saniye). Birkaç milisaniyelik tıklar kapıyı açmaz.
- **LEVEL satırı** girişteki gerilimi göstermeyi sürdürür; kapı kapalıyken `speaker muted` yazar.
- Ton konuşma sırasında konuşmanın altında kalır, silinmez. 20 mV'den zayıf gelen konuşma da susturulur: telsizin sesini açın.
- `Telsiz dinleme bitti` günlük satırına kapının kaç kez açıldığı eklendi.
- C6 yazılımı değişmedi (0.5.0).
- Simülasyon: 2288 denetim geçti (11'i yeni), iki koşu birebir aynı.
- Gerçek derleme: henüz yapılmadı.
- **Kartta denenmedi.**

## 5.63.0
MESH: uzun mesajlar tam görünüyor, yanıtlar ve emoji tepkileri tanınıyor, mesaj kaydı küçüldü.
- **Uzun mesajlar:** metin 123 baytta kesilmiyor; Meshtastic'in üst sınırı olan 233 bayt saklanır ve mesaj sayfasında tam görünür.
- **Yanıtlar:** bir mesaja yanıt olarak yazılanların başında `[re AD]`, mesaj sayfasında yanıtlanan mesajın başı yazar.
- **Emoji tepkileri:** ayrı mesaj satırı olmuyor ve okunmamış sayılmıyor; tepki verilen mesajın yanında son tepki ve sayısı görünür.
- **Atlama sayısı:** mesaj sayfasında ve PACKET LOG'da, paketin MQTT geçidine kaç atlamayla ulaştığı (gönderen bildirdiyse).
- **Kayıt:** mesajlar `/mesh.dat`'tan ayrıldı. Yeni mesaj `/meshmsg.dat` dosyasının sonuna tek kayıt olarak eklenir; önceden her mesajda bütün mesajlar ve düğümler baştan yazılıyor, sayfa geçişi ~0,7 s bekliyordu. Dosya 200 kaydı aşınca bir kez baştan yazılır. Güç kesintisinde yarım kalan kayıt ötekileri bozmaz.
- **Eski kayıt taşınır:** 5.62 ve öncesinin mesajları ve düğümleri ilk açılışta okunur, yeni dosyaya yazılmadan eskisinin üstüne yazılmaz. Eski sürüme dönülürse o sürüm yeni dosyaları okuyamaz (mesaj ve düğüm listesi boş başlar).
- Seri günlükte iki satır: `Mesh mesaj kaydi: 1 mesaj eklendi, .. ms` ve `Mesh dugum kaydi: .. dugum, .. ms`.
- Gönderme tarafı değişmedi. C6 yazılımı değişmedi (0.5.0).
- Simülasyon: 2277 denetim geçti (26'sı yeni), iki koşu birebir aynı.
- Gerçek derleme: henüz yapılmadı.
- **Kartta denenmedi;** kayıt süresinin ne kadar kısaldığı kartta ölçülecek.

## 5.62.0
APRS, projenin sitesindeki toplayıcıdan yararlanabiliyor: harita hemen doluyor, istasyonun izi çiziliyor, sizi kimin duyduğu görünüyor. Varsayılan kapalıdır.
- **SITE DATA** (APRS SETTINGS, 2. sayfa): kapalıyken siteye hiçbir istek gitmez. Açıkken konum iki ondalığa (~1 km) yuvarlanarak gider.
- **Harita:** APRS'e girince çevredeki en yakın 100 istasyon gerçek yaşlarıyla gelir. Canlı paket kaydı devralır; site canlı kaydın üstüne yazmaz ve dolu tablodan istasyon attırmaz. Siteden gelen kayıt uyarı çalmaz.
- **TRAIL** düğmesi (istasyon sayfası): istasyonun son 24 saatlik yolu haritada pembe çizgi.
- **MY PACKETS:** son 7 günde sizi radyodan duyanlar ve en uzak doğrudan duyuş (FARTHEST).
- **Site yanıt vermezse** cihaz eskisi gibi çalışır: hata ekranı yok, 1, 5, sonra 30 dakikada bir yeniden dener; ayar satırında `ON, no answer`.
- 5.61.1'in ölçüm kodu temizliği bu sürümün içindedir.
- C6 yazılımı değişmedi (0.5.0).
- Simülasyon: 2251 denetim geçti (44'ü yeni), iki koşu birebir aynı.
- Gerçek derleme: henüz yapılmadı.
- **Kartta denendi** (kullanıcı, 2026-12-28): çalışıyor.

## 5.61.1
Geçici ölçüm kodu kaldırıldı; ekranda görünen davranış değişmedi.
- **Kaldırılan günlük satırları:** `Radar kare (us)` (5.60.4), `Sayfa gecisi` (5.60.4) ve ona eklenen `APRS (ms)` bölümleri (5.60.5). Dakikalık `Dongu:` satırı duruyor.
- Radar karesi, sayfa geçişi ve APRS haritasının çizimi aynı sırayla, aynı işi yapıyor; yalnızca süre sayaçları gitti.
- C6 yazılımı değişmedi (0.5.0); C6'yı güncellemek gerekmez.
- Simülasyon: 2207 denetim geçti (kaldırılan ölçümün 6 denetimi de kalktı), iki koşu birebir aynı.
- Gerçek derleme: henüz yapılmadı.
- **Kartta denenmedi.**

## 5.61.0
Telsizin sesi HamDeck'in hoparlöründe: C6'nın ses girişi canlı dinlenir (C6 yazılımı 0.5.0).
- **LISTEN düğmesi** (SETTINGS > C6 BOARD > TEST): C6'nın IO0 girişindeki ses 16 kHz'te sayısala çevrilip HamDeck'e akar ve hoparlörden çalınır. STOP, BACK, sayfadan çıkmak ya da bağlantının kopması durdurur. Yalnızca alımdır; verici istenmez.
- **LEVEL satırı:** girişteki ses gerilimi (mV) ve `quiet` / `good level` / `TOO LOUD`.
- C6'nın konsol yazıları döngüsünü bekletmiyor (GPS hızında, 9600'de yazıldığı için bir döküm ~0,2 s sürebiliyordu).
- **C6 0.5.0 gerekir:** C6 BOARD sayfasında UPDATE C6, ya da `HamDeckC6` klasörünü USB'den yükleyin. Eski C6 yazılımında LISTEN bunu söyler.
- Bağlantı devresi ve protokol: `docs/BAGLANTI_PROTOKOLU.md`, bölüm 5.1.
- Simülasyon: 2213 denetim geçti (21'i yeni), iki koşu birebir aynı. Gerçek derleme (çekirdek 3.3.13): S3 ve C6 derlendi, iç RAM 90 072.
- **Kartta denendi (ilk deneme):** ses HamDeck hoparlöründen geliyor; arka planda sürekli ince bir ton var, kaynağı aranıyor.
- Not: C6'yı Arduino IDE'den yüklerken Flash Size 8MB seçilmelidir.

## 5.60.5
Radar karesi hızlandı, mesh kaydı sayfa geçişini daha seyrek bekletiyor, Ay sayfası önbellekte; APRS çizimi geçici olarak ölçülüyor. Ekranda görünen görüntü değişmedi.
- **Radar:** ızgara, halkalar, çapraz çizgiler, mesafe yazıları ve açı ölçeği (5.60.4 ölçümünde karede ~15 ms) ve tuvalin temizlenmesi (~4 ms) artık her karede yapılmıyor. Bunlar ikinci bir tuvale (480 × 480, 4 bit, PSRAM) bir kez çizilip her karede ana tuvale kopyalanıyor; tarama, izler, hedefler ve köşe göstergeleri eskisi gibi her karede çiziliyor. Eski sırada halkalar ve yazılar taramanın üstündeydi; görüntü aynı kalsın diye arka planla aynı boyda bir maske (PSRAM) taramanın kutusunda halka / yazı piksellerini geri yazıyor. Arka plan menzil, km / NM, ekran yönü (ve 800×480 bölünmüş ekran), tema değişince yeniden çiziliyor. İkisi de yalnızca radar açıkken bellekte (radarı açarken ayrılır, çıkarken bırakılır; toplam ~230 kB PSRAM). Ayrılamazsa her karede eskisi gibi çizilir. Beklenen: kare ~36 ms'den ~20 ms civarına. "Ekrana aktar" (11,5 ms) değişmedi.
- **`Radar kare (us)` satırı bu sürümde duruyor:** ilk parça artık `arka plan kopyala`; `tarama` halka katmanının geri yazılmasını da içeriyor; `grid`, `halkalar`, `capraz`, `mesafe`, `aci` 0 görünür (yalnızca bellek yetmezse dolu). Sonraki sürümde kalkacak.
- **Mesh kaydı:** kirlilik ikiye ayrıldı. Yazılı mesaj (gelen / giden, onay durumu) değiştiyse kayıt eskisi gibi ilk sayfa değişiminde yapılır. Yalnızca düğümler (konum, son duyulma, telemetri) değiştiyse sayfa geçişinde yazılmaz: ilk değişiklikten 15 dakika sonra (sayfa değişmese de ekran bir kez yeniden çizilerek), ekran uykuya girerken / uykudayken ve Web OTA güncellemesinden önce yazılır. Güç kesilirse en çok 15 dakikalık düğüm güncellemesi kaybolur; düğümler ağdan yeniden öğrenilir. Dosya biçimi aynı. Ses akarken düğüm kaydı ertelenir.
- **Not (mesh):** 5.60.4'te de düğüm değişikliği sayfa geçişinde yazılmıyordu (yalnızca uykuda); kartta görülen 727 ms'lik kayıt yazılı bir mesajdan (kanal mesajı dahil) geliyordu ve bu kayıt yerinde kaldı. Mesaj sık geliyorsa o takılma yeniden görülebilir.
- **Ay sayfası:** Ay hesabı ve doğuş / batış araması (çizim başına 300'e kadar hesap) önbellekte. Sayfa açılırken bir kez, dakikalık tazelemede, ev konumu değişince ya da saat bir dakikadan çok ilerleyince / geri gidince hesaplanır; öteki yeniden çizimler önbellekten okur. İlk açılış yine bir kez hesaplar.
- **Yeni geçici ölçüm (APRS):** hedef sayfa APRS haritası olan `Sayfa gecisi` satırının sonuna `; APRS (ms): harita kur .., taban kopya .., katmanlar .., istasyonlar .., olcek .., dugmeler .., durum .., ekrana aktar ..; harita yeniden kuruldu | hazirdi` eklenir. Davranış değişmez; sonraki sürümde kalkacak.
- Bellek: iç RAM'e birkaç yüz bayt (ikinci tuvalin nesnesi, ay önbelleği, ölçüm); büyük tamponlar PSRAM'de.
- Simülasyon: 2192 denetim geçti (25'i yeni: eski yol ile yeni yolun karesi 7 tarama açısında bayt bayt aynı, menzil / birim / tema / yön değişince arka plan yenileniyor, tuval ve maske sayfadan çıkınca bırakılıyor; mesh kaydı; Ay önbelleği; APRS ölçümü), iki koşu birebir aynı.
- Gerçek derleme: burada derlenmedi; Actions'ta denetlenecek.
- **Kartta denenmedi.** Beklenen sınama: radar iki dakika (görüntü eskisiyle aynı mı; menzil ve tema değiştir), sonra radardan çık, MESH'e gir çık, APRS'e gir, MOON'a gir; `Radar kare`, `Sayfa gecisi` ve `Dongu:` satırları sohbete.

## 5.60.4
Geçici ölçüm: radar karesinin hangi parçasının ne kadar sürdüğü ve yavaş sayfa geçişlerinde zamanın nereye gittiği. Ekranda görünen davranış değişmedi; hiçbir hızlandırma yapılmadı.
- **Kaldırıldı:** 5.60.3'ün döngü profili (`Dongu pay`, `Dongu seyrek` satırları ve PSRAM'deki sayaç tablosu). İşini bitirdi; sonucu aşağıda (5.60.3) ve `docs/INCELEME.md`'de. `Dongu: N tur/s, en uzun tur M ms` satırı duruyor.
- **Yeni günlük satırı (geçici):** radar sayfası açıkken dakikada bir `Radar kare (us): temizle .., grid .., tarama .., halkalar .., capraz .., mesafe .., aci .., izler .., hedefler .., durum .., pusula .., menzil .., tarama gostergesi .., ekrana aktar ..; toplam .., kare ..; tuval PSRAM | ic bellek`. Her parça kare başına ortalama mikrosaniyedir; `toplam` karenin tamamıdır (ölçülmeyen küçük parçalar, balon izi ve canlı konum güncellemesi dahil), `kare` o dakikada çizilen kare sayısıdır. O dakikada radar karesi çizilmediyse satır yazılmaz.
- **Yeni günlük satırı (geçici):** bir sayfa geçişi 150 ms'den uzun sürerse `Sayfa gecisi 36 > 2: 771 ms (kayit 640 ms: mesh; tuval birak 3 ms; cizim 120 ms)`. Sayılar sayfa numaralarıdır (nereden > nereye). Kayıtlar adıyla yazılır (`mesaj`, `defter`, `mesh`; kayıt yoksa `yok`); `tuval birak` yalnızca radardan çıkışta görünür; `cizim` geri kalan süredir (yeni sayfanın çizimi, radara girişte tuvalin ayrılması).
- Bellek: radar ölçümü iç RAM'e 64 bayt, sayfa geçişi ölçümü ~45 bayt ekler; 5.60.3'ün çağrı yeri kayıtları gittiği için iç RAM 5.60.2 düzeyine (~89,4 kB) dönmeli.
- Simülasyon: 2167 denetim geçti (5.60.3'ün profil denetimi kalktı, 4 yeni), iki koşu birebir aynı.
- Gerçek derleme: burada derlenmedi; Actions'ta denetlenecek.
- Gerçek derleme (sohbet denetimi, Actions, çekirdek 3.3.13): iç RAM 89 520, flaş 2 371 467; Actions yeşil.
- **Kartta denendi (kullanıcı, 2026-12-20 23:47 - 23:53):** radar karesi üç dakikanın ortalaması ~36 200 us (tuval PSRAM'de, ~26 kare/s): ekrana aktar 11 480, grid 4 550, açı ölçeği 4 000, temizle 3 970, halkalar 3 680, tarama 2 370, çapraz 1 830, mesafe yazıları 1 180, tarama göstergesi 720, durum 640, hedefler 540 (1 uçak), menzil 530, pusula 380, izler 50. Boşta `Dongu:` 457 tur/s (5.60.2 düzeyi); radar açıkken 26 tur/s. Yavaş sayfa geçişleri: RADAR > LIST 768 ms (kayıt 727 ms: mesh), HOME > APRS 534 ms (tamamı çizim), PROP_MENU > MOON 227 ms (tamamı çizim). Bir dakikada sayfa geçişi dışında 436 ms'lik bir tur (VHF DX bağlantısı, Aurora indirmesi ve yeniden denenen bir indirme sırasında). Okuma `docs/INCELEME.md`'de; düzeltmeler 5.60.5'te.

## 5.60.3
Geçici döngü profili: ana döngünün zamanı nereye harcadığını ölçmek için. Ekranda görünen davranış değişmedi; hiçbir hızlandırma yapılmadı.
- **Yeni günlük satırları (geçici):** dakikada bir, `Dongu:` satırının hemen ardından `Dongu pay (us/tur): ...` gelir: en çok zaman alan sekiz servis ya da bölüm (tur başına ortalama mikrosaniye), sonra `olculen toplam`, ortalama `tur` süresi ve aradaki fark `olculmeyen`. Ardından `Dongu seyrek (kez, us/cagri): ...` satırı her turda çalışmayan bölümleri (radar karesi, saniyede bir yenilenen sayfa parçaları, veri uygulama, `delay(1)` beklemesi) çağrı sayısı ve çağrı başına süreyle yazar.
- Ölçülenler: `loop()` içindeki bütün servis çağrıları, dokunmatik okuma (`dokunma`), `bekleme delay(1)`, `veri uygula`, `radar karesi`, `saniye isleri`. Sayaç tablosu PSRAM'de (65. tablo, 80 yuva × 12 bayt).
- Bu kod sonuç alınınca kaldırılacak.
- **Bellek günlüğü:** ses görevi henüz kurulmamışken yığın satırı `ses 0 / 4096` yazıyordu (yığın bitti gibi okunuyordu); artık `ses yok` yazar.
- Simülasyon: 2164 denetim geçti (2'si yeni), iki koşu birebir aynı.
- Gerçek derleme (sohbet denetimi, Actions, çekirdek 3.3.13): iç RAM 90 360 (5.60.2'de 89 408; fark profilin çağrı yeri kayıtları, ~950 bayt), flaş 2 375 727; Actions yeşil.
- **Kartta denendi (kullanıcı, 2026-12-20 23:18 - 23:28, Arduino IDE), profil açıkken:** ana sayfa boşta 336 - 337 tur/s (tur 2965 us, en uzun 26 - 70 ms); radar sayfası 24 - 47 tur/s (tur 21 - 40 ms, en uzun 75 - 81 ms); radardan çıkıp gezinirken 307 - 334 tur/s, en uzun tur 634 ve 771 ms. Boşta tur başına: `delay(1)` ~970 us, `aprsService` 301 - 372, `meshService` ~150, dokunma ~105, ötekiler 60 - 95; ölçülmeyen ~520. Profilin kendisi turu yavaşlatıyordu (5.60.2'de 455 tur/s). **Radar karesi 37 ms** (saniyede ~25 kare). 771 ms'lik turdan hemen önce "Mesh kaydi: 40 mesaj, 80 dugum saklandi"; 634 ms'lik tur radardan çıkışta. Bellek satırı `ses yok` yazıyor. Okuma ve kararlar `docs/INCELEME.md`'de: boştaki döngüye dokunulmayacak; radar karesi ve sayfa geçişi 5.60.4'te ölçülüyor.

## 5.60.2
Verim düzeltmeleri: ana döngüde boşa giden iş kaldırıldı. Ekranda görünen davranış değişmedi.
- **Yeni günlük satırı:** açılıştan sonra dakikada bir `Dongu: N tur/s, en uzun tur M ms` (son bir dakikada ana döngünün saniyedeki tur sayısı ve en uzun turu). Düzeltmelerin kartta işe yaradığı bununla görülecek.
- **VHF DX:** sayfa kapalıyken bir kez yeni veri gelince bant düzeyleri her turda yeniden hesaplanıyordu. Artık hesap ve çizim için ayrı işaret var: yeni spotta hesap bir kez yapılır, uyarı aynı koşulda çalar; dakikada bir hesap ve sayfa açıkken 30 saniyede bir çizim yerinde.
- **İstasyon yüksekliği:** ev konumuyla yüksekliğin ait olduğu konum arasındaki uzaklık her turda hesaplanıyordu; artık yalnızca konumlardan biri değişince. GPS'e uzaklık da yalnızca yükseklik bilinmiyorken hesaplanır.
- **Ölü kod:** hiç `true` olmayan `settingsDirty` ve ona bağlı boş `settingsService` kaldırıldı. Ses akarken flaşa yazmama koşulu mesaj ve defter kayıtları için duruyor.
- Simülasyon: 2162 denetim geçti (4'ü yeni), iki koşu birebir aynı.
- Gerçek derleme (sohbet denetimi, Actions, çekirdek 3.3.13): iç RAM 89 408, flaş 2 370 263.
- **Kartta denendi (kullanıcı, 2026-12-20 23:02, Arduino IDE, SUB2 + C6 0.4.0):** `Dongu:` satırları sayfalar arasında gezilirken 453 / 454 / 456 tur/s (en uzun tur 115 / 109 / 107 ms), boşta 460 / 460 / 458 tur/s (en uzun tur 22 / 11 / 12 ms). VHF DX bağlandıktan sonra (PSK Reporter, 9 kare) hız düşmedi: 456 - 460 tur/s. Düzeltme öncesinde ölçüm yoktu (5.60.1'de satır yoktu); bu yüzden kazanç sayıyla gösterilemiyor, yalnızca "bağlıyken yavaşlamıyor" denebilir. C6 > S3 ses sınaması (bir kez): 1991 parça, kayıp 0, kesinti 0, donanım taşması 0, en uzun boşluk 34 ms, kuyruk 0 kez boşaldı, en uzun I2S yazma 30 ms. Bellek: iç boş 179 136, en büyük blok 94 196, en düşük 135 640; yığın payı ana döngü 4012 / 8192, indirme 10 364. VHF DX sayfası açıldı ve bağlandı; kullanıcı başka sorun bildirmedi.

## 5.60.1
Ses yolundaki geçici ölçüm kodu sadeleştirildi; davranış değişmedi.
- **Kaldırıldı:** 5.59.5'te eklenen zaman damgalı takılma kaydı (dört kaynak), 5 ms'lik sonda zamanlayıcısı ve sınama bitişindeki dört "takilma ..." günlük satırı. İşlerini bitirdiler: kesintinin nedeni 5.59.6'da bulundu ve kartta doğrulandı.
- **Kaldı:** seri hata sayaçları ve sınama sayfasındaki S3 SERIAL satırı, bitiş satırındaki "seri: ..." bölümü, "ilk donanim tasmalari" satırı, "hoparlor: kuyruk N kez bosaldi ..." satırı. (En uzun adım ile en uzun I2S yazması ayrı şeyleri ölçtüğü için ikisi de duruyor.)
- **Bellek:** bağlantının 512 baytlık toplu okuma tamponu PSRAM'e alındı (64. tablo). İç RAM 90 368 > 89 360 bayt (bütçe 92 000).
- Okuma görevi, toplu okuma, 16 baytlık alım eşiği ve C6 yazılımı (0.4.0) değişmedi.
- Sürüm numarası: istem 5.59.7 diyordu; iş dil sürümünün (5.60.0) üstüne yapıldığı için 5.60.1 oldu.
- Simülasyon: 2158 denetim geçti, iki koşu birebir aynı. Gerçek derleyiciyle derlendi.
- **Kartta denendi (kullanıcı, 2026-12-20; iki sınama, 10 s):** kulakta ses temiz, kesinti 0, hoparlör kuyruğu 0 kez boşaldı (en düşük 80 / 90 ms), en uzun I2S yazma 33 / 31 ms, günlükte "takilma" satırı yok. **Beklenenden sapma:** donanım taşması 1 ve 3 (beklenen 0), buna bağlı kayıp parça 1 / 1990 ve 3 / 1997, bozuk çerçeve 1 ve 4. 5.59.6'daki iki sınamada bunlar 0'dı. Kulakta duyulmuyor; nedeni bu sürümde aranmadı (her iki sınamada da araya bir Mesh yayını girdi).

## 5.60.0
Arayüz dili: İngilizce / Türkçe.
- **Dil düğmesi:** HOME > SETTINGS > DISPLAY sayfasının sağ üst köşesinde (ENGLISH / TÜRKÇE). Seçim kalıcıdır; dokununca sayfa hemen yeni dilde çizilir. Varsayılan İngilizce'dir ve İngilizce ekranlar değişmedi.
- **Türkçe harfler:** ç ğ ı İ ö ş ü ve büyükleri için yazı tipi eklendi (öbür harflerle aynı genişlikte).
- **Çevrilenler:** menüler, kutular, düğmeler, başlıklar, ayar satırları, açıklama ve durum satırlarının çoğu (1423 metin). Sığmayan düğme / başlık / ayar yazısı kendiliğinden küçük boyda çizilir.
- **Türkçe seçiliyken İngilizce kalanlar:** web paneli, klavye, ağdan gelen veriler (ülke, yer, röle, bant planı, DX yorumu) ve ayrıntı satırlarının bir bölümü. Sonraki sürümlerde sayfa sayfa tamamlanacak.
- Çevirilerin kaynağı `dil/tr.txt`; `scripts/dil_uret.py` tabloyu üretir ve denetler (GitHub Actions her gönderimde çalıştırır).
- Simülasyon: 2159 denetim geçti (14'ü yeni), iki koşu birebir aynı. Gerçek derleyiciyle derlendi (iç RAM 90 368 / 92 000). **Kartta denendi (kullanıcı, 2026-12-20, 5.60.1 ile):** "Türkçe menü düzgün çalışıyor"; hangi sayfalara bakıldığı yazılmadı.

## 5.59.6
Hoparlördeki kesintilerin nedeni bulundu: bağlantı bayt bayt okunuyordu.
- **Kartta ölçüldü (5.59.5):** dört sınamada I2S yazması ve ses parçası arası 45-243 ms'lik onlarca takılma gösterdi; yüksek öncelikli zamanlayıcı ve ana döngü hiç takılmadı. Yani çekirdek durmuyor, ses görevinin önüne başka bir görev geçiyor.
- **Neden:** okuma görevi her baytı ayrı bir sürücü çağrısıyla alıyordu. Ses akarken bu saniyede 35 000 çağrı demek; görev çekirdeğini dolduruyor, altındaki ses görevi hoparlöre zamanında yazamıyordu.
- **Düzeltme:** baytlar 512'lik öbekler halinde okunuyor.
- Ölçüm satırları bu sürümde duruyor; sonraki sürümde sadeleşecek.
- Simülasyon: 2145 denetim geçti, iki koşu birebir aynı. Gerçek derleyiciyle derlendi. Kartta denendi (iki sınama, 10 s): kulakta kesintisiz ton; kayıp 0, kesinti 0, donanım taşması 0, I2S ve parça arası takılma yok, en uzun boşluk 39 ms (önce 207-222), en uzun I2S yazma 32-34 ms (önce 217-243).

## 5.59.5
Ölçüm sürümü: hoparlördeki kesintilerin zamanı ve yeri kaydediliyor.
- **Kartta ölçüldü (5.59.4) ve videodan sayıldı:** on saniyelik tonda 90-135 ms'lik 1-2 sessizlik duyuluyor, ama hoparlör kuyruğu hiç boşalmıyor (en düşük 80-95 ms). Tek sayı olarak tutulan "en uzun" değerler akışın başındaki ~210 ms'lik beklemeyi gösterdiği için akış ortasındaki takılmaları gizliyordu.
- **Dört yerde zaman damgalı takılma kaydı:** I2S yazması, iki ses parçası arası, 5 ms'lik yüksek öncelikli zamanlayıcı ve ana döngü. Hangilerinin aynı anda takıldığı nedeni ayırır.
- Davranış değişmedi; yalnızca ölçüm eklendi.
- Simülasyon: 2144 denetim geçti, iki koşu birebir aynı. Gerçek derleyiciyle derlendi. Kartta denendi: ölçüm nedeni ayırdı (5.59.6).

## 5.59.4
Ölçüm sürümü: hoparlörde duyulan kesintinin yeri aranıyor.
- **Kartta gözlendi (5.59.3):** bağlantı ölçeri "kesinti 0" derken günlüğe APRS ya da Mesh satırı düştüğü anlarda hoparlörde kesinti duyuluyor. Parçalar zamanında geldiğine göre sorun kuyruk ile hoparlör arasında.
- **C6 > S3 sınaması artık çalma tarafını da ölçüyor:** hoparlör kuyruğu kaç kez ve ne zaman boşaldı, en düşük düzeyi neydi, ses görevinin en uzun adımı ve en uzun I2S yazması kaç ms sürdü. Sonuç günlükte `hoparlor:` satırında.
- Davranış değişmedi; yalnızca ölçüm eklendi.
- Simülasyon: 2141 denetim geçti, iki koşu birebir aynı. Gerçek derleyiciyle derlendi. Kartta denendi: kuyruk 0 kez boşaldı, en uzun I2S yazma 209-228 ms; kesintinin yeri bu ölçümle bulunamadı (5.59.5).

## 5.59.3
C6'dan gelen seste kayıp parçaların asıl nedeni bulundu: ekran çizimi.
- **Kartta ölçüldü (5.59.2):** Wi-Fi güç tasarrufu kapalıyken 90 ve 105, açıkken 106 ve 108 donanım taşması; Wi-Fi neden değil. Taşma zamanları ise açık bir desen verdi: yarım saniyede bir, yaklaşık 100 ms süren kümeler. Sınama sayfası tam yarım saniyede bir yeniden çiziliyor.
- **Neden:** ekran kitaplığı her çizimden sonra PSRAM'deki görüntü belleğini eşitliyor; bu işlem, çizimi yapan çekirdekte kesmeleri milisaniyelerce kapatıyor. Seri kesme de aynı çekirdekteydi.
- **Düzeltme:** seri port artık çekirdek 0'daki okuma görevi tarafından açılıyor; kesmesi de orada çalışıyor ve ekran çizimi onu geciktiremiyor. Açılış günlüğü kesmenin hangi çekirdekte olduğunu yazar.
- 5.59.2'deki geçici Wi-Fi karşılaştırması söküldü; taşma zamanları günlükte kaldı.
- Simülasyon: 2140 denetim geçti, iki koşu birebir aynı. Gerçek derleyiciyle derlendi. Kartta denendi (beş sınama, her biri 10 s): donanım taşması 1 / 0 / 0 / 1 / 0, kayıp parça 1 / 0 / 0 / 1 / 0 (önce 90-126), kesinti hep 0 (önce 6-9). Açık kalan: "en uzun boşluk" 175-210 ms ölçülüyor ama kesinti sayılmıyor; nerede olduğu henüz bilinmiyor.

## 5.59.2
Tanı sürümü: C6'dan gelen seste donanım taşmasının kaynağı aranıyor.
- **Kartta ölçüldü:** eşik düzeltmesinden sonra da üç sınamada 111, 119, 126 donanım taşması (saniyede yaklaşık 11,5; her biri bir parça). Sayının bu kadar sabit olması düzenli bir kesme gecikmesini gösteriyor.
- **C6 > S3 sınamaları sırayla bir Wi-Fi güç tasarrufu kapalı, bir açık koşar** ve günlük hangisi olduğunu yazar. Bu sıra geçiciydi; 5.59.3'te söküldü.
- **Günlükte ilk 24 taşmanın zamanı** yazılır; aralarındaki süre nedeni ele verir.
- Bağlantı açılırken günlüğe yazılım sürümü ve alım eşiği de yazılır.
- Simülasyon: 2142 denetim geçti, iki koşu birebir aynı. Gerçek derleyiciyle derlendi. **Kartta henüz denenmedi.**

## 5.59.1
C6'dan gelen seste kayıp parçaların nedeni bulundu: seri alım kesmesinin eşiği.
- **Kartta ölçüldü (5.59.0):** boşluk 180 ms'den 68 ms'ye indi (okuma görevi işe yaradı), ama 1877 parçada 114 kayıp vardı ve yeni sayaç yerini gösterdi: 112 donanım taşması, sürücü tamponu ve sıra 0.
- **Neden:** Arduino çekirdeği 57600 baud'un üstünde alım kesmesini 128 baytlık donanım tamponunun 120'si dolunca ister. Geriye 8 bayt kalır; 921600 baud'da bu 87 mikrosaniyedir. Kesme bundan uzun gecikince bayt kaybolur.
- **Düzeltme:** eşik 16 bayt. Kesme daha sık gelir, gecikmeye 112 bayt (1,2 ms) pay kalır.
- Simülasyon: 2139 denetim geçti, iki koşu birebir aynı. Gerçek derleyiciyle derlendi. Kartta: taşma sayısı değişmedi (hangi sürümün yüklü olduğu günlükten anlaşılamadı; 5.59.2 sürümü günlüğe yazar).

## 5.59.0
C6 bağlantısında ses yolu: kesinti ve kayıp parçaların nedenlerine karşı iki düzeltme, bir ölçüm.
- **Neden (kartta ölçüldü, 5.58.0):** C6'dan S3'e on saniyelik tonda 1973 parçanın 19'u kayboldu, 2 kesinti oldu, en uzun boşluk 180 ms çıktı. Ters yön kusursuzdu. Ana döngü bir sayfa çizerken ya da dosya kaydederken bağlantıyı okuyamıyordu.
- **Bağlantı artık ana döngüden ayrı bir görevde okunuyor.** Görev milisaniyede bir seri tamponu boşaltır. Ses parçaları okundukları yerde ölçülür ve hoparlöre gider; öteki her mesaj sıraya konur ve eskisi gibi ana döngüde işlenir.
- **Ses akarken flaşa yazılmıyor.** Bekleyen ayar, mesaj ve defter kayıtları ses bittikten sonraki ilk sayfa değişiminde yazılır.
- **Kaybın yeri artık görünüyor.** LINK AUDIO TEST sayfasında ve günlükte üç sayaç var: donanım taşması (kesme gecikti), sürücü tamponu dolu (okuyan gecikti), sıra dolu (ana döngü gecikti).
- C6 yazılımı değişmedi (0.4.0); C6'yı güncellemek gerekmez.
- Simülasyon: 2137 denetim geçti (14'ü yeni), iki koşu birebir aynı. Gerçek derleyiciyle derlendi. Kartta denendi: S3>C6 2000/2000 kusursuz; C6>S3 boşluk 68 ms, ama 114 kayıp (5.59.1'e bakın).

## 5.58.0
İç bellek: yeniden başlamaya yol açan darlığın asıl nedeni giderildi.
- **Neden (kartta görüldü, 5.57.0):** boşta 79 kB görünen iç bellek her güvenli bağlantıda 28 kB'a iniyordu; o anda ses gibi iç bellek isteyen bir iş açılınca cihaz yeniden başlıyordu.
- **Asıl tüketici radar tuvaliymiş:** 115 kB'lık çizim alanı açılışta iç bellekten ayrılıyor ve radar açık olmasa da hiç bırakılmıyordu.
- **Artık tuval yalnızca radar ekranı açıkken bellekte.** Radara girerken ayrılır, çıkarken bırakılır. İç bellekte yeterli pay kalmayacaksa PSRAM'den alınır (tarama biraz yavaşlar, cihaz ayakta kalır). 800x480 ekranda radar hep göründüğü için orada değişiklik yok.
- **Açılış günlüğü genişledi:** önceki yeniden başlamanın nedeni ve her kurulum adımından sonra boş iç bellek. Bellek alınamadığında, çökmeden önce kimin kaç bayt istediği yazılır.
- 5.57'de büyüttüğüm bağlantı tamponu eski boyuna alındı.
- Simülasyon: 2123 denetim geçti (11'i yeni), iki koşu birebir aynı. Gerçek derleyiciyle derlendi. Kartta denendi: boşta iç bellek 79 kB yerine 198 kB, görülen en düşük değer 140 kB; ses sınaması artık yeniden başlatmıyor. Radar PSRAM tuvalle 26 kare/sn çiziyor.

## 5.57.0
İki kart arasında ses: hat sınaması (C6 yazılımı 0.4.0).
- **Yeni sayfa: SETTINGS > C6 BOARD > TEST.** Telsiz daha bağlı değilken ses yolunu ölçer. Ses 16 kHz, 16 bit, 5 ms'lik parçalarla gider.
- **C6 > S3:** C6 on saniye 1000 Hz ton yollar, HamDeck hoparlörden çalar ve ölçer.
- **S3 > C6:** HamDeck ton yollar, C6 ölçer ve sonucu geri bildirir. Verici hiçbir zaman istenmez.
- Ölçülenler: parça sayısı, kayıp parça, kesinti, en uzun boşluk, tamponun en dar anı, ton frekansı.
- C6 BOARD sayfasında dördüncü düğme: TEST.
- C6'yı 0.4.0'a geçirmek için C6 BOARD sayfasında UPDATE C6.
- Simülasyon: 2112 denetim geçti (23'ü yeni), iki koşu birebir aynı. İki yazılım da gerçek derleyiciyle derlendi. Kartta denenmedi.

## 5.56.0
Yeni sayfa: SETTINGS > ACCOUNTS.
- **Giriş bilgisi isteyen her şey tek sayfada:** CALLSIGN, WIFI, DMR, MESH, DX CLUSTER. Her satır durumunu gösterir (ayarlanmamış sarı, ayarlı yeşil, bağlı parlak yeşil; eksikse hangi parçanın eksik olduğu).
- Satıra dokununca o hesabın kendi sayfası açılır; BACK yeniden ACCOUNTS'a döner. Aynı sayfalara eski yollarından girilince BACK eski yerine döner.
- SETTINGS'te CALLSIGN kutusunun yerini ACCOUNTS aldı (kutu sayısı aynı); kutu eksik sayısını yazar. Çağrı işareti artık ACCOUNTS sayfasının ilk satırından girilir.
- Parolalar bu sayfada gösterilmez ve web yedeğine girmez.
- Simülasyon: 2089 denetim geçti (22'si yeni), iki koşu birebir aynı. Gerçek derleyiciyle derlendi. Kartta denenmedi.

## 5.55.1
- İçindeki C6 yazılımı 0.3.1 oldu: C6 açılışta ve tanışmada hangi Arduino çekirdeğiyle derlendiğini yazar. HamDeck tarafında davranış değişmedi.
- `HamDeckC6/platformio.ini` eklendi: C6 yazılımı `pio run -d HamDeckC6` ile de derlenir.
- Bu sürümden başlayarak iki yazılım da paketlenmeden önce gerçek derleyiciden geçiyor (Arduino-ESP32 3.3.13): HamDeck 2.297.735 bayt program, 88.320 bayt değişken; C6 309.796 bayt program.
- Simülasyon: 2065 denetim geçti, iki koşu birebir aynı. Kartta denendi: burada derlenen C6 0.3.1 HamDeck üzerinden yüklendi ve onaylandı; GPS 9600 baud ile çalışmayı sürdürdü. Güncellemeyi yarıda kesme de kartta denendi: eski yazılım yerinde kaldı.

## 5.55.0
GPS alıcısı C6'ya taşındı (C6 yazılımı 0.3.0).
- **Bağlantı açıkken GPS alıcısı C6'ya bağlanır:** GPS TX → C6 GPIO10, besleme C6'nın 3V3 ve GND uçlarından.
- C6 alıcının hızını kendisi bulur ve sağlama toplamı tutan NMEA cümlelerini HamDeck'e aktarır. Konum, saat, uydular ve gökyüzü haritası STATION > GPS sayfasında eskisi gibi çalışır; RECEIVER satırı `ON  C6 IO10  ... baud` der.
- C6 BOARD sayfasında GPS satırı: C6'nın okuduğu hız ve cümle sayısı.
- Bozuk cümle C6'da atılır, HamDeck'e gitmez. Bağlantı koparsa konum 5 saniyede "yok" olur; eski konum gösterilmez.
- Bağlantı kapatılırsa HamDeck yeniden kendi IO19 girişini dinler.
- C6'nın USB konsolu artık GPS'in hızıyla (çoğu alıcıda 9600) yazar; nedeni kılavuzda.
- Simülasyon: 2065 denetim geçti (16'sı yeni), iki koşu birebir aynı.
- Kartta denendi: C6, HamDeck üzerinden 0.2.0'dan 0.3.0'a güncellendi ve GPS C6 üzerinden geldi.

## 5.54.0
C6 artık HamDeck üzerinden güncelleniyor (C6 yazılımı 0.2.0).
- **C6 yazılımı HamDeck'in yazılımının içinde taşınır.** C6'daki sürüm içeridekinden farklıysa SETTINGS > C6 BOARD sayfasında UPDATE C6 düğmesi parlar. İki dokunuşla onaylanır (UPDATE C6, sonra CONFIRM?); kendiliğinden başlamaz.
- **Aynı üç telden gider:** 1024 baytlık parçalar, her parça için yanıt beklenir; kaybolan ya da bozulan parça yinelenir. Sayfada yüzde ve ilerleme çubuğu, C6'da mor LED.
- **C6 dosyanın SHA-256 özetini doğrular;** tutmazsa dosyayı atar ve eski yazılımla sürer.
- **Yarıda kesilirse eski yazılım yerinde kalır.** C6 15 saniye veri gelmezse yarım dosyayı kendisi atar.
- **Geri dönüş:** yeni yazılım 90 saniye içinde HamDeck'le tanışamazsa ya da üç açılışta tanışamazsa C6 önceki yazılıma döner.
- **C6'da 0.1.0 varsa** sayfa NEEDS USB der: 0.2.0 bir kez C6'nın kendi USB'sinden yüklenir, sonrakiler HamDeck'ten gider.
- C6 BOARD sayfasında düğmeler üç oldu: BACK, güncelleme düğmesi, LINK ON / LINK OFF.
- Yeni betik `scripts/c6_embed.py`: derlenmiş C6 dosyasını `EVBoard_AirRadar/src/c6_fw.h` içine gömer. Bu sürümde C6 0.2.0 gömülüdür (387.152 bayt; kullanıcının Arduino IDE derlemesi).
- Simülasyon: 2049 denetim geçti (48'i yeni: tam güncelleme, kayıp ve bozuk parçalar, yanlış özet, yazma hatası, yarıda kopma, iptal, C6'nın eski sürümle dönmesi, hiç dönmemesi), iki koşu birebir aynı.
- Kartta denendi: aynı sürüm REINSTALL ile hattan yeniden yazıldı, C6 yeni kopyayla açılıp onayladı, bozuk çerçeve yok. Farklı sürüme güncelleme, yarıda kesme ve geri dönüş kartta henüz denenmedi.

## 5.53.0
Yardımcı kart (ESP32-C6) bağlantısının ilk aşaması.
- **Yeni sayfa: SETTINGS > C6 BOARD.** HamDeck ile ESP32-C6-DevKitC-1 arasındaki bağlantıyı açar ve izler: C6'nın kartı, yazılım ve protokol sürümü, çalışma süresi, çerçeve sayaçları, C6'nın son günlük satırı. SETTINGS sekiz kutu oldu.
- **Bağlantı üç tel:** S3 GPIO19 (RX) ← C6 GPIO22 (TX), S3 GPIO20 (TX) → C6 GPIO23 (RX), GND. 921600 baud. Uçlar iki kartın Espressif belgelerindeki dağılıma göre seçildi: HamDeck'te boşta kalan tek çift bu.
- **C6 için temel yazılım** depoda `HamDeckC6/` klasöründe (sürüm 0.1.0): tanışır, saniyede bir nabız yollar, günlük satırı aktarır. LED mavi yanıp sönerse arıyor, yeşilse bağlı. Bir kez C6'nın kendi USB'sinden yüklenir; sonraki sürümlerde HamDeck üzerinden güncellenecek.
- **Protokol kodu** (`src/link_proto.h`): COBS çerçeve, CRC16, etiket-uzunluk-değer alanları. Tasarım belgesindeki iki hesaplanmış örnek çerçeveyle bayt bayt aynı.
- **Bu sürümde modül yok:** GPS, telsiz ve ölçüm sonraki aşamalarda.
- **GPS girişi:** GPIO19 GPS girişiyle ortak. Bağlantı açıkken HamDeck'teki GPS girişi kapanır, kapatınca geri gelir. GPS sonraki aşamada C6'ya taşınacak.
- Bağlantı varsayılan olarak kapalıdır; kapalıyken hiçbir uç ve hiçbir davranış değişmez.
- Otomatik derlemeye C6 yazılımı ve iki klasördeki protokol dosyasının aynılığı eklendi.
- Simülasyon: 2001 denetim geçti (30'u yeni), iki koşu birebir aynı. Simülatördeki "sahte C6" gerçek C6 mantığıyla çalışır. Kartta denendi: C6 yazılımı yüklendi, C6 HamDeck'ten 5 V ile beslendi, bağlantı kuruldu (C6 LED yeşil).
- C6 yüklenirken "No serial data received" hatası alırsanız karttaki J5 atlamasına bakın: takılı değilse port görünür ama modül beslenmez.

## 5.52.1
- **KEYER düzeltmesi (kartta görülen hata):** bir hafızaya dokununca gönderim hemen `STOPPED: TIME LIMIT` yazıp duruyordu, hiç ses çıkmıyordu. Süre hesabı, dokunmanın döngünün saatinden birkaç milisaniye sonra işlenmesini hesaba katmıyordu. Düzeltildi.
- Aynı hata iki yerde daha vardı ve düzeltildi: ses kaydı silerken `SURE` sorusu kendiliğinden kapanabiliyordu; balon sayfasında SondeHub tahmin isteği, sorulduğu anda düşebiliyordu (5.42'den beri).
- Bu hata simülatörde görünmüyordu (orada saat bir tur içinde ilerlemez); bu durumu taklit eden üç test eklendi.
- Simülasyon: 1971 denetim geçti, iki koşu birebir aynı. **Kartta denendi (18.12.2026):** KEYER'de CW hafızası hoparlörden çalıyor. Ses kaydı yükleme ve SondeHub tahmini ayrıca denenmedi.

## 5.52.0
Bellek düzeni, birinci tur. Yeni özellik yok.
- **Neden:** 5.51'in bellek uyarısı kartta yandı. Ölçüm: ana sayfada boşta iç bellek 16 KB boş, en düşük 4 KB, en büyük tek parça 8 KB. 5.48'de her şeyin koptuğu değer 3,4 KB'ydi; pay çok dardı.
- **56 sabit tablo iç RAM'den PSRAM'e taşındı** (simülatör ölçüsüyle 42,7 KB): APRS mesajları, DMR çağrı tablosu, DX ülke tabloları, istasyon ve röle listeleri, QR matrisi, Wi-Fi listeleri, METAR / TAF metinleri ve işlevlerin içindeki satır / paket tamponları. Tablolar açılışta `memInit_*()` ile ayrılır.
- **Dokunulmayanlar:** ses yolu ve kesmeyle ilgili tamponlar iç RAM'de kaldı. Ekran şerit tamponu (7,7 KB) ekranı yavaşlatabileceği için ikinci tura bırakıldı.
- **Açılışta aşama aşama bellek satırları** seri porta yazılır (`Bellek[acilis]`, `[tablolar]`, `[wifi bagli]`, `[setup bitti]`) ve bir dakika sonra görev yığınlarının boş payı (`Bellek: yigin payi`). İkinci turda neyin kırpılacağına bu ölçümle karar verilecek.
- **Derlemede iç RAM bütçesi:** GitHub'daki otomatik derleme artık sabit değişkenlerin toplamını bir sınırla karşılaştırır (`scripts/check_ram_budget.py`, `scripts/bellek_butcesi.txt`). 5.49.0'da 129840 bayttı. Bir tablo yanlışlıkla iç RAM'e eklenirse derleme kırmızıya döner; 5.44 - 5.48'deki hatayı simülatör yakalayamamıştı.
- Simülasyon: 1967 denetim geçti (7'si yeni), iki koşu birebir aynı; davranış değişmedi.
- **Kartta denendi (18.12.2026):** ana sayfada boşta iç bellek 16 KB'den 70 KB'ye, en düşük değer 4 KB'den 25 KB'ye, en büyük tek parça 8 KB'den 30 KB'ye çıktı; özellikler çalışıyor, `LOW MEMORY` uyarısı söndü.

## 5.51.1
Günlük denetimlerin (Duet: kılavuz; ChatGPT: kod) bulguları; hepsi kodda doğrulandıktan sonra düzeltildi. Yeni özellik yok.
- **Yıldırım uyarısı metni (güvenlik):** HOME ve STATION artık "disconnect antennas" demiyor. Fırtına başladıktan sonra anten ya da kablo sökmek tehlikelidir; yeni metin: `THUNDERSTORM FORECAST - do not touch the antenna or its cables`. Kılavuza "anteni fırtına gelmeden önce ayırın" eklendi.
- **LOGBOOK:** okunamayan defter kenara alınırken önceki kurtarma kopyası (`/qso.bad`) artık silinmiyor; boş bir ad kullanılıyor (`/qso.bad1` .. `/qso.bad9`). On ad da doluysa hiçbir şey silinmez, defter yüklenmemiş sayılır ve üstüne yazılmaz.
- **SSTV galerisi:** galeri doluyken eski resim, yeni dizin başarıyla yazılmadan silinmiyor. Dizin yazılamazsa yeni resim saklanmaz, eskiler yerinde kalır.
- **SSTV BMP indirme:** eksik ya da okunamayan dosya artık siyah satırlarla tamamlanıp tam boyutlu resim gibi gönderilmiyor; kısa dosya reddedilir, okuma hatasında indirme kesilir.
- **QUAKES:** 30 dakikadan eski liste sarı `NOT CURRENT: last updated ... ago` ile gösterilir; boş ve eski bir liste artık "son 24 saatte deprem yok" demez.
- **Deprem uyarıları AFAD olay kimliğine göre ayrılır.** Önceden olay saatine bakılıyordu: listeye geç giren (daha yeni bir deprem bildirildikten sonra yayımlanan) ya da aynı saniyeye düşen ikinci deprem atlanabiliyordu.
- **Balon takibi:** alçalırken iki dakika sinyal gelmeyince hemen `DOWN?` denmiyor. Önce `SIGNAL LOST at <yükseklik>`; `DOWN?` ve sesli uyarı ancak akış bağlıyken ve son yükseklikten yere inecek kadar süre geçince. Bağlantı kopukluğu "indi" sayılmaz.
- **AIR PROFILE:** birbirine yakın (150 m içinde) katman çifti 6'dan azsa "NO DUCT" denmez, "veri yetersiz" kalır.
- **Kılavuz (TR / EN):** sürüm satırı güncellendi; SCREEN & LED / TIMEZONE yerine DISPLAY / TIME ZONE; THEME & CYCLE'ın DISPLAY sayfasındaki düğme olduğu yazıldı; STATION CLOCK resmi ve "ISS ve günün bilgisi" BEACONS'tan CLOCK bölümüne taşındı; PREFIX LOOKUP, TOOLS'tan çıkarılıp DX & LOG altında kendi başlığına alındı.
- Simülasyon: 1960 denetim geçti (21'i yeni), iki koşu birebir aynı. **Kartta denenmedi.** Simülatörde sınanamayanlar: SSTV dizininin yazılamadığı durum (depolama hatası taklidi yok) ve balonda akışın koptuğu durum.

## 5.51.0
- **İç bellek uyarısı.** 5.44 - 5.48'de iç RAM tükendiğinde bunu gösteren bir şey yoktu; cihaz yalnızca "bağlanamadı" diyordu. Artık boş iç bellek 5 saniyede bir ölçülür; 16 KB'nin (ya da en büyük boş blok 8 KB'nin) altına inerse:
  - HOME'un alt satırında kırmızı `LOW MEMORY - connections may fail` yazar; dokununca SYS INFO açılır.
  - SYS INFO'da bellek satırı kırmızı olur ve `LOW` yazar; bu açılışta bir ara azaldıysa sarı kalır.
  - Seri porta `Bellek: IC BELLEK AZ (bos ..., en buyuk blok ...)` yazılır (10 dakikada bir); web panelinin durum verisine `heap.low` eklendi.
- Açılıştan bir dakika sonra seri porta tek satır bellek özeti yazılır (`Bellek: ic bos ..., en buyuk blok ..., en dusuk ..., PSRAM bos ...`): bir sürümden ötekine karşılaştırmak için.
- SYS INFO'daki bellek satırı ve web panelindeki değerler zaten vardı; yeni olan uyarıdır. **Eşikler tahmindir** (ölçülmüş bir sınıra dayanmıyor); karttan gelen değerlere göre ayarlanacak.
- README'deki "Yapılması planlananlar" listesi tamamlandı: keyer'in kalanları, balon kayıt defteri, Kandilli, başka yayıncıların Türkçe yayınları, menü düzeninden kalanlar, RTL-SDR denemesi eklendi.
- Simülasyon: 1939 denetim geçti (12'si yeni), iki koşu birebir aynı. **Kartta denenmedi.**

## 5.50.0
- **Hafızalı keyer (HAM RADIO > TOOLS > KEYER).** Beş CW metni ve beş ses kaydı tek dokunuşla gönderilir. Fikir TA3OPS'un ESP32-S3 hafızalı keyer'inden (kullanım kılavuzundan) alındı; kod alınmadı.
- **Çıkış yalnızca hoparlör / ses çıkışıdır; telsiz VOX ile gönderir.** Cihaz telsizi anahtarlamaz ve PTT'ye basmaz (kartta boş çıkış ucu yok). CW ses tonu olarak gider. Anahtar ve PTT hattı, maniple girişi yardımcı kartla (ESP32-C6) gelecek; tasarımı `docs/BAGLANTI_PROTOKOLU.md` bölüm 5.2'ye yazıldı.
- **CW:** hız 5 - 40 WPM (WPM - / WPM +), ton MORSE sayfasının tonu. Harf, rakam, `/ ? . , =` ve köşeli parantezle prosign (`[AR]`, `[SK]`). Gönderirken bir hafızaya dokunmak durdurur. EDIT metni klavyeyle değiştirir (60 karakter).
- Yazılmamış hafızalar çağrı işaretinden kurulan hazır metinlerdir ve çağrı işareti değişince kendiliğinden değişir.
- **Ses:** kayıtlar web panelinden yüklenir (KEYER MEMORIES). Tarayıcı dosyayı 16 kHz, tek kanal, 8 bit'e çevirir, 12 saniyede keser. DEL ikinci dokunuşla siler.
- Güvenlik: tek gönderim CW'de en çok 2 dakika, seste en çok 30 saniye; sayfadan çıkınca durur; ses kapalıyken gönderilmez; gönderirken web'den yükleme ve silme reddedilir. Web panelinden gönderme başlatılamaz.
- Bellek: metinler ve ses tamponu PSRAM'de, kayıtlar depolamada (en çok 960 KB); iç RAM'e tablo eklenmedi.
- TOOLS menüsü yedi kutu oldu.
- Kayıtlar ve CW metinleri yedek dosyasına girmez.
- Simülasyon: 1927 denetim geçti (61'i yeni), iki koşu birebir aynı. **Kartta denenmedi:** hoparlörden çıkan sesin düzeyi, telsizin VOX'unu açıp açmadığı ve tarayıcıdaki ses dönüşümü (simülatörde tarayıcı yok) yalnızca kartta görülebilir.

## 5.49.0
- **Menü ağacı yeniden düzenlendi (Miller yasası: bir menüde en çok yedi seçenek).** Hiçbir sayfa silinmedi, yalnızca yerleri değişti; ilgili sayfalar aynı kutuda toplandı. Önce: HOME 9, HAM RADIO 9 kutu + 2 düğme, PROPAGATION 9, TOOLS 9, SETTINGS 9, APRS NETWORK 8. Şimdi hepsi 7 ya da daha az; her menüde yeni sayfalar için boş kutu var.
- **HOME:** yedi kutu ve sönük SETTINGS. CLOCK kutusunun adı **STATION** oldu: saat doğrudan açılır, altta **WEATHER** ve **GPS** düğmeleri vardır (GPS kutusu kalktı; GPS'ten BACK saate döner).
- **HAM RADIO (7):** BAND PLAN, REPEATERS, PROPAGATION, **DX & LOG** (DX CLUSTER, POTA, LOGBOOK, PREFIX), **ON AIR**, TOOLS, EMERGENCY. Alttaki QUAKES ve CONTESTS düğmeleri kalktı. Yarışma ya da çevrim sürerken ON AIR, deprem uyarısından sonraki bir saat EMERGENCY kutusu sarı yanar.
- **ON AIR:** NETS, CONTESTS ve SWL artık üç sekme; üçü de görünür (önceden tek düğme sırayla dolaştırıyordu). Sayfa ilk açılışta NETS ile açılır.
- **EMERGENCY:** üçüncü sekme **QUAKES** deprem sayfasını açar.
- **PROPAGATION (7):** ALL VIEW, HF INDICES, BEACONS, OPENINGS, VHF DX, AURORA, MOON / EME. IONOSONDE, HF INDICES sayfasında düğme oldu. WEATHER, STATION sayfasına taşındı. RF LINKS yalnızca APRS > NETWORK altında kaldı.
- **TOOLS (6):** GRID, ANTENNA/RF, REFERENCE (fonetik, Q kodları, RST tek kutu), MORSE, DTMF, SSTV.
- **SETTINGS (7):** WIFI, LOCATION, CALLSIGN, UNITS, TIME ZONE, DISPLAY (eski SCREEN/LED; THEME & CYCLE bu sayfadaki düğme), SOUND. Altta SYS INFO, BACK, RESET.
- **APRS > NETWORK (7):** FRIENDS ve PROXIMITY tek kutu: **ALERTS**. Kutu FRIENDS sayfasını açar; PROXIMITY o sayfada düğmedir.
- **HOME alt satırı dokunulabilir:** satırda yıldırım, deprem ya da izlenen balon yazıyorsa dokununca ilgili sayfa açılır (balon için TRACK sayfası, radar moduna geçerek).
- **Önerdiğim ama yapmadığım:** mod menülerindeki HOME ve SETTINGS kutuları yerinde kaldı (menüler zaten en çok beş kutu; kaldırsaydım DMR ve SATELLITES menüsü boş kalırdı). GLIDERS sayfası planör ve balon diye ikiye bölünmedi.
- Kılavuzların başına menü ağacı ve "ne nereye taşındı" tablosu eklendi; menü ekran görüntüleri yenilendi.
- Yeni bir tablo ya da ağ isteği eklenmedi; bellek kullanımı değişmedi.
- Simülasyon: 1866 denetim geçti (60'ı yeni; eski denetimlerin menü yolları yeni ağaca uyarlandı), iki koşu birebir aynı. **Kartta denendi (16.12.2026):** kullanıcı yeni menü ekranlarının çalıştığını bildirdi.

## 5.48.1
- **Düzeltme (kartta görüldü): 5.44.0 - 5.48.0 arası sürümlerde cihaz hiçbir yere bağlanamıyordu.** APRS-IS, Mesh, indirmeler ve web paneli çalışmıyor, bazen açılışta yeniden başlıyordu (`phy_track_pll_init` hatası). Neden: yeni sayfaların tabloları (yarışmalar, çevrimler, yayınlar, depremler: yaklaşık 23 KB) iç RAM'e konmuştu ve şifreli bağlantılara bellek kalmadı; seri portta `bos ic bellek 3424` görünüyordu. Bu tablolar ve 5.39'da eklenen planör / balon tabloları (yaklaşık 9 KB) PSRAM'e taşındı; iç RAM'de yaklaşık 32 KB yer açıldı.
- Bu hata simülasyonda görülemez (bilgisayarda bellek sınırı yok) ve derlemede de görünmez; ancak kartta çıkar. 5.44 - 5.48'i kartta denenmeden art arda yazmam hatayı büyüttü.
- Simülasyon: 1806 denetim geçti, iki koşu birebir aynı. **Kartta denendi (16.12.2026):** bağlantılar geri geldi, listeler yükleniyor; QUAKES, CONTESTS / NETS / SWL, saat ekranı, ALL VIEW ve OPENINGS çalışıyor. Balon takibinin canlı kısımları (uçan balon gerektirir) ve AFAD saatlerinin UTC olduğu ayrıca doğrulanmadı.

## 5.48.0
- **Şu an Türkçe yayında (CONTESTS sayfasında SWL görünümü):** kısa dalgadaki Türkçe yayınların günlük çizelgesi. O an yayında olanlar sarı ve üstte (`ON AIR, 1h 29m left`), ötekiler başlamasına kalan süreyle. Satırda frekans, istasyon, saatler (UTC ve Türkiye saati), metre bandı ve hedef bölge. Görünüm düğmesi sırayla dolaşır: CONTESTS, NETS, SWL.
- **Veri projenin kendi deposunda:** `Code/yayinlar.csv`. İlk içerik TRT'nin [frekanslar sayfasındaki](https://radyo.trt.net.tr/frekanslar) Türkiye'nin Sesi Radyosu tablosu: 25.10.2026 - 28.03.2027 dönemi, yedi Türkçe yayın. Cihaz TRT'ye gitmez; dosyayı kendi depomuzdan, yalnızca SWL açıkken ve 24 saatte bir indirir.
- **Dönem denetimi:** kısa dalga çizelgeleri yılda iki kez değişir. Her satırda dönemin başı ve sonu yazar; dönem bitince satırlar "old season" diye soluklaşır ve sayfa uyarır. Otomatik denetim (`scripts/validate_yayinlar.py`) dosyanın biçimini sınar ve dönemi bitmiş satırlar için uyarı verir.
- **Sınırları:** TRT'nin tablosunda saat dilimi yazmıyor; Türkiye saati sayıldı (bilinen UTC çizelgesiyle uyuşuyor, yine de bir yayını dinleyerek doğrulayın). Orta dalga yok: TRT'nin sayfasında orta dalga frekansı yer almıyor. Başka ülkelerin Türkçe yayınları için kullanmayı düşündüğüm EiBi listesi okunamadı; güvenilir bir kaynak gösterirseniz dosyaya eklenir.
- "Tamamen çevrimdışı" yapılmadı: gömülü tablo altı ayda bir eskirdi. Dosya bir kez indirildikten sonra hesap cihazda yapılır.
- Simülasyon: 1806 denetim geçti (18'i yeni), iki koşu birebir aynı. Kartta denenmedi.

## 5.47.0
- **Son depremler (HAM RADIO > QUAKES):** HAM RADIO menüsünde HOME'un solundaki yeni düğme. Son 24 saatin M3.0 ve üstü depremleri, yeniden eskiye: büyüklük, yer, saat (UTC), size uzaklık ve yön, derinlik. M4 ve üstü sarı, M5 ve üstü kırmızı. **EMERGENCY** düğmesi tek dokunuşla acil durum frekansları sayfasına geçer.
- **Deprem uyarısı (ALERT, varsayılan açık):** cihaz listeyi arka planda 5 dakikada bir yeniler (veri tasarrufunda 15 dakikada bir). Son 30 dakikada olmuş bir deprem M4.0 ve üstüyse, ya da M3.0 ve üstü olup size 100 km'den yakınsa: ses çalar, ekran uyanır, HOME ya da saat ekranındaysanız deprem sayfası açılır. Bir saat boyunca HOME'un alt satırında yazar ve QUAKES düğmesi yanar. Aynı deprem bir kez bildirilir; ses sessiz saatlere uyar. ALERT kapatılırsa arka planda istek yapılmaz, liste yalnızca sayfa açıkken yenilenir.
- **Bu bir erken uyarı değildir:** veri depremden dakikalar sonra yayımlanır. Cihaz sarsıntıyı önceden bildiremez.
- **Kaynak: AFAD** deprem veri servisi (resmî, anahtarsız). Cevabın biçimi 2026-12-15'te gerçek cevaptan okundu. **Doğrulanmayan nokta:** cevaptaki saatte saat dilimi yazmıyor; UTC sayıldı. Kartta sayfadaki saati AFAD'ın sitesiyle karşılaştırın; üç saat kayıksa bildirin.
- **Kandilli eklenmedi:** istenmişti, ama sayfası okunamadı (site otomatik erişim kurallarını vermedi); koşulu ve bugünkü biçimi görülmeden eklenmedi.
- Simülasyon: 1788 denetim geçti (26'sı yeni), iki koşu birebir aynı. Kartta denenmedi.

## 5.46.0
- **Saat haritasında ISS (STATION CLOCK):** gece-gündüz haritasında ISS'in şimdiki yeri ve önündeki bir turluk yer izi (kesik mavi çizgi). ISS ufkunuzun üstündeyse simge sarı olur. Uydu öğeleri SATELLITES için indirilenlerdir; bunun için ek indirme yapılmaz, öğe yoksa çizilmez.
- **Günün bilgisi şeridi:** saat ekranında güneş satırının altında tek satır; saatte bir değişir (Q kodları, fonetik alfabe, anten formülleri, rapor, işletme, bantlar, güvenlik: 42 satır, tamamen çevrimdışı). AUTO CYCLE saat ekranını gösterdiği için döngüde de görünür.
- **Hatırlatma:** tek sayılı dakikalarda şerit, varsa hatırlatmaya döner (sarı): süren çevrim, bir saat içinde başlayacak çevrim, süren yarışma ya da 24 saat içinde başlayacak yarışma. Yalnızca eldeki listelerden çalışır; CONTESTS sayfasını o gün açmadıysanız hatırlatma olmaz (kendiliğinden indirme yok).
- **Yapılmayan:** PROPAGATION sayfasına bant özeti. Sayfa zaten sekiz HF bandının gündüz ve gece durumunu gösteriyor.
- Simülasyon: 1762 denetim geçti (17'si yeni), iki koşu birebir aynı. Kartta denenmedi.

## 5.45.0
- **Türkiye telsiz çevrimleri (CONTESTS sayfasında NETS düğmesi):** haftalık çevrimler, sıradaki oturuma göre sıralı. Süren çevrim sarı ve üstte (`NOW, 40min left`), gelecekler başlamasına kalan süreyle. Her satırda gün, saat (Türkiye saati), süre, frekans ya da röle, ton ve çağrı işareti. Bir çevrim sürerken HAM RADIO menüsündeki CONTESTS düğmesi yanar (liste indirilmişse).
- **Veri projenin kendi deposunda:** `Code/cevrimler.csv` (20 çevrim). Liste [ta73.com.tr/telsiz-cevrimleri](https://ta73.com.tr/telsiz-cevrimleri) sayfasından 2026-12-15'te elle derlendi; cihaz o siteye gitmez. Düzeltme ve ekleme GitHub'dan yapılır; otomatik denetim dosyanın biçimini sınar (`scripts/validate_cevrimler.py`). Dosya yalnızca NETS görünümü açıkken ve 24 saatten eskiyse indirilir.
- Çevrim saatleri ve röleleri değişebilir (Kadıköy çevriminin rölesi her hafta değişiyor); çağrıdan önce düzenleyenin duyurusuna bakın. Bir çevrimin süresi kaynakta yoktu, 60 dakika varsayıldı (dosyada notlu).
- Simülasyon: 1745 denetim geçti (26'sı yeni), iki koşu birebir aynı. Kartta denenmedi.

## 5.44.0
- **Yarışma takvimi (HAM RADIO > CONTESTS):** süren ve yaklaşan yarışmalar, yaklaşık bir haftalık. Süren yarışmalar sarı ve üstte (`NOW, 3h 20m left`), gelecekler başlama sırasıyla (`in 1d 5h`); her satırda başlangıç ve bitiş (UTC), birden çok oturum varsa sayısı. PAGE ile sayfa değişir. Bir yarışma sürerken HAM RADIO menüsündeki CONTESTS düğmesi yanar (liste indirilmişse).
- **Kaynak: WA7BNM Contest Calendar** RSS akışı; sayfada adı ve adresi yazar. Yük en azda: yalnızca sayfa açıkken ve eldeki liste 12 saatten eskiyse istenir; UPDATE en çok saatte bir; sayfa kapalıyken hiç istenmez. Liste kalıcı değildir.
- **Kullanım koşulu notu:** sitenin koşulu otomatik erişimi, saydığı kullanımlar dışında yazılı izne bağlıyor; RSS için saydığı kullanım kulüp ve kâr amacı gütmeyen web siteleri. Bir cihazın okuması koşulda açıkça yer almıyor; özellik proje sahibinin kararıyla açıldı. `63_yarismalar.ino` içinde `CONTEST_RSS_ALLOWED 0` ile kapatılır. Bruce Horn'dan (WA7BNM) izin istemek hâlâ doğru adım.
- Simülasyon: 1719 denetim geçti (29'u yeni), iki koşu birebir aynı. Akışın biçimi 2026-12-15'te gerçek akıştan okundu; kartta denenmedi.

## 5.43.0
- **Sondanın ölçümleri:** balon sayfasında yeni **AIR** satırı: sıcaklık, nem, basınç ve pil gerilimi (lokatör POSITION satırına taşındı). Listeden (UPDATE) ve canlı akıştan gelir; her sonda hepsini göndermez.
- **Hava profili ve kanallaşma göstergesi (GRAPH açıkken grafiğe dokunun: AIR PROFILE):** izlenen sondanın 6000 m altındaki sıcaklık ve nem ölçümleri 50 m'lik katmanlarda toplanır (yükselirken de alçalırken de). Solda sıcaklık ve çiy noktası, sağda M eğrisi çizilir. M'nin yükseklikle azaldığı katman **kanal (duct)** olarak bildirilir: tabanı, tavanı ve gücü (dM). Kanal yoksa en dik gradyan yazılır (standart hava yaklaşık -40 N/km; -79'dan dik olan `STEEP GRADIENT`; kanal -157'nin altıdır). Basınç göndermeyen sondada standart atmosfer basıncı kullanılır ve sayfada belirtilir.
  - Sonuç 6 saat boyunca **HAM RADIO > PROPAGATION > OPENINGS** sayfasında tek satırlık not olarak durur: hangi sonda, saat, size göre yeri, kanal ya da "kanal yok".
  - **Sınırı:** balonun geçtiği yerdeki tek bir sondajdır, bölgenin tamamını göstermez. Alt katmanlar için balonu yere yakınken izliyor olmak gerekir (kalkıştan sonraki ilk dakikalar ya da inişin sonu). Kanalın hangi bantları taşıyacağı hesaplanmıyor: kesim dalga boyu formülü kaynaktan doğrulanamadı.
- **Durum satırı:** izleme sürerken HOME ekranının altında (sürüm yazısının yerinde) ve radarın alt kenarında tek satır: balonun adı, yükseliyor mu alçalıyor mu, yüksekliği, tahmini inişin uzaklığı, yönü ve kalan süre. Yükselirken, alındıysa SondeHub'ın iniş yeri ve saati; sinyal kesilince `DOWN?` ve ne zaman duyulduğu yazar.
- **APRS balonları:** APRS-IS bağlantısı açıkken (APRS modu ya da STAY CONNECTED) duyulan balonlar GLIDERS listesine ve radara girer: balon simgeli istasyonlar ile adı -11 ile biten ve yerden en az 300 m yukarıda yükseklik bildiren istasyonlar. **Yeni bağlantı ya da süzgeç yok;** yalnızca zaten gelen paketlere bakılır. Dikey hız ardışık iki paketten hesaplanır. UPDATE listeyi yenileyince son 3 saatin APRS balonları listede kalır. İzlenen balon APRS'ten de duyuluyorsa konumları uçuş kaydına, rüzgâr tablosuna ve tahmine girer.
- Simülatör: derleme hatasında eski ikilinin çalışmasını önleyen düzeltme (`rs.sh`). Bu sürümün ara adımlarında hata satırları gözden kaçmış ve eski ikili çalışmıştı; buradaki sonuçlar düzeltmeden sonra yeniden derlenerek alındı.
- Simülasyon: 1690 denetim geçti (38'i yeni), iki koşu birebir aynı. ESP32-S3 derlemesi bu ortamda yapılamadı; kartta, gerçek sonda ölçümleriyle ve gerçek APRS balonuyla denenmedi. Gerçek sondaların nem ve sıcaklık ölçümlerindeki gürültünün yanlış "kanal" üretip üretmeyeceği bilinmiyor (eşik 2 M birimi).

## 5.42.0
- **SondeHub'ın kendi iniş tahmini (balon sayfası):** SondeHub her balon için gerçek rüzgâr modeliyle bir uçuş yolu hesaplıyor. Artık istenince o da gösteriliyor: tahmini iniş yeri ve saati; balon hâlâ yükseliyorsa beklenen patlama yüksekliği ve saati.
  - **Yalnızca siz isteyince sorulur:** TRACK'e basınca bir kez ve sayfada tahmin alanına dokununca. Aynı balon için en çok 5 dakikada bir; kendiliğinden ya da düzenli sorulmaz (SondeHub düzenli sorgu istemiyor). Sayfa tahminin kaç dakikalık olduğunu yazar.
  - Yükselen balonda sayfanın tahmin alanında SondeHub'ın tahmini görünür; alçalan balonda cihazın kendi tahmininin altında tek satır olarak.
  - Radarda beyaz noktalarla tahmini yol ve iniş yerinde beyaz kare (`SH`); GRAPH'ta beyaz noktalar; MAP QR'da üçüncü kod.
- **Geç açılan izlemede tahmin düzeldi:** SondeHub'ın tahmini yolundan her 500 m'lik katmanın model rüzgârı çıkarılıyor. Cihazın kendi tahmini, balonun ölçmediği katmanlarda artık bunu kullanıyor (sıra: kendi ölçümü, model rüzgârı, en yakın ölçülmüş katman). Başlık ikisinin payını yazar: `winds: own 6%, model 94% of the way down`. Cihazın tahmini her ölçümde yenilenir; SondeHub'ınki istendiği andaki hâliyle kalır.
- **gzip açıcı (`64_gzip.ino`):** SondeHub tahmin cevabını her zaman gzip ile sıkıştırılmış gönderiyor; ESP32 bunu kendisi açmıyor. Küçük bir açıcı eklendi; sonunda gzip'in CRC-32'si ve boyutu denetlenir, bozuk cevap kullanılmaz.
- **Yapılmayan:** balonun uçuş geçmişini SondeHub'dan çekmek. Okuyunca görüldü: tek balon için sunucu saniyede bir ölçüm döndürüyor (iki saatlik uçuş megabaytlar tutar); bu cihaza uygun değil. Model rüzgârı aynı işi tek küçük istekle görüyor.
- Simülasyon: 1652 denetim geçti (42'si yeni), iki koşu birebir aynı. gzip açıcı gerçek bir sıkıştırıcının ürettiği üç dosyayla sınandı (sabit ve dinamik Huffman, çok bloklu 200 KB). Canlandırılan geç izlemede (20 km'de açıldı, balon SondeHub'ın beklediğinden erken patladı) patlama anındaki tahmin gerçek iniş yerine 0,5 km, SondeHub'ın önceki tahmini 6 km, model rüzgârı olmadan 37 km uzaktaydı. Bu rakamlar yine yöntemin kendi içinde tutarlı olduğunu gösterir, gerçek doğruluğu değil: canlandırılan balon aynı hava modeline ve SondeHub cevabındakiyle aynı rüzgâra uyuyor. **Gerçek SondeHub cevabıyla denenmedi:** cevabın biçimi SondeHub'ın sunucu kaynak kodundan okundu, canlı doğrulanmadı. ESP32-S3 derlemesi bu ortamda yapılamadı.

## 5.41.0
- **Balon izleme: uçuş kaydı.** TRACK açıkken izlenen balonun konumları saklanır (en az 10 saniye arayla, en çok 720 kayıt; dolunca seyreltilir). Bu kayıttan üç şey çıkar:
  - **İniş tahmini artık balonun kendi ölçtüğü rüzgârlarla yapılır.** Gelen her ölçümün yatay hızı ve yönü 500 m'lik yükseklik katmanlarına yazılır; alçalırken her katmandan o katmanın rüzgârıyla geçilir. Alçalma hızı da tek ölçümden değil, deniz düzeyine indirgenip yumuşatılmış değerden alınır. Sayfa, yere kadar olan yolun yüzde kaçında rüzgârın ölçülmüş olduğunu yazar. İzleme geç açıldıysa ölçülmemiş katmanlarda en yakın ölçülmüş katmanın rüzgârı kullanılır; hiç ölçüm yoksa eski kaba tahmine (sabit rüzgâr) döner. İzlenmeyen balonlarda tahmin eskisi gibidir.
  - **Radarda uçuş izi:** yükseliş mavi, alçalış sarı çizgi; patladığı yerde beyaz çarpı (`BURST`); tahmini iniş yerinde sarı nişan (`LANDING`, sinyal kesilince `DOWN?`) ve son yerden oraya kesik çizgi. Yalnızca TRACK açıkken çizilir.
  - **GRAPH (balon sayfasında yeni düğme):** yükseklik-zaman eğrisi, patlama noktası, yere kadar tahmini alçalma (kesik çizgi), en yüksek nokta ve saati, ortalama yükselme ve alçalma hızı, karşılaştığı en güçlü rüzgâr ve rüzgâr kaydının kapsadığı yükseklik aralığı. TRACK kapatılınca kayıt grafikte kalır; yeni bir izleme başlayınca ya da cihaz kapanınca silinir.
- **Patlama uyarısı:** yükselirken izlenen balon alçalmaya geçince bir kez ses (iniş 100 km içindeyse onun yerine iniş uyarısı çalar) ve seri porta `Balon uyarisi: ... patladi, en yuksek ... m`. İzleme alçalırken başladıysa patlama bildirilmez.
- İniş uyarısı ve MAP QR'daki tahmin de yeni tahmini kullanır.
- Yeni servis ya da istek yok: hepsi TRACK'in zaten aldığı akıştan hesaplanır. SondeHub'dan uçuş geçmişi istenmez; bu yüzden kayıt TRACK'i açtığınız andan başlar.
- Düzeltme: balon sayfasındaki tahmin açıklaması uzun mesafelerde sayfanın kenarından taşabiliyordu; kısaltıldı.
- Simülasyon: 1610 denetim geçti (45'i yeni), iki koşu birebir aynı. Canlandırılan bir uçuşta (yere yakın hafif rüzgâr, 8-14 km'de 35 m/sn jet, üstünde ters yönlü rüzgâr) patlama anındaki tahmin gerçek iniş yerine 0,1 km, eski sabit rüzgârlı tahmin 37 km uzaktaydı. **Bu rakam yöntemin kendi içinde tutarlı olduğunu gösterir, gerçek doğruluğu değil:** canlandırılan balon tahminle aynı hava modeline uyuyor ve rüzgâr uçuş boyunca değişmiyor. Gerçekte rüzgâr zamanla ve yerle değişir; paraşütün durumu ve arazi yüksekliği de hata katar. ESP32-S3 derlemesi bu ortamda yapılamadı; kartta ve gerçek balonla denenmedi.

## 5.40.0
- **Balon izleme (RADAR MENU > GLIDERS > bir balona dokunun):** yere inen sondayı bulmak için. Balonun sayfasında **TRACK** açılınca cihaz yalnızca o balonu SondeHub'ın canlı akışından izler; yükseklik, yükselme / alçalma hızı, sürüklenme yönü ve hızı, size uzaklık ve yön, konum, lokatör ve en son ne zaman duyulduğu saniyeler içinde yenilenir. İzlenen balon listede ve radarda da canlı görünür.
  - Bu, SondeHub'ın önerdiği yoldur (düzenli sorgu yerine WebSocket üzerinden MQTT akışı): her bağlantıda akışın adresi bir kez istenir, yalnızca o balonun konusuna abone olunur, hiçbir şey gönderilmez.
  - **Kaba iniş tahmini:** balon alçalmaya geçince tahmini iniş noktası, size uzaklığı ve kalan süre yazar. Son alçalma hızı yere doğru hava yoğunluğuyla yavaşlatılır, rüzgâr sabit sayılır; yer yüksekliği olarak ev konumunuzun yüksekliği alınır. Yükseklik ve rüzgâr arttıkça hata büyür; ekranda "rough" diye yazar.
  - **Sesli uyarı** (sessiz saatlere uyar): balon alçalmaya geçtiğinde tahmini iniş 100 km içindeyse bir kez; alçalırken sinyali iki dakika kesilince (yere inmiş sayılır) son yeriyle birlikte bir kez.
  - **MAP QR:** son duyulan yerin QR kodu; telefonun kamerasıyla okutunca harita o noktada açılır. Koda dokununca kaba iniş tahminine geçer.
  - Akış koparsa bir dakika sonra yeniden bağlanır; art arda beş hata olursa TRACK kendiliğinden kapanır. DMR modunda akış bekletilir. İzleme en çok 6 saat sürer. Aynı anda tek balon izlenir.
- QR kod üretici eklendi (`65_qr.ino`; 53 harfe kadar adresler). Ürettiği kodlar bağımsız bir çözücüyle (OpenCV) okutularak doğrulandı.
- Simülasyon: 1565 denetim geçti (43'ü yeni), iki koşu birebir aynı. ESP32-S3 derlemesi bu ortamda yapılamadı. **Kartta ve SondeHub'ın gerçek akışıyla denenmedi:** akış adresinin ve mesajların biçimi SondeHub'ın kendi istemcisindeki bilgiye dayanıyor. İlk denemede bağlanmazsa sayfadaki hata numarası ve seri porttaki `SondeHub akisi` satırı gerekir.

## 5.39.0
- **Planörler ve balonlar (RADAR MENU > GLIDERS, yeni sayfa):** uçak radarına iki yeni hedef türü. İkisi de sayfada listelenir, radar menzilinin içindeyse uçak radarında kendi simgesiyle görünür (planör: baklava, balon: halka ve sepeti) ve dokununca uçaklarla aynı ayrıntı sayfasını açar.
- **Planörler (Open Glider Network):** planör, çekici uçak, yamaç paraşütü, helikopter gibi FLARM / OGN cihazı taşıyan hava araçları; ad, yükseklik, tırmanma hızı, uzaklık ve yön.
  - **Varsayılan kapalıdır.** Sayfadaki **OGN ON** ile açılır; yalnızca RADAR modunda (ve bu sayfa açıkken) bağlanır. Alan radar menzilidir, en çok 150 km.
  - **Gizlilik (OGN kuralı):** bir hava aracı ancak OGN cihaz veritabanına sorulduktan sonra gösterilir. Sahibi "izlenmek istemiyorum" dediyse hiç gösterilmez. Kayıtlı değilse ya da "tanınmak istemiyorum" dediyse yalnızca türüyle (`GLIDER`, `PARA`, `TOW`...) gösterilir; tescili ve yarışma numarası yazılmaz. Veritabanına ulaşılamazsa hepsi gizli kalır. Cihaz adresi ekrana hiç yazılmaz.
  - ADS-B'nin zaten gösterdiği bir uçak ikinci kez çizilmez. Planör ayrıntı sayfası güzergâh sorgusu yapmaz; kimliği başka bir servise gönderilmez.
  - OGN sunucusuna çağrı işaretinizle değil, cihaza özgü salt okunur bir adla girilir.
- **Balonlar (SondeHub):** 300 km içinde, son 3 saatte duyulan meteoroloji radyosondaları ve amatör balonlar; yükseklik, yükselme / alçalma hızı, uzaklık, yön ve ne zaman duyulduğu.
  - SondeHub uygulamalardan düzenli sorgu yapmamalarını istiyor. Bu yüzden **yalnızca UPDATE'e bastığınızda sorulur, en çok 10 dakikada bir.** Sayfa açılınca, kendiliğinden ya da arka planda sorgu yoktur.
  - Gösterilen yer son bilinen yerdir; balon, duyulduktan sonraki 15 dakika boyunca radarda durur (içi boş simge: canlı değil).
  - İniş tahmini yok: o servis için önce SondeHub'a yazmak gerekiyor.
- **Veri kaynakları:** Open Glider Network (ODbL), OGN cihaz veritabanı, SondeHub (CC BY-SA 2.0). Koşulları 2026-12-14'te okundu; README'deki tabloya eklendi.
- Kod: `66_planor_balon.ino` (yeni). Simülasyon: 1522 denetim geçti (42'si yeni), iki koşu birebir aynı. ESP32-S3 derlemesi bu ortamda yapılamadı. **Kartta ve gerçek sunucularla denenmedi:** OGN paket biçimi ve SondeHub cevabı belgelerden yazıldı; OGN cihaz veritabanının cevabı buradan okunamadı (site otomatik erişime kapalı), biçimi OGN'nin kendi istemcilerindeki bilgiye dayanıyor. İlk denemede bir şey görünmezse seri porttaki `OGN` ve `SondeHub` satırları gerekir.

## 5.38.0
- **Açılışlardaki istasyon yerleri kalıcı:** APRS-IS'ten öğrenilen yerler (en çok 32 istasyon) artık cihazda saklanır; yeniden başlatınca boşalmaz. Yeni bir istasyon öğrenilince ya da bir istasyon 5 km'den çok yer değiştirince, en çok 5 dakikada bir yazılır. Bir günden eski bir yerin yanına yaşı yazılır (ör. `..., 556 km S of you, 3 d ago`); istasyon yeniden duyulunca not kalkar.
- **ALL VIEW'de X-ışını:** ilk panelin (SUN AND MAGNETIC FIELD) dördüncü satırında X-ışını sınıfı ve son patlama (ör. `X-ray B4.6, last flare C9.7`). M1–M4 için sarı `weak HF fade possible`, M5 ve üstünde kırmızı `HF fade-out likely`; ölçüm son bir saatin içindeyse. Uyarı yokken Bz güneye dönükse satırda eskisi gibi Bz notu durur. Ek istek yok; INDICES ile aynı veri.
- Simülasyon: 1480 denetim geçti (22'si yeni), iki koşu birebir aynı. ESP32-S3 derlemesi bu ortamda yapılamadı. Kartta henüz denenmedi.

## 5.37.0
- **Açılışlardaki istasyonların yeri (VHF / UHF OPENINGS > ayrıntı):** cihaz artık açılışta adı geçen istasyonların nerede olduğunu kendi öğrenir. Açılışlardaki çağrı işaretleri (en çok 20, en yeni açılışlardan başlanarak) APRS-IS bağlantısının süzgecine eklenir; istasyon kendi konum işaretini gönderince yeri ayrıntı sayfasına yazılır: Maidenhead karesi, 80 km içindeyse il, size uzaklık ve yön (ör. `FROM YM4SRC (Turkey): KM56iv near Antalya, 388 km SSW of you`).
  - İşaret gelene kadar satırda `waiting for its APRS beacon` yazar. Sabit bir aktarıcı ya da geçit işaretini 10–30 dakikada bir gönderir; yerler zamanla dolar. Sayfa açıkken yeni öğrenilen yer birkaç saniye içinde çizilir.
  - Yerler yalnızca APRS-IS bağlıyken öğrenilir. **OPENINGS sayfaları açıkken APRS-IS bağlantısı kendiliğinden kurulur** (çağrı işaretiniz girilmişse; konum bildirme açıksa her APRS bağlantısında olduğu gibi işaretiniz gönderilir). Arka planda da öğrenilsin isterseniz APRS SETTINGS > STAY CONNECTED açık olmalı. Sayfanın altında bağlantı durumu ve kaç istasyonun dinlendiği yazar.
  - Haritadaki alanın dışındaki bu istasyonların paketleri **yalnızca yer öğrenmek için** kullanılır: APRS haritasına, istasyon listesine, NETWORK listelerine, RF LINKS'e, VHF DX'e ve yaklaşma alarmına girmez. Mesajlar ve bültenler her zamanki gibi işlenir; arkadaş listenizdeki bir çağrı işareti bu yolla duyulursa arkadaş uyarısı yine çalışır.
  - Açılış listesi değişince süzgeç de değişir; bunun için yeniden bağlanma en çok 5 dakikada bir yapılır. Aynı liste yeniden gelirse bağlantıya dokunulmaz.
  - Öğrenilen yerler (en çok 32 istasyon) yalnızca bellekte tutulur; cihaz yeniden başlayınca boşalır ve istasyonlar işaret gönderdikçe yeniden dolar.
- Yeni veri kaynağı yok. APRS-IS'e giden giriş satırına `b/` (çağrı işareti listesi) süzgeci eklendi; istek sayısı ve sıklığı değişmedi.
- Simülasyon: 1458 denetim geçti (29'u yeni), iki koşu birebir aynı. ESP32-S3 derlemesi bu ortamda yapılamadı (GitHub'daki otomatik denetim derler). Kartta ve gerçek APRS-IS sunucusuyla henüz denenmedi.

## 5.36.0
- **VHF / UHF OPENINGS: sayfalı liste.** Liste şimdiye kadar yalnızca sayfaya sığan ilk üç açılışı gösteriyordu; cihazın sakladığı 12 kaydın gerisi görünmüyordu, sayfa çevirme de yoktu. Satırlar sıkıştırıldı: sayfa başına **beş açılış** ve yeni **PAGE** düğmesi (ör. `PAGE 1/3`).
  - Her satırda: ne zaman ve türü, size uzaklık ve yön; en uzun yol ve iki istasyonun ülkesi; yakınındaki il ve kare, kaç yol daha olduğu, aynı yolun kaç kez daha bildirildiği.
  - Alt düğmeler dört oldu: BACK, PAGE, ALERT, UPDATE.
  - Durum satırı artık kaç açılış olduğunu ve yalnızca kendi karenizin okunduğunu yazar (ör. `grid KM KN only - 11 openings`). Cihaz, APRS-Agent'ın dünya akışını değil, ev konumunuzun karesini (ve sınıra yakınsa komşusunu) okur; bu değişmedi.
- **Açılış ayrıntısı (yeni sayfa):** listede bir satıra dokununca açılır. Açılışın bütün yolları (en çok dört): gönderen > duyan igate, km; her istasyonun ülkesi ve yeri.
  - **İstasyonun yeri** yalnızca cihaz o istasyonu APRS'te duyduysa yazılır: Maidenhead karesi, 80 km içindeyse il, size uzaklık ve yön (ör. `FROM YM4SRC (Turkey): KM56iv near Antalya, 388 km SSW of you`). Duymadıysa `position not known to this device` yazar; yer tahmin edilmez. Akışta istasyon konumu yoktur, yalnızca çağrı işareti ve km vardır.
  - **PREV / NEXT** ile öteki açılışlara geçilir; **BACK** listeyi o açılışın sayfasında açar. Ayrıntı açıkken de liste 30 dakikada bir yenilenir; gösterilen açılış akıştan çıktıysa listeye dönülür.
  - Çağrı işareti olmayan adlara (ör. `VEGAS`) artık ülke yazılmaz.
- Yeni veri kaynağı ya da ek istek yok: aynı akış, aynı sıklık.
- **Kılavuz:** APRS MENU'deki NETWORK, FRIENDS ve PROXIMITY anlatımı 9. bölümde (HAM RADIO > PROPAGATION) duruyordu; 5. bölüme (APRS haritası) kendi başlıklarıyla taşındı. RF LINKS anlatımı PROPAGATION'da kaldı (o sayfa oradan da açılır), iki yer birbirine bağlantı verir.
- Kod: sayfalar `68_acilimlar.ino` dosyasına taşındı (yeni). Simülasyon: 1429 denetim geçti (31'i yeni), iki koşu birebir aynı. ESP32-S3 derlemesi bu ortamda yapılamadı. Kartta henüz denenmedi.

## 5.35.1
- **Düzeltme (PROPAGATION > ALL VIEW):** sayfa açıkken güneş verisi yenilenmeye başlayınca INDICES sayfası ALL VIEW'in üstüne çiziliyordu: başlık "PROPAGATION" oluyor, panellerin arasında yazı kırıntıları kalıyor, altta UPDATE ve BACK düğmeleri beliriyordu. Görünen BACK düğmesi çalışmıyordu, çünkü dokunma ALL VIEW'in ortadaki BACK alanını bekliyordu.
  - Hata 5.25.0'dan beri vardı; veri yokken ya da 30 dakikadan eskiyken ALL VIEW açılınca (sayfa döngüsünde de) ortaya çıkıyordu. Kartta fark edildi (2026-12-14).
  - Simülasyon bu hatayı kaçırmıştı: denetim BACK'in ortasına dokunuyor, ekrandaki görüntüye bakmıyordu. Artık düğmelerin çizildiği yer de denetleniyor.
- Simülasyon: 1398 denetim geçti (5'i yeni; yeni denetimler eski kodla 2 hata veriyor, düzeltmeyle geçiyor). ESP32-S3 derlemesi bu ortamda yapılamadı. Düzeltme kartta henüz denenmedi.

## 5.35.0
- **DX CLUSTER: defterinize göre yeni ülke ve yeni bant.** Spotun ülkesi cihazdaki defterde (LOGBOOK) hiç yoksa satır eflatun olur ve ülke adının önünde `NEW` yazar; ülke defterde var ama o bantta yoksa satır açık mavi olur ve `NEW BAND` yazar.
  - Yeni düğme **NEW:** yalnızca bu iki tür spotu gösterir; BANDS ve MODES süzgeçleriyle birlikte kullanılabilir. Kalıcı değildir, yeniden başlatınca kapalıdır.
  - Spot ayrıntısında ülke adı aynı renkte, altta açıklama: `NEW COUNTRY: no QSO with Brazil in your LOGBOOK`, `NEW BAND: Australia is in your LOGBOOK, but not on 17m` ya da o istasyonla defterde kaç görüşme olduğu.
  - Defter boşsa hiçbir spot işaretlenmez (hepsi yeni olurdu). Defter değişince (ekleme, silme, düzeltme) sayım kendiliğinden yenilenir.
  - Ülke, cihazdaki önek tablosundan bulunur; LOGBOOK > STATS'taki "countries" sayısıyla aynı kuraldır. DXCC listesinin tamamı değildir: tabloda ayrı satırı olmayan bölgeler bağlı oldukları ülkeyle sayılır, özel çağrı işaretlerinde yanılabilir. Onay (QSL / LoTW) durumu bilinmez; işaret yalnızca "defterde var / yok" demektir. İnternetten yeni bir şey istenmez.
- **WATCH listesinde yorum sözcüğü:** listeye çağrı işareti ve önekin yanında `?` ile başlayan sözcükler yazılabilir (ör. `TA,3Y0,?IOTA,?SES,?SPECIAL_EVENT`). Sözcük spotun yorumunda geçerse satır altın sarısı olur ve uyarı tonu çalar.
  - Büyük / küçük harf ayrılmaz; yalnızca ayrı duran sözcük sayılır (`?SES`, "SESSION" içindekine uymaz). Alt çizgi boşluk yerine geçer. Tek harfli sözcükler yok sayılır.
  - Yalnızca DX CLUSTER'da geçerlidir; POTA / SOTA listesi eskisi gibi yalnızca çağrı işaretine bakar.
- DX CLUSTER'da düğme sırası altı düğme oldu (BANDS, MODES, RBN, NEW, WATCH, HOST). RBN açıkken düğme artık `RBN ON` yazmaz, dolu renkte görünür.
- **Düzeltmeler:**
  - DX CLUSTER listesi boşken çıkması gereken yazı ("waiting for spots...", "no spots match the filter") hiç görünmüyordu: alttaki boş satırlar çizilirken siliniyordu.
  - WATCH uyarısının "aynı istasyonu 10 dakika içinde yeniden çalma" belleği, 16. kayıtta boş yer varken eski bir kaydı siliyordu.
  - Kılavuz: WATCH listesi web panelinden girilemez ve boşlukla ayrılamaz (yalnızca virgül); yanlış yazılmıştı.
- Bu adımda yapılmayanlar: "yakınımda duyulanlar" süzgeci (ülke koordinatı gerekir) ve AD1C `cty.dat` dosyası. country-files.com otomatik erişime kapalı olduğu için kullanım koşulları okunamadı; okunana kadar dosya projeye alınmaz.
- Kod: `69_dx_yeni_ulke.ino` (yeni); WATCH ve DX CLUSTER ana dosyada. Simülasyon: 1393 denetim geçti (45'i yeni), iki koşu birebir aynı. ESP32-S3 derlemesi bu ortamda yapılamadı (GitHub'daki otomatik denetim derler).
- **Kart denemesi (2026-12-14, proje sahibi):** 5.31.0–5.35.0 ile gelen özellikler (arkadaş uyarısı, hava durumu, yaklaşma alarmı, X-ışını, iyonosonda, DX CLUSTER ekleri) kartta denendi; "çalışıyor" olarak bildirildi. APRS RF DECODER gerçek telsiz sesiyle denenemedi. Hız, renklerin ayrılması ve yanlış ülke gösteren çağrı işaretleri için ayrıca bir gözlem bildirilmedi.

## 5.34.0
- **X-ışını patlaması (PROPAGATION > INDICES):** bant tablosunun altında GOES uydusunun ölçtüğü X-ışını sınıfı ve son patlama (ör. `X-RAY B4.6 04:49 UTC - last flare C9.7 19:53 UTC`).
  - **M5 ve üstünde** satır kırmızı olur: "HF fade-out likely, sunlit side" ve sizde gündüz mü gece mi olduğu; PROPAGATION'daki INDICES kutusu sarıya döner. M1–M4 için sarı, daha hafif bir not.
  - Uyarı yalnızca ölçüm son bir saatin içindeyse verilir. Veri öteki göstergelerle birlikte 30 dakikada bir yenilenir (NOAA SWPC'ye sayfa başına bir küçük dosya daha).
  - Sayfadaki veri 90 dakikadan eskiyse en alttaki "downloaded ... min ago" satırı sarı olur.
- **İyonosonda ve NVIS (PROPAGATION > IONOSONDE, dokuzuncu kutu):** yakındaki iyonosondaların ölçtüğü foF2 (kritik frekans) ve MUF (3000 km) değerlerinden yakın mesafe için bant önerisi.
  - Değerler 1500 km içindeki iyonosondaların uzaklığa göre ağırlıklı ortalamasıdır; 3 saatten eski ya da güvenilmez ölçümler kullanılmaz. Yakında taze ölçüm yoksa en yakın taze istasyon "rough guide only" notuyla gösterilir.
  - **NVIS:** 0–400 km için en uygun bant (ör. `NVIS: 60 m (ALSO 80 m)`). **Bant kutuları** 160 m–10 m: `NVIS` yakın mesafeye açık, `DX` yalnızca uzak mesafe, `--` MUF'un üstünde, `abs` gündüz emiliminde.
  - **LUF est.** güneş yüksekliği, SFI ve Kp'den kaba bir tahmindir, ölçüm değildir. Altta en yakın altı iyonosondanın listesi.
  - Veri yalnızca bu sayfa açıkken, 30 dakikada bir alınır.
  - **Veri kaynağı ve lisans:** ölçümler GIRO'ya aittir (CC BY-NC-SA 4.0: eğitim ve ticari olmayan kullanım, kaynak gösterme) ve prop.kc2g.com tarafından yayımlanır; kaynak sayfada yazar. Proje ticari olmadığı ve eğitim amaçlı geliştirildiği için sayfa açıktır (proje sahibinin kararı). Ticari bir kullanımda `KC2G_API_ALLOWED 0` ile derlenir; o zaman cihaz servise hiç bağlanmaz.
- Kod: X-ışını ana dosyada, iyonosonda `71_iyonosonda.ino` dosyasında. Simülasyon: 1348 denetim geçti (37'si yeni). ESP32-S3 derlemesi bu ortamda yapılamadı (GitHub'daki otomatik denetim derler). Kartta henüz denenmedi.

## 5.33.0
- **Yaklaşma alarmı (APRS MENU > NETWORK > PROXIMITY):** herhangi bir APRS istasyonu konumunuza ayarladığınız uzaklıktan daha yakına **girince** uyarı; listede olması gerekmez.
  - **RADIUS** 1 / 2 / 5 / 10 / 20 / 50 km, **REPEAT AFTER** 10 / 30 / 60 / 120 dakika, **MOVING ONLY** (yalnızca 5 km/h ve üstünde gidenler), **ALERT** OFF / SOUND / SILENT. **Varsayılan OFF.**
  - Bir önceki yeri dışarıda olup şimdi içeride olan istasyon uyarır. İlk kez içeride görülen istasyon yalnızca hareket ediyorsa uyarır: çevredeki sabit aktarıcılar ve ev istasyonları açılışta uyarı yağdırmaz.
  - Kendi çağrı işaretiniz (her SSID), nesneler ve öğeler sayılmaz. RF DECODER'ın çözdüğü paketler de sayılır.
  - Uyarı yeri: başlıklı sayfaların köşesi (`NEAR TA1ABC-9`), APRS haritasının durum satırı (uzaklık, yön, hız), sayfada son beş uyarı.
- Köşe etiketi artık arkadaş uyarısı, yaklaşan istasyon ve yıldırım uyarısını sırayla boş satırlara yazar.
- **APBK20 (BravoDIGI):** kodda APRS cihaz türü tablosu olmadığı ortaya çıktı; bu madde yapılacaklar listesinde "cihaz türü tanıma" olarak yeniden yazıldı.
- Kod `77_yakinlik.ino` dosyasında. Simülasyon: 1311 denetim geçti (28'i yeni). ESP32-S3 derlemesi bu ortamda yapılamadı (GitHub'daki otomatik denetim derler). Kartta henüz denenmedi.

## 5.32.0
- **Hava durumu (HAM RADIO > PROPAGATION > WEATHER):** ev konumunuz için Open-Meteo tahmini. Üstte şimdiki hava (sıcaklık, durum, hissedilen, nem, basınç, rüzgâr yönü ve hamlesi), ortada önümüzdeki 24 saat (3 saat arayla sıcaklık ve yağış olasılığı), altta dört gün (en düşük / en yüksek, yağış olasılığı, en kuvvetli rüzgâr). Rüzgâr, SETTINGS > UNITS'teki hız birimiyle (km/h ya da kt) yazar.
  - HOME ekranının alt satırında ve STATION CLOCK'ta haritanın altında kısa hava yazısı; saatteki yazıya dokununca hava sayfası açılır.
- **Yıldırım uyarısı:** tahminde şimdi ya da önümüzdeki bir saat içinde gök gürültülü fırtına (hava kodu 95, 96, 99) varsa uyarı: "anteni ayırın".
  - **STORM ALERT** düğmesi: SOUND (ses + ekranı uyandırır), SILENT (yalnızca ekranda), OFF. **Varsayılan OFF**; açmak için WEATHER sayfasındaki düğme. Ses düzeyi ve sessiz saatler SETTINGS > SOUND'daki gibidir.
  - Bir fırtına için bir kez uyarır; tahminde fırtına kalmayınca yeniden kurulur. Üç saatten eski tahmin uyarı vermez.
  - Uyarı yeri: başlıklı sayfaların sol üst köşesi (`STORM`), HOME'un en alt satırı, STATION CLOCK'taki hava satırı, PROPAGATION'daki WEATHER kutusu (sarı) ve WEATHER sayfasının üstündeki sarı şerit (kalan dakika, dolu varsa `STORM + HAIL`).
  - Bu bir tahmindir, yıldırım ölçümü değildir; Open-Meteo'nun saatlik model verisine dayanır.
- **İstek sıklığı:** tahmin yalnızca WEATHER, HOME ya da STATION CLOCK açıkken ya da uyarı açıkken istenir; 30 dakikada bir (veri tasarrufunda 90 dakika), hata olursa 10 dakika sonra.
- Kod `76_hava.ino` dosyasında. Simülasyon: 1283 denetim geçti (33'ü yeni). ESP32-S3 derlemesi bu ortamda yapılamadı (GitHub'daki otomatik denetim derler). Kartta henüz denenmedi.

## 5.31.0
- **Arkadaş uyarısı (APRS MENU > NETWORK > FRIENDS):** en çok 8 çağrı işareti yazarsınız; bunlardan biri APRS'te duyulunca (ilk kez ya da 30 dakikalık sessizlikten sonra) cihaz ses verir, ekranı uyandırır ve kimin, ne kadar uzakta, hangi yönde olduğunu gösterir.
  - `TA1ABC` her SSID'yi (TA1ABC-7, TA1ABC-9...) kapsar; `TA1ABC-9` yalnızca kendisini.
  - Uyarı yeri: başlıklı sayfaların sol üst köşesi (`FRIEND TA1ABC-7`), HOME'daki APRS kutusu (`FRIEND`), APRS haritasının durum satırı (uzaklık ve yön). Yazı, FRIENDS sayfası ya da o istasyonun sayfası açılınca veya 10 dakika sonra kalkar. Haritada listedeki istasyonların çevresinde mavi çift halka.
  - Liste sayfasında her satır: son duyulma, uzaklık ve yön, nereden duyulduğu (bir geçidin radyodan duyduğu, internet ya da bu cihazın RF DECODER'ı) ve hangi SSID ile. Satıra dokununca istasyon sayfası, `X` siler.
  - **ALERT:** SOUND (ses + ekranı uyandırır), SILENT (yalnızca ekranda), OFF. Ses düzeyi ve sessiz saatler SETTINGS > SOUND'daki gibidir.
  - APRS modu dışında çalışması için APRS SETTINGS > STAY CONNECTED açık olmalı. RF DECODER açıkken mikrofondan çözülen paketler de sayılır.
  - Liste web panelinde de düzenlenir ve yedeğe girer. Son duyulma bilgisi cihaz kapanınca silinir.
- **Depo adı HamDeck-ESP32 oldu** (`github.com/sserkantan/HamDeck-ESP32`). Röle listesi artık yeni adresten indirilir; istemci kimliğindeki bağlantı da yeni adrestir. Eski sürümler eski adresle indirmeye devam eder (GitHub yönlendirir).
- Kod `74_arkadas.ino` dosyasında. Simülasyon: 1250 denetim geçti (43'ü yeni). ESP32-S3 derlemesi bu ortamda yapılamadı (GitHub'daki otomatik denetim derler). Kartta henüz denenmedi.

## 5.30.0
- **Projenin adı artık HamDeck ESP32** (eski adı: EVBoard AirRadar). Cihaz uçak radarından çok daha fazlasını yaptığı için ad değişti. "HamDeck" tek başına başka amatör telsiz projelerinde kullanıldığından "ESP32" eki adın parçasıdır.
  - Değişenler: ana sayfanın altındaki ad, web panelinin başlığı, yedek ve ADIF dosya adları (`hamdeck-backup.json`, `hamdeck-log.adi`), ADIF `PROGRAMID`, veri servislerine giden istemci kimliği (User-Agent), APRS-IS'te görünen yazılım adı (`HamDeckESP32`), PSK Reporter ve MESH kimlik yazıları, BrandMeister'a bildirilen yazılım adı.
  - **Değişmeyenler:** ayarlarınız (iç ad alanı aynı kaldığı için hiçbir ayar silinmez), eski yedek dosyaları (yeni sürüm de geri yükler), deponun ve sketch klasörünün adı, röle listesinin indirildiği adres.
- İşlev değişikliği yok. Simülasyon: 1207 denetim geçti. Kartta henüz denenmedi.

## 5.29.1
- **BULLETINS artık bütün ülkenin bültenlerini gösterir.** 5.29.0'da yalnızca göndericisi harita alanınızda olan bültenler geliyordu (APRS-IS alan süzgeci `r/` konumsuz paketi ancak göndericinin bilinen konumu alandaysa geçiriyor; kartta Kırıkkale bülteni düştü, Düzce / Adana / Sakarya düşmedi). Artık sunucudan bültenler ayrıca istenir (`g/BLN*`). Bunlar dünyanın her yerinden gelir; cihaz yalnızca göndericisi haritanızdaki alanda olanları ya da çağrı işareti sizinkiyle aynı ülkeden olanları tutar.
- Uzaktan gelen bültenlerin yolundaki aktarıcılar DIGIPEATERS istatistiğine ve atlama dağılımına katılmaz.
- Simülasyon: 1207 denetim geçti. SUB2 kartta denendi (2026-12-11): liste doluyor.

## 5.29.0
APRS paketlerinden çıkarılan yeni bilgiler. Hepsi zaten bağlı olduğumuz APRS-IS akışından gelir; ek servis yok.
- **APRS MENU > NETWORK** (önceki RF LINKS kutusunun yerinde): altı kutulu sayfa. RF LINKS artık bunun ilk kutusu; PROPAGATION altındaki RF LINKS kutusu yerinde.
- **DIGIPEATERS:** aktarıcı ve geçitler; son saatte taşıdıkları paket, doğrudan duydukları istasyon sayısı, en uzun bağlantı, son duyulma. Bir saatten uzun susan `SILENT` olarak sarı görünür. Üstte paketlerin kaç aktarıcıdan geçtiğinin dağılımı. Satıra dokununca o istasyonun RF bağlantıları açılır.
- **MY PACKETS:** kendi çağrı işaretinizden (her SSID) **radyoyla** çıkan paketlerin izlediği yol (gönderen > aktarıcılar > geçit). Bu cihazın internetten gönderdikleri burada görünmez.
- **FREQUENCIES:** paketinde frekans bildiren röle ve istasyonlar (`145.675MHz T088 -060`, adı frekans olan nesneler, `QRV 433.500`), yakından uzağa: frekans, kayma, ton, uzaklık, yön. Satıra dokununca istasyon sayfası.
- **BULLETINS:** herkese gönderilen duyurular (BLN0-9, BLNA-Z), en yenisi üstte, son 16.
- **TELEMETRY:** telemetri gönderen istasyonlar; beş kanalın adı, değeri, birimi ve son 24 ölçümün çizgi grafiği. İstasyon kendi ad / birim / formül tanımını gönderdiyse değerler ölçeklenir (137 → 13.7 V).
- **İstasyon sayfasında yeni satırlar:** `PHG` (güç, anten yüksekliği, kazanç, yön ve beklenen menzil), `FREQUENCY`, `TELEMETRY` (dokununca telemetri sayfası).
- **RF LINKS listesinde `xPHG` sütunu:** iki ucun PHG menzili biliniyorsa bağlantının bu menzilin kaç katı olduğu (1.5 ve üstü sarı).
- **Haritada:** RF LINKS katmanı açıkken PHG kapsama dairesi; hareketli istasyonun hız ve yönünden şu anki tahmini yeri (beyaz çizgi ve halka; 30 saniye - 10 dakika arası eski konumlar için); çağrı işareti yazıları açıkken hava istasyonlarının sıcaklığı.
- Sınırlar: yol bilgisi yalnızca radyodan girip bir geçidin aktardığı paketlerde vardır. APRS-IS kopyaları kendisi ayıkladığı için "aynı paket kaç kez geldi" sayılamadı (bu madde yapılmadı). Konumsuz paketlerin (telemetri, bülten) gelmesi sunucunun süzgecine bağlıdır; gerçek akışta ne kadar geldiği kartta görülecek. PHG menzili düz arazi için kaba tahmindir. Basınç / sıcaklık verisinin tropo göstergesine katılması yapılmadı.
- Kod `73_aprs_ag.ino` dosyasında. Simülasyon: 1204 denetim geçti. SUB2 kartta denendi (2026-12-11).

## 5.28.1
- **APRS menüsünde RF LINKS kutusu:** APRS modundan da açılır; buradan açıldığında BACK haritaya döner.
- **APRS istasyon sayfasında röle bilgisi:** dokunulan istasyonun çağrı işareti (SSID'siz; `YM6KTK-3` → `YM6KTK`) röle listesinde kayıtlıysa, başlığın altında rölenin dinleme frekansı, kayması, CTCSS tonu ve (FM değilse) modu yazar. Aynı çağrı işaretiyle VHF ve UHF iki kayıt varsa ikisi de gösterilir; etkin olmayan kayıt soluk ve `?` ile.
- Simülasyon: 1171 denetim geçti. SUB2 kartta denendi (2026-12-11).

## 5.28.0
- **APRS RF bağlantıları** (HAM RADIO > PROPAGATION > RF LINKS): APRS-IS akışındaki paketlerin yolundan kimin kimi **doğrudan radyoyla** duyduğu çıkarılır. Son 60 dakikanın bağlantıları uzaktan yakına listelenir: gönderen, duyan, lokatör, yön, uzaklık (renkli), kaç dakika önce, paket sayısı. Renk uzaklıkla yeşilden sarıya, turuncuya ve kırmızıya gider; bölgenizdeki olağan ağ yeşil-sarı görünür, açılımda (tropo) çizgiler uzar.
  - Bir çağrı işaretine dokununca yalnızca o istasyonun duydukları ve onu duyanlar gösterilir (yön o istasyondan).
  - **ON MAP:** bağlantılar APRS haritasına renkli çizgi olarak çizilir. Katman `APRS SETTINGS > RF LINKS ON MAP` ile kapatılır.
  - Sayfa açıkken APRS-IS bağlantısı kurulur; görülen alan APRS haritasının çevresidir (haritayı uzaklaştırınca büyür). Ek bir servis kullanılmaz.
  - Yol okuma kuralı: `KAYNAK>HEDEF,AKT1*,qAR,GEÇİT` satırından KAYNAK→AKT1 ve AKT1→GEÇİT atlamaları alınır. Yeri bilinmeyen ya da adı yazmayan (WIDE1* gibi) aktarıcının atlaması atlanır, tahmin yapılmaz. İnternetten giren (TCPIP), üçüncü taraf paketleri, balon / uçak ve 1500 km'den uzun bağlantılar sayılmaz.
  - Sınır: HF geçitleri uzun bağlantı gibi görünebilir; adını yola yazmayan aktarıcılar yanıltabilir.
- PROPAGATION sayfasında yedinci kutu: RF LINKS (uzun bağlantı varsa sarı).
- Fikir vhf.dxview.org (NG0E) haritasından; oradan veri ya da kod alınmadı. Kod `72_rf_baglanti.ino` dosyasında.
- Simülasyon: 1163 denetim geçti. SUB2 kartta denendi (2026-12-10): liste doluyor, çizgiler haritaya geliyor.

## 5.27.0
- **Uydu haritası** (uydu sayfasında şu anki yer kutusuna ya da geçiş sayfasında gökyüzü çizimine dokunun): dünya haritasında uydunun yeri, **kapsama alanı** (sarı çizgi: uydunun o an ufkun üstünde göründüğü bölge), yaklaşık bir turluk yer izi ve seçili geçişin parçası. Geçiş sayfasından açılınca geçişin en yüksek anını gösterir; SHOW NOW / SHOW PEAK ile değişir. Şu anı gösterirken 15 saniyede bir yenilenir.
- **Karşı istasyon (DX LOC):** haritada bir lokatör girin; o geçişte iki istasyonun da uyduyu gördüğü **ortak süre** (BOTH ...), karşı istasyonun göreceği en büyük yükseklik ve listedeki **ilk ortak geçiş** (NEXT ...; dokununca o geçiş açılır) yazılır. İki yer bu uydu için fazla uzaksa TOO FAR. Hesap geometriktir: düz ufuk (0°), dağlar ve binalar sayılmaz. Lokatör saklanır; boş bırakıp OK derseniz silinir.
- **CTCSS:** geçiş sayfasında gönderme frekansının yanında ayrıca yazıyor (uydu sayfasında ve alt satırda zaten vardı). Özel (CUSTOM) uydulara web panelinden CTCSS tonu girilebilir.
- Geçiş sayfasındaki gökyüzü çiziminde, ufkun üstündeyse **Güneş'in yeri** (turuncu simge).
- Gökyüzü çizimine dokunmak artık haritayı açıyor (önceden uydu sayfasına dönüyordu; BACK aynı işi görür).
- Fikir Look4Sat ve Gpredict'in harita görünümünden; kod alınmadı. Kod `42_uydu_harita.ino` dosyasında; STATION CLOCK haritasının çizimi ortak işleve (`worldMapBase`) alındı.
- Doğrulama: kapsama çizgisi üzerindeki sekiz noktada uydu ufka 0,03° içinde; ortak sürenin iki ucu ve karşı istasyonun en yüksek anı doğrudan hesapla aynı; Güneş gün doğumunda doğuda, gün batımında batıda ufukta. Simülasyon: 1141 denetim geçti. SUB2 kartta denendi (2026-12-10).

## 5.26.0
- **İstasyon yüksekliği** (HOME > SETTINGS > LOCATION > ALTITUDE): konumun deniz seviyesinden yüksekliği artık bilinir ve uydu hesaplarında (geçiş listesi, bakış yönü ve yüksekliği, canlı izleme) kullanılır. Üç kaynak, kendiliğinden seçilir:
  - **GPS:** alıcı ayarlı konumun 300 m yakınındayken ölçtüğü yüksekliğin ortalaması (en az 30 saniye; tek ölçüm 10-20 m oynadığı için). Konum alınamaz olunca da son değer kalır.
  - **Arazi modeli (terrain):** konum elle girildiyse ya da GPS yoksa, Open-Meteo yükseklik servisinden (Copernicus DEM GLO-90) konum başına tek istekle. Zemin yüksekliğidir; bina ve direk içinde değildir.
  - **MANUAL:** ALTITUDE satırına dokunup kendi değerinizi yazabilirsiniz (ör. anten çatıdaysa). Elle girilen değere tekrar dokununca otomatiğe döner.
  - Konum 200 m'den fazla değişince yükseklik yeniden bulunur. Önceki sürümlerde yalnızca o an GPS konumu varsa GPS yüksekliği, yoksa 0 m kullanılıyordu.
  - Etkisi: uydu doğuş / batış saatlerinde birkaç saniye, alçak geçişlerde bakış açısında derecenin kesri. Röle görüş hattı (PATH) zaten iki ucun arazi yüksekliğini kendi profilinden alıyordu; o değişmedi.
- **Kod düzeni:** üç yeni modül. `40_uydu_ekran.ino` (uydu ekranları) ve `50_gps.ino` (GPS sayfası, gökyüzü haritası, NMEA) ana dosyadan değiştirilmeden taşındı; `48_konum.ino` LOCATION sayfası ve yükseklik. Ana dosya 21.400 satırdan 19.900 satıra indi.
- Simülasyon: 1112 denetim geçti. SUB2 kartta denendi (2026-12-10).

## 5.25.0
- **ALL VIEW** (PROPAGATION'ın ilk kutusu): bütün yayılım sayfalarının özeti tek ekranda, altı panel: güneş göstergeleri, HF bantlarının şimdiki (gündüz / gece) durumu, VHF DX ve tropo göstergesi, açılışlar, aurora, Ay. Panele dokununca o sayfa açılır. Otomatik döngünün PROP adımı artık bu sayfayı gösterir.
- **MOON / EME:** Ay evresi ve diski, aydınlanma, yaş, dolunaya / yeni aya kalan gün, uzaklık; konumdan yön ve yükseklik, sonraki doğuş ve batış; 144 ve 432 MHz EME yol kaybı. Çevrimdışı hesap, internet gerekmez.
  - Doğrulama: 8 Nisan 2024 tam güneş tutulmasının en büyük anında Ay, tutulma noktasında Güneş'in olduğu yerde (69,8°) ve yeni ay; 14 Mart ve 7 Eylül 2025 ay tutulmalarında dolunay (1° içinde); 5 Kasım 2025 yerberisi 356 902 km (gerçek 356 833); dolunay günü ay doğuşu gün batımından 19 dakika sonra. EME yol kaybı radar denklemiyle karşılaştırıldı (144 MHz'te 252,1 dB).
- **Gösterge açıklamaları:** INDICES sayfasında SFI, Kp, WIND, Bz ya da Bt'ye dokununca o göstergenin ne olduğu ve aralıkları; şimdiki değerin satırı sarı.
- PROPAGATION seçim sayfası altı kutu oldu: ALL VIEW, INDICES, OPENINGS, VHF DX, AURORA, MOON / EME.
- Kod `79_yayilim_ozet.ino` dosyasında. Simülasyon: 1090 denetim geçti. SUB2 kartta denendi (2026-12-10).

## 5.24.0
- **Kutulu menüler:** HOME, HAM RADIO ve HAM TOOLS'taki simgeli kutu düzeni üç menüye daha geldi.
  - **PROPAGATION** artık bir seçim sayfası: INDICES (eski gösterge sayfası), OPENINGS, VHF DX, AURORA. Kutuların altında o anki durum yazar; yakında açılış varsa OPENINGS sarı olur. Alt sayfaların BACK'i buraya döner. Gösterge sayfasında yalnızca UPDATE ve BACK kaldı.
  - **SETTINGS** dokuz kutu: WIFI, LOCATION, CALLSIGN, UNITS, TIME ZONE, SCREEN/LED, THEME/CYCLE, SOUND, SYS INFO; her kutunun altında şimdiki değer. Altta BACK ve RESET.
  - **Mod menüleri** (radar, APRS, DMR, uydu, MESH): HOME, SETTINGS ve moda özgü sayfalar kutu; BACK altta düğme.
- Değer gösteren ayar listeleri (APRS SETTINGS, SOUND vb.) satır düzeninde kaldı.
- Kod `78_kutu_menuler.ino` dosyasında. Simülasyon: 1062 denetim geçti. SUB2 kartta denendi (2026-12-10).

## 5.23.0
- **Renk temaları** (HOME > SETTINGS > SCREEN & LED > THEME & CYCLE): GREEN, AMBER, RED (NIGHT) ve AUTO NIGHT. RED'de yazılar, radar ve APRS haritası dahil bütün arayüz karanlıkta göz kamaştırmayan kırmızı tonlara döner; uyarı ve alarm renkleri ayırt edilir. AUTO NIGHT konumunuzda gün batımında RED'e, gün doğumunda GREEN'e geçer. SSTV resimleri kendi renginde kalır.
- **Otomatik sayfa döngüsü:** seçilen sayfalar (CLOCK, PROP, VHF DX, DXC, RADAR, APRS, SAT, MESH) arasında 15 / 30 / 60 saniyede bir geçiş. Dokunuş 2 dakika duraklatır; ayar, klavye gibi sayfalardan çekip almaz; DMR'da, uykuda ve SSTV gönderirken çalışmaz.
- SCREEN & LED sayfasında BACK sola alındı, yanına THEME & CYCLE düğmesi geldi.
- Teknik: arayüzdeki bütün renkler tek süzgeçten geçiyor (`uiRgb`, `TFT_WHITE` / `TFT_YELLOW` / `TFT_CYAN` tanımları); yeni kodda `lcd.color565` yerine `uiRgb` kullanılmalı. Kod `75_tema_dongu.ino` dosyasında.
- Simülasyon: 1049 denetim geçti (RED temada ayar sayfasında ve radarda yeşil, mavi ya da beyaz piksel kalmadığı piksel piksel denetlendi). SUB2 kartta denendi (2026-12-10).

## 5.22.0
- **APRS RF çözücü** (APRS haritası > MENU > RF DECODER): telsizin hoparlöründen gelen 1200 baud AFSK paket sesini mikrofondan dinleyip AX.25 çerçevelerini çözer; internet olmadan APRS paketlerini listeler, konum bildirenleri haritaya ve istasyon listesine ekler. Yalnızca dinler: bir şey göndermez, APRS-IS'e aktarmaz, mesajlara onay yollamaz.
  - Dört ayrı karşılaştırıcı aynı sesi farklı ton dengeleriyle çözer; hoparlör ve mikrofon yolunda zayıflayan tonla gelen paketler de okunur. Sağlama toplamı tutmayan paket gösterilmez.
  - Simülasyonda üretilen sesle sınandı: temiz, gürültülü, tonlardan biri 7-10 dB zayıf, gönderen saati %1,5 hızlı ya da yavaş, tek biti bozuk. Gerçek telsiz sesiyle kartta henüz denenmedi.
- Kod ayrı dosyada: `57_aprs_rf.ino`. APRS menüsü beş satır oldu.
- Simülasyon: 1018 denetim geçti.
- 2026-12-09: 5.22.0 SUB2 kartta denendi (eski kayıtlar, bölünen modüller, VHF DX, APRS RF çözücü, 5.20.1 düzeltmeleri); sorun görülmedi.

## 5.21.0
- **VHF DX** (HAM RADIO > PROPAGATION > VHF DX): 6 m ve 2 m'de Sporadik-E ve tropo takibi, üç ayrı işaretten.
  - Canlı sinyaller: PSK Reporter'ın MQTT akışından (mqtt.pskreporter.info), yalnızca bulunduğunuz lokatör karesi ve 8 komşusu. Bant başına QUIET / ACTIVE / OPEN, en uzun yol ve olası türü; son duyumlar listesi. İşletenlerin kurallarına uygun: süzülmüş tek bağlantı, program adı ve çağrı işaretiyle kimlik, koparsa artan aralıkla yeniden deneme, ekranda kaynak gösterimi.
  - Tropo göstergesi: Open-Meteo basınç seviyesi tahmininden kırılma indisi eğimi; şimdiki değer ve 72 saatlik çubuklar. Kaba bir göstergedir, tahmin haritası değildir.
  - APRS doğrudan duyum: aktarıcısız, 200 km'den uzak bir geçide düşen paketler.
  - ALERT ON: bant açılınca ses; açıkken arka planda bağlı kalır (DATA SAVER ağında yalnızca sayfada).
- PROPAGATION sayfasının altı beş düğme oldu: UPDATE, OPENINGS, VHF DX, AURORA, BACK.
- Kod modüllere ayrılmaya başladı (Arduino, sketch klasöründeki ek `.ino` dosyalarını kendiliğinden birleştirir): yeni `70_vhfdx.ino` ve ana dosyadan değiştirilmeden taşınan SSTV kodu `60_sstv.ino` (yaklaşık 1500 satır) web paneli / Web OTA kodu `80_web.ino` (yaklaşık 1270 satır) ve Mors / DTMF kodu `55_mors_dtmf.ino` (yaklaşık 760 satır). Karta yüklerken klasörün tamamı gerekir.
- `AGENTS.md` eklendi: yapay zekâ yardımcıları için dosya haritası, birleştirme kuralı, projenin değişmez kuralları, derleme ve sürüm adımları (`CLAUDE.md` ona yönlendirir).
- Hepburn tropo haritaları (yeniden yayımlamaya izin yok), Windy, DXMaps haritası ve iyonosonda verisi kullanım koşulları nedeniyle eklenmedi.
- Simülasyon: 1005 denetim geçti. Kartta ve gerçek sunucularla henüz denenmedi.

## 5.20.1
5.20.0 (başka bir yapay zekâ incelemesinin önerileriyle hazırlanan paket) bu sürümde denetlendi ve düzeltildi.
- **Arduino IDE'de derlenmiyordu:** 12 işlevde varsayılan bağımsız değişken tanımın içindeydi; IDE'nin kendiliğinden ürettiği prototiplerle "default argument given" hatası veriyordu (biri de henüz tanımlanmamış `SSTV_H`'yi kullanıyordu). Varsayılan değerler dosyanın başındaki bildirimlere taşındı.
- **Kayıt güvenliği:** yeni kayıt sırası (önce `.tmp`, sonra eskisini silip yeniden adlandırma) iki adım arasında elektrik kesilirse dosyayı kaybettiriyordu; bir sonraki kayıt da `.tmp`'yi silecekti. Artık açılışta ve her okuma / yazmada eksiksiz `.tmp` geri alınır. Okunamayan (sağlama toplamı tutmayan) defter `/qso.bad` olarak kenara alınır, üstüne yazılmaz; defter okunmadıysa kaydedilmez.
- **Mors çözücü:** 5.20.0'daki ayrı boşluk öğrenimi kelime aralarını yutuyordu ("CQCQ DE"), hız da 20 yerine 19 WPM okunuyordu. Kelime arası, harf arası öğrenilene ve Farnsworth açıkça belli olana (harf arası > 5 nokta) kadar eski kuralla aranır; nokta süresi yine işaret ve boşluklardan birlikte kestirilir.
- **Zaman dilimi:** `applyTimezone` dizgiyi kendi üstüne kopyalıyordu (tanımsız davranış); bilgisayarda saat dilimi boşalıyor, ayar yedeği geri yüklenemiyordu. Düzeltildi.
- **POTA:** "qrt 2-fer" gibi gerçekten bırakmış spotlar görünüyordu; QRT'den sonra saat ya da dakika gelmiyorsa spot gizlenir.
- **Kurallar gereği:** SOTA verisi SOTA izni gelene kadar kapalı (`SOTA (OFF)`, hiç bağlanılmaz). MESH kanal anahtarı (PSK) web panelinden ve yedekten çıkarıldı, yalnızca cihazda girilir; ekranda da anahtarın parçası gösterilmez. Hesap girilmemişse TA Mesh sunucusuna anonim bağlanılmaz (anonim bağlantı yalnızca kullanıcının seçtiği başka sunucuda).
- Simülasyon: 976 denetim geçti (5.20 yeniliklerine göre güncellendi, kayıt kurtarma, Farnsworth ve QRT denetimleri eklendi). 5.20.0 SUB2 kartta denendi; 5.20.1 düzeltmeleri de sonradan kartta denendi.

## 5.20.0
- **Kritik ve yüksek öncelikli düzeltmeler:**
  - **SSTV TX ses güvenliği:** geri sayım ve gönderim sırasında arka plan uyarılarının ES8311 DAC kazancını yükseltmesi engellendi; Çekirdek 0/1 durdurma el sıkışması ve bitişte ~120 ms I2S DMA sessizlik temizliği eklendi.
  - **Mikrofon ve DSP kararlılığı:** ES7210 `micStride` kalibrasyonunun 1 sn altı kullanımda yanlış kilitlenmesi giderildi; `audioTask()` RX tamponu 20 ms'ye (640 örnek) çıkarılarak eşzamanlı TX/RX sırasında %50 örnek kaybı önlendi; DTMF tuş sesi çalarken mikrofon kendi-kendini duyma susturması ve ekran girişlerinde temiz DSP durum sıfırlaması eklendi.
  - **Atomik depolama ve eşzamanlama:** `/qso.dat`, `/mesh.dat`, `/wx.dat`, `/sstv/i.dat` ve röle kayıtları geçici dosya + yeniden adlandırma (`.tmp` + `rename`) ve CRC32 başlığıyla atomik hale getirildi; tüm FFat erişimleri `FsLockGuard` ile, ortak indirme tamponu `tileBufMutex` ile, radar verisi `dataMutex` ile korundu. `qsoLoaded`/`sstvGalLoaded` erken kilitlenme hataları ve büyük FFat yazımlarında LCD kırpışması giderildi. `tlsCalloc()` DMA bellek kontrolü ve atomik sayaçlarla sertleştirildi.
  - **AMBE+2 ses çözücü (`src/ambe`):** `dmrAmbeDecodeAir()` artık `mbelib-neo`'nun yerleşik `ecc.c` Golay(23,12) C0+C1 hata düzeltmesini kullanarak tam hata bildirimi, çerçeve tekrarı, uyarlanabilir yumuşatma ve sessize alma özelliklerini çalıştırır. Kullanılmayan çift G4KLX `cgolay24128` tabloları (~40 KB flash) kaldırıldı, `AmbeParms` (~7,8 KB) PSRAM'e taşındı, `pffft` ve ses sentezi NULL güvenliğiyle sertleştirildi.
  - **Protokol ve arayüz düzeltmeleri:** MESH açılışta `meshNodeId()` başlatılır ve `meshClientMux` ile soket yarışları önlenir; APRS hızlı alıcı ön ekinde sondaki boşluk (ör. WTSAPP `@takmaad `) korunur; APRS, MESH ve DX Cluster liste kaymalarında seçili öğe indeksi korunur; APRS hava grafiği işaretsiz taşma, LOS `0/0` bölme ve Fresnel çizgi taşması, Openings ikinci kare düşürme ve XML varlık çözümleme, Clock ±180° gün doğumu/batımı ve çift çizim, Radar ölü-hesap taşması ve `dataDirty` takılması, DMR WebSocket parçalanmış çerçeve ve UDP kaynak doğrulama hataları giderildi.
- **Sistem, Web Paneli ve donanım:**
  - **Web OTA güncelleme:** Web panelinden `.bin` yazılım yükleme; güvenlik için cihazın `WEB SETUP` ekranında fiziksel **ARM OTA** onayı gerekir (120 sn sonra kendiliğinden kapanır). Web paneline `Host`/`Origin` CSRF koruması, 6 haneli PIN ve girdi doğrulama sertleştirmeleri eklendi.
  - **Yedekleme `schema: 2`:** yeni zaman dilimi, yerel ADS-B, özel uydular, APRS/MESH sunucu/port/TLS/PSK ve izleme listesi ayarlarını kapsar (şifreler hâlâ hariçtir).
  - **Zaman dilimi / yaz saati (`HOME > SETTINGS > TIMEZONE`):** hazır POSIX TZ seçenekleri ve özel TZ girişi (cihazda ve web panelinde).
  - **Sistem tanı (`HOME > SETTINGS > SYS INFO` ve `/api/diag`):** yazılım/donanım sürümü, çalışma süresi, sıfırlama nedeni, WiFi/RSSI/kopma, iç bellek/DMA, PSRAM, görev yığın payı, FFat doluluğu, GPS/NMEA ve alt sistem durumu (1 Hz canlı).
  - **Donanım:** SUB3 (800×480) için GT1151 (`0x14`) dokunmatik sürücüsü, 14 MHz piksel saati ve tam menü/mod gezintisi; otomatik PA susturma; GPS 1024 B tampon, NMEA sağlama toplamı doğrulaması ve GGA-only fix desteği.
- **HAM RADIO yenilikleri:**
  - **SSTV:** 10 modun tümünde gönderme (**Robot 72**, **PD 90**, **Scottie DX** eklendi), isteğe bağlı gönderim sonu **CW ID** kuyruğu, `CABLE` için izolatör/zayıflatıcı uyarısı; alıcıda elle **MODE** seçimi, **FORCE START** (VIS kaçırıldığında), **SL+ / SL-** eğiklik ayarı ve satır içi eğiklik ölçekleme.
  - **Mors:** çalıştırıcıda **Farnsworth** aralığı ve **Koch yöntemi (`L1..L40`)**; çözücüde 450–1650 Hz 9 bantlı canlı ton/SNR ayar çubuğu ve ayrı işaret/boşluk hız öğrenimi.
  - **POTA / SOTA ve izleme listesi (`WATCH`):** POTA sayfasına **SOTA** (Summits on the Air, `api2.sota.org.uk`) sekmesi, QRT kelime sınırı düzeltmesi; DX Cluster ve POTA/SOTA'da çağrı işareti/önek uyarı listesi (`WATCH`). DX Cluster 10,5 GHz'e kadar (23 cm / 13 cm / QO-100) ve tam RFC-854 Telnet IAC desteği.
  - **LOGBOOK ve ADIF 3.1.4:** anlık kayıt (`MODE` dahil), cihazda UTC tarih/saat düzenleme (`YYYYMMDD HHMM`), **FIND** arama, **DUPE** uyarısı, **STATS** özet ekranı; ADIF 3.1.4 `D-STAR`, `2190m`/`630m`/`33cm`/`9cm` bantları, kesilmemiş `STATION_CALLSIGN` ve POTA/SOTA `SIG`/`SIG_INFO` etiketleri.
  - **REPEATERS ve LOS:** `CROSS` mod süzgeci, 12 kayıtlı `MY LIST` dolu bildirimi, web panelinden özel bölge röle CSV yükleme (`/api/repeaters/up`), LOS sayfasında röle yüksekliği, serbest uzay yol kaybı (**FSPL dB**) ve tahmini alım düzeyi (**dBm**).
  - **PROPAGATION ve EMERGENCY:** 80m–10m Gece/Gündüz **HF Bant Koşul Matrisi**, Aurora Güney Yarımküre desteği ve `VHF -> SEEN` yükselme uyarısı; Emergency sayfasında standart ondalıklı CTCSS tonları ve yeni **IARU / INTL** sekmesi.
- **Diğer modlar:**
  - **MESH:** AES-128/256-CTR kanal PSK şifreleme/çözme (`NONE` / `AQ==` / özel Base64), isteğe bağlı TLS (`8883`), özel port, anonim sunucu desteği, Türkiye dışı bölgesel harita ve düğüm değişikliklerinin düzenli kaydı.
  - **APRS:** yapılandırılabilir APRS-IS sunucu/port, dokunmatik harita kaydırma (`^ v < >` ve `CENTER`), konumsuz `_` hava paketleri ve 24 saatlik/gece yarısı yağış (`p`/`P`), OSM HTTP 429/403 bekleme ve dostça `DATA SAVER` uyarısı.
  - **DMR:** 11-tap half-band FIR yükseltme (8 → 16 kHz) ve son konuşmayı tekrar çalan 12 saniyelik **REPLAY** tamponu.
  - **Uydular:** Güneş/Gölge (`SUN`/`ECL`) göstergesi, 2 özel NORAD `CATNR` yuvası, seçilebilir Doppler adımı (`5 / 2.5 / 1 kHz` ve RS-44/FO-29 için 100 Hz `LINEAR`), elle `REF TLE` yenileme ve NVS'te kalıcı geçiş uyarıları.
  - **Radar:** akışlı JSON ayrıştırma, yerel `dump1090`/`readsb` (`LOCAL ADS-B`) kaynağı, hızlı süzgeç (`ALL / MIL / EMG / LOW<10k / HI>10k`) ve METAR pist yan/karşı rüzgâr (`RWY`) göstergesi.
- **Veri, lisans ve derleme araçları:**
  - `Code/repeaters.csv` temizlendi (653 → 637 doğrulanmış kayıt; bozuk satır, karakter bozulmaları ve mükerrer kayıtlar giderildi) ve `scripts/validate_repeaters.py` doğrulama betiği eklendi.
  - Depo lisansı **GNU GPL v3.0 (`GPL-3.0-or-later`)** sürümüne yükseltildi (`LICENSE`).
  - Tekrarlanabilir derleme için `sketch.yaml` (Arduino CLI), `platformio.ini` (PlatformIO) ve GitHub Actions CI (`.github/workflows/build.yml`) eklendi.

## 5.19.1
- Kalan veri kaybı riski kapatıldı: dosya bölümü bağlanamadığında kod onu kendiliğinden biçimlendirebiliyordu (CLEAR MAP CACHE'te ve harita karosu ile röle listesi ilk açılırken "formatOnFail"). Artık yalnızca bölüm hiç kullanılmamışsa (baştaki 16 KB tamamen boş flaş) ilk açılışta biçimlendirilir. İçinde veri olabilecek bir bölüm asla kendiliğinden biçimlendirilmez: CLEAR MAP CACHE hiçbir şey silmez, satırda "STORAGE ERROR" görünür; biçimlendirme yalnızca FACTORY RESET'tedir.

## 5.19
- SSTV gönderme: HAM TOOLS > SSTV > SEND. Robot 36, Martin M1/M2, Scottie S1/S2, PD 120/180; VOX için başta kısa tonlar, VIS, resim. Çıkış SPEAKER ya da CABLE (çok düşük düzey), LEVEL 1-5, ID ON/OFF (çağrı işareti ve lokatör resmin altına), CQ CARD / TEST BARS / galeriden resim; 3 s geri sayım, STOP. Gönderilen sesin kendi alıcımızla çözümü simülatörde her modda denendi.
- SSTV galerisi: RECEIVE / GALLERY / SEND sekmeleri. Alınan resimler /sstv altında saklanır (12 alınan + 12 gönderilecek), küçük resimli ızgara, büyük görünüm, sil, gönderilme sayısı.
- Web paneli: SSTV PICTURES bölümü: liste ve küçük resimler, BMP indirme, silme, resim yükleme (tarayıcı 320x256'ya küçültür, 8 KB parçalar), gönderim isteği (cihazda START ile onaylanır).
- /sstv.bmp yerine galeri; LAST SSTV PICTURE en yeni alınan resmi verir.

## 5.18.1
- Veri kaybı düzeltmesi: CLEAR MAP CACHE bütün FFat bölümünü biçimlendiriyordu; görüşme defteri, mesajlar, hava geçmişi ve SSTV resmi de siliniyordu. Artık yalnızca /t altındaki harita karoları silinir (bölüm bağlanamıyorsa biçimlendirilir).
- Aynı risk kendiliğinden de vardı: harita karosu saklanırken yer, eski karolar silindikten sonra da yetmezse bölüm biçimlendiriliyordu. Artık o karo saklanmaz, hiçbir şey biçimlendirilmez.
- FACTORY RESET sayfası silinenlere defteri, mesajları, hava geçmişini ve SSTV resmini de yazıyor.

## 5.18
- HAM TOOLS > SSTV: mikrofondan SSTV alıcı. VIS koduyla Martin M1/M2, Scottie S1/S2/DX, Robot 36/72, PD 90/120/180. 1700 Hz karıştırma + 750 Hz süzgeç + faz farkı ile frekans; her satırda eşzaman izlenir (eğiklik düzeltme). Resim satır satır çizilir, biten resim /sstv.bmp; web panelinde LAST SSTV PICTURE.
- GPS saat günlüğü: saat hiç kurulmamışsa "saat kurulmamisti", kaymışsa "duzeltildi (fark N s)".

## 5.17
- APRS hava grafikleri saklanır: /wx.dat (son 24 saat, 8 istasyon). Zaman Unix dakikası; yalnızca saat kuruluyken nokta eklenir. Dosya ekran uykudayken ya da en geç iki saatte bir yazılır.
- PROPAGATION > AURORA: NOAA SWPC dakikalık Kp tahmini, aurora ovalinin kenarı (NOAA G ölçeği), jeomanyetik enleminiz, VHF aurora / görülebilir aurora; ALERT (OFF / VHF / SEEN), arka planda 15 dakikada bir.
- PROPAGATION alt düğmeleri dörde çıktı: UPDATE, OPENINGS, AURORA, BACK.

## 5.16.1
- GPS günlüğü seri portta kapatıldı: NMEA cümleleri, ham baytlar ve hız denemeleri yazılmaz. Yalnızca alıcının açılması, hızın bulunması, saatin ve konumun kurulması yazılır. Ayrıntılı günlük için koddaki GPS_SERIAL_LOG true yapılır.

## 5.16
- GPS: MY LOCATION FROM GPS (OFF / AUTO). AUTO'da konum ayarı GPS'i izler (500 m'den çok uzaklaşınca; flaşa yalnızca açıp kaparken yazılır). USE AS MY LOCATION bunun içine girdi.
- GPS saati: saat hiç kurulmamışsa ya da 2 saniyeden çok kaymışsa sistem saati geçerli RMC'den kurulur. UTC TIME satırında saati kuranın adı (GPS / NTP).
- GPS > SKY: gökyüzü haritası (GSV ve GSA): uyduların yeri, kullanılan / duyulan / duyulmayan, SNR çubukları, fix türü ve HDOP. GLONASS, Galileo, BeiDou yan yana tutulur.
- Defter: her görüşmeye o anki konum (GPS ya da konum ayarı) yazılır; ADIF'te MY_GRIDSQUARE, MY_LAT, MY_LON. Eski defter dosyası kendiliğinden yeni biçime çevrilir.

## 5.15.2
- GPS: okunan her cümleden sonra hız kilidi bırakılıyor, "9600 baud ile okunuyor" sürekli yeniden yazılıyordu (döngünün zaman damgası cümlenin saatinden eski kalınca işaretsiz çıkarma taşıyordu). Düzeltildi.

## 5.15.1
- GPS tanı: alıcı hız ararken her denemede gelen ilk 32 bayt seri porta yazılır (onaltılık ve metin), kablo ve hız sorunları görülebilsin.

## 5.15
- HAM RADIO > DX CLUSTER (boş kutu): telnet DX kümesinden canlı spotlar (varsayılan dxmaps.com:7300, HOST ile değişir), çağrı işaretiyle giriş, yalnızca okuma. RBN skimmer spotları kümeden isteğe bağlı (RBN ON). Bant ve mod süzgeci, satırda bant planı rengi ve ülke; ayrıntıda bant planı bölümü, spotu gönderen, LOG QSO. Bağlantı yalnızca sayfa açıkken.
- REPEATERS ayrıntısında PATH: röleye görüş hattı. 100 noktalık arazi profili (Open-Meteo, Copernicus DEM GLO-90), dünyanın eğriliği (k = 4/3), %60 Fresnel bölgesi; sonuç CLEAR / FRESNEL ZONE CUT / BLOCKED. Anten yükseklikleri seçilir ve saklanır.

## 5.14
- BAND PLAN'a IARU Bölge 1 bantları eklendi: 2200 m, 630 m, 160 m, 80 m, 60 m, 40 m, 30 m, 20 m, 17 m, 15 m, 12 m, 10 m (HF planı 2020) ve 6 m (VHF Handbook v10.03). CW, dar dijital, SSB ve işaret verici bölümleri ayrı renkte; ayrıntıda QRP merkezleri, FT8, dijital ses, SSTV ve acil durum merkezleri. Türkiye 2 m / 70 cm planı kanallarıyla aynen duruyor.
- Bant seçimi: üstte < bant adı >; bant adına dokununca 15 bandın düğmeleri açılır.

## 5.13.3
- Düzeltme: ekran dokunuşla uyanır uyanmaz yeniden kapanabiliyordu (uyandırmak için birkaç kez basmak gerekiyordu). Uyku sayacı, döngünün başında alınan zamandan sonra yazılan "son dokunuş" anında taşıyordu.

## 5.13.2
- AIRPORT WEATHER "DOWNLOAD FAILED (-1)": meydan listesi inmiş ama raporların isteği bağlantı kuramamıştı ve bütün liste atılıyordu. Artık bağlantı kurulamayan (-1) her indirme bir kez hemen yeniden denenir; raporlar yine gelmezse meydan listesi gösterilir, altta "METAR download failed" yazar ve 2 dakika sonra yeniden denenir.

## 5.13.1
- HAM RADIO > TOOLS kutu görünümünde (3x3, simgeli), HAM RADIO menüsü gibi.
- Meydan listesi indirilirken JSON belgesi PSRAM'de (iç bellek darken).

## 5.13
- DMR ekranı: üstte yalnızca dinlenen konuşma grubu (TG ve adı) ve o grupta konuşan; altta izlenen bütün grupların konuşmaları akar, dinlenen grubun satırları öne çıkar. Listede bir satıra dokununca o grup dinlenir (NVS "dlt"). Ses her zaman tek gruptan istenir; başka gruptan gelen konuşma çalınmaz. Sayfa için < > düğmeleri. Her sesli konuşmanın başlangıcı seri porta yazılır (kaynak, grup).

## 5.12.3
- Düzeltme: uzun DMR konuşmasında kart yeniden başlıyordu (task watchdog: çözme görevi çekirdek 0'ı bırakmadı). Görev her paketten sonra 1 ms bırakır; ses çözücü dosyaları -O2 ile derlenir (daha hızlı).

## 5.12.2
- 5.12.1'de DMR websocket'i hep PSRAM'deydi: ses geldi ama ekran atladı ve ses çözme paket başına 7 ms'den 45 ms'ye çıktı. Websocket yine iç bellekte; yalnızca iç bellek 50 kB'ın altındaysa PSRAM'e konur (seri porta yazılır). Ses çözücü açılırken yer yoksa APRS/MESH DMR modunda bekletilir (5.12.1'deki önlem).

## 5.12.1
- DMR: BrandMeister websocket'inin şifreleme tamponları (yaklaşık 20 kB) PSRAM'e alındı. 5.9.2'den beri iç bellekte duruyordu; DMR modunda APRS, MESH ve ses çözücüyle birlikte iç bellek 10 kB'a düşüyor, konuşmalar gelmiyordu. Ses çözücü açılırken iç bellek 45 kB'ın altındaysa APRS/MESH DMR modunda bekletilir.
- OPENINGS listesi okunur hale getirildi: olayın sana uzaklığı ve yönü (ör. 637 km SSE), yakınındaki il, her yolun yanında gönderen ve duyan istasyonun ülkesi.

## 5.12
- AIRPORT WEATHER artık çevredeki meydanların listesiyle açılır: konumun 400 km çevresinde METAR veren en yakın 20 meydan (aviationweather.gov istasyon bilgisi, günde bir), hepsinin güncel raporu tek istekle (10 dakikada bir); satırda rüzgâr, sıcaklık, uçuş kategorisi. Satıra dokununca ayrıntı; CODE ile elle ICAO kodu.

## 5.11
- Radar: 7500 / 7600 / 7700 (ya da "emergency" alanı dolu) yayınlayan uçak kırmızı çizilir, sol üstte kod ve çağrı adı; sesli uyarı ve hızlı kırmızı LED. Aynı uçak 30 dakikada bir; ayrıntı sayfası açılınca, uçak listeden çıkınca ya da 10 dakika sonra susar. Ayar: SOUND > EMERGENCY ALARM.
- HAM TOOLS > DTMF: 16 tuşlu ton takımı (hoparlör) ve mikrofonla DTMF çözücü.
- RADAR MENU > AIRPORT WEATHER: METAR / TAF (aviationweather.gov), çözülmüş satırlar ve uçuş kategorisi; sayfa açıkken 10 dakikada bir.

## 5.10
- HAM RADIO > PROPAGATION > **OPENINGS**: VHF/UHF yayılım açılışları (tropo, sporadik-E). Kaynak: TA3HX'in APRS-Agent servisi (izinle). Ev karesi ve gerekiyorsa komşu kare 30 dakikada bir okunur. ALERT (OFF / 300 / 1000 / ANY km): yakında yeni bir açılış bildirilince sesli uyarı; son üç saatte yakın açılış varsa PROPAGATION kutusunda "VHF OPENING NOW".
- Düzeltme: röle listesi indirildikten sonra ana döngü onu okuyana kadar ortak tampona başka indirme yazılmıyor (yoksa liste "beklenen biçimde değil" diye reddedilebiliyordu).

## 5.9.2
- Sayfa değişirken ekran atlaması: 5.9.1'deki kural, iç bellek parçalıyken (en büyük blok ~30 kB) TLS tamponlarını yine PSRAM'e koyuyordu. Artık tampon iç bellekte 6 kB pay bırakarak sığıyorsa oraya konur; PSRAM yalnızca sığmadığında kullanılır ve bu durum seri porta "TLS: ... PSRAM'e kondu" diye yazılır.
- DMR ses çözücüsü dinleme bitince (DMR modundan çıkış, ekran uykusu, LISTEN kapalı) kapanır: görev yığını (8 kB) ve FFT planı iç belleğe geri döner. Sonraki dinlemede yeniden kurulur.
- Röle listesi (Code/repeaters.csv): 6 Aralık 2026 tarihli amatortelsizcilik.com.tr / akrad.org.tr derlemesiyle güncellendi (9 yeni kayıt, 14 durum ve ton notu).

## 5.9.1
- Ekran (SUB2): piksel saati 16 MHz'ten 12 MHz'e indirildi (yaklaşık 60 Hz yerine 45 Hz). DMR sesi çözülürken ve TLS bağlantısı kurulurken görüntü bir satır kayıp titriyordu: panel görüntüyü PSRAM'den okuyor ve yol yoğunlaşınca yetişemiyordu.
- TLS belleği: önce iç bellek denenir; büyük tampon 16 kB pay bırakmadan sığmıyorsa PSRAM kullanılır (5.8.2'de her zaman PSRAM'di).

## 5.9
- HAM RADIO > **EMERGENCY**: afet ve acil sağlık telsiz frekansları (geniş alan kaplama link, tüm kurumların afet VHF frekansı, acil sağlık sistemi VHF kanalları ve tonları). Kaynak: T.C. Sağlık Bakanlığı. Dinleme amaçlı başvuru sayfası.

## 5.8.2
- HTTPS indirmeleri (POTA, harita, uydu verisi, DMR akışı): şifreleme (TLS) belleği PSRAM'den ayrılır. İç bellekte en büyük blok ~30 kB'a inince TLS el sıkışması kurulamıyor, POTA -1 hatası veriyordu.
- SOTA eklenmeyecek: SOTA API koşulları, yapay zekâyla yazılmış yazılımın önceden onay almadan bağlanmasına izin vermiyor.

## 5.8.1
- APRS ve MESH arka plan bağlantıları (STAY CONNECTED) DMR modunda da açık kalır; ekran kapanıp açılınca ya da moddan çıkınca yeniden bağlanılmaz. DMR modunda iç bellek azalırsa (boş < 28 kB ya da en büyük blok < 16 kB) bu moddan çıkana kadar bekletilir ve seri porta yazılır.

## 5.8
- **DMR sesi**: LISTEN artık BrandMeister'dan gelen AMBE+2 sesini cihazda çözüp hoparlörden çalar. Çözücü OpenDMR'dan (mbelib-neo, GPL-2.0) alındı: `EVBoard_AirRadar/src/ambe`. Çerçeveler havadaki (serpiştirilmiş) bit sırasıyla gelir; ayrı bir görevde çözülür. Konuşma sonunda çözme süreleri seri porta yazılır.
- Ham AMBE dökümü (5.7.2) kaldırıldı.
- Lisans: proje GPL v2.0'a geçti (çözücü GPL lisanslı).
- Kurulum: sketch klasöründeki `src/ambe` klasörü de kopyalanmalı; Arduino IDE onu kendiliğinden derler.

## 5.7.2
- DMR: LISTEN açıkken gelen ham AMBE ses paketleri seri porta yazılır (`AMBE` ile başlayan satırlar; konuşma başına ilk 250 paket). Ses çözücüyü geliştirmek için geçici bir tanı çıktısıdır.

## 5.7.1
- GPS: seri hız kendiliğinden bulunur (9600, 38400, 115200, 4800, 19200, 57600); çalışan hız hatırlanır ve RECEIVER satırında gösterilir.
- GPS: sayfa açıkken gelen NMEA cümleleri seri porta yazılır (modülü denetlemek için).

## 5.7
- HOME > **GPS**: karta doğrudan bağlanan GPS modülü (TX -> J5 bağlantısındaki IO19, 9600 baud NMEA). Durum, uydu sayısı, konum, lokatör, yükseklik, hız, GPS saati; USE AS MY LOCATION ile cihaz konumuna kopyalama. Alıcı ayarı başlangıçta kapalıdır.
- POTA: bağlantı hatasında (-1) indirme hemen bir kez daha, olmazsa 20 saniye sonra yeniden denenir; hata seri porta bellek durumuyla birlikte yazılır.
- POTA: FILTER düğmesi seçili süzgeci gösterir (FILTER ALL / NEAR / CW / SSB / DIGI).

## 5.6
- HAM RADIO > **POTA**: Parks on the Air spotları (pota.app). Frekans, mod, aktivatör, park, spotun yaşı, uzaklık; ALL / NEAR / CW / PHONE / DIGITAL süzgeci; spot sayfasında LOG IT ile deftere yazma. Yalnızca sayfa açıkken 3 dakikada bir indirilir.
- HAM RADIO menüsü 3 x 3 kutu oldu (yedi bölüm, iki boş kutu). HOME'daki boş kutu GPS için ayrıldı.
- SOTA eklenmedi: eski adres kapatılmış, yeni servisin kullanım koşulları okunmadan eklenmeyecek.

## 5.5
- APRS: hava istasyonu sayfasında **GRAPH**. Sıcaklık, basınç ve rüzgâr grafiği; 8 istasyon için 10 dakikada bir nokta, en çok 24 saat. APRS bağlıyken birikir, kapanınca silinir.
- LOGBOOK: görüşme sayfasında çağrı işaretinin ülkesi.

## 5.4.2
- Mors çözücü: mikrofon girişi iki kanalı sırayla veriyordu (saniyede 32000 örnek); ses yarı hızda ve yarı frekansta görünüyordu. Örnek hızı ölçülüyor, iki katıysa tek kanal alınıyor. Hız göstergesi ve ton aralığı artık doğru.
- Mors çözücü: sinyalden önceki tıkırtılar hızı yanlış öğretmiyor (çok daha güçlü bir işaret gelince öğrenilen hız atılır; 20 ms'den kısa işaretler sayılmaz; en düşük eşik yükseltildi).
- Ton aralığı 350 - 1750 Hz'e genişletildi.

## 5.4.1
- Mors çözücü: ton eşiğinde histerezis ve iki bölümlük ortalama (yankı ve düzey dalgalanması işaretleri bölmesin).
- Mors çözücü sayfası açıkken seri porta tanı satırları yazılır (düzey, eşik, nokta süresi, ton deseni).
- Kılavuz: APRS harita görseli.

## 5.4
- HAM RADIO > TOOLS > **MORSE** (eski MORSE TRAINER): çalıştırıcı, kodlayıcı ve çözücü tek sayfada.
- **DECODER: MICROPHONE**: kart üzerindeki mikrofonla (ES7210) Mors çözücü. 350 - 1150 Hz arası ton, 8 - 40 WPM; hızı kendisi öğrenir. Düzey çubuğu, kestirilen hız, mikrofon kazancı (18 / 24 / 30 / 36 dB), hoparlörden CQ TEST çalan deneme düğmesi.
- **ENCODER: PLAY A TEXT**: yazılan metni (60 karaktere kadar) hoparlörden Mors olarak çalar.
- Ses yolu artık çift yönlü kuruluyor (hoparlör + mikrofon, GPIO15 giriş).

## 5.3
- HAM RADIO > TOOLS > **PREFIX LOOKUP**: çağrı işaretinden ya da önekten ülke ve önek bloğu. Tablo ITU çağrı işareti dizilerinden ve amatörlerin ayrı saydığı bazı bölgelerden oluşur; çevrimdışı çalışır.
- HAM RADIO > TOOLS > **MORSE TRAINER**: rastgele harf, rakam, çağrı işareti ya da kısaltmaları hoparlörden Mors olarak çalar (10 - 25 WPM, 500 - 800 Hz); SHOW ile metin ve nokta-çizgi karşılığı görünür. Yazılan metin de çalınabilir.
- TOOLS menüsü yedi satıra çıktı.

## 5.2
- HAM RADIO > **LOGBOOK**: küçük görüşme (QSO) defteri, en çok 500 kayıt. NEW ile çağrı işareti yazılır; saat o an (UTC), frekans ve mod bir önceki kayıttan gelir. Kayıt sayfasında frekans, mod, verilen / alınan rapor ve not düzenlenir; DELETE iki dokunuşla siler.
- Web paneli: defterin tamamı ADIF dosyası olarak iner (`evboard-log.adi`); panelden görüşme eklenir, son görüşmeler görünür, defter boşaltılır.
- Web paneli: ses ayarları (SOUND sayfasındakilerin tümü) düzenlenir ve ayar yedeğine girer.
- README özellik listeleri 4.6 - 5.2 arasındaki eklemelerle güncellendi.

## 5.1
- HOME ve HAM RADIO menüleri satır yerine kutu düzeninde. HOME 3 x 3: yedi bölüm, CLOCK (istasyon saati; HAM RADIO menüsünden buraya taşındı) ve ileride eklenecek bir özellik için boş kutu; okunmamış mesaj sayısı / ON / SOS kutunun sağ üst köşesinde. HAM RADIO 3 x 2: beş kutu (simge, ad, kısa açıklama) ve bir boş kutu.
- HOME > SETTINGS > **SOUND**: VOLUME (1 - 6, MUTED), APRS MESSAGE ve MESH MESSAGE için ayrı ton (OFF / DOUBLE / SINGLE / TRIPLE), SATELLITE ALARM sesi, EMERGENCY ALARM (OFF / ON / ON + QUIET HRS), KEY CLICK, QUIET HOURS (OFF / 22-07 / 23-07 / 00-08).
- Sessiz saatlerde mesaj sesi ve dokunma sesi çalmaz; kurulu uydu uyarısı çalar; acil durum alarmı kendi ayarına göre çalar ya da yalnızca ekran ve LED ile uyarır.
- Uyarı seslerinin düzeyi DMR dinlemesinden ayrıldı.
- STAY CONNECTED artık iki seçenekli (OFF / IN ALL MODES); mesaj sesi SOUND sayfasından seçilir ve arka plan bağlantısına bağlı değildir. Eski "ALL MODES + SOUND" seçimi sesini korur.
- ROTATION satırı SCREEN & LED sayfasına, EMERGENCY ALARM satırı SOUND sayfasına taşındı.

## 5.0
- Web yönetim paneli: HOME > SETTINGS > WIFI > **WEB**. Sayfa açıkken cihaz `http://<adres>` üzerinden küçük bir panel sunar; ekrandaki 6 haneli PIN ile girilir.
- Panelden düzenlenenler: konum, çağrı işareti, APRS beacon metinleri, hızlı alıcılar ve hızlı metinler, DMR grupları, kendi röleleriniz, MESH sunucu / kullanıcı adı / kök konu / kanal.
- Yedek: ayarlar JSON dosyası olarak indirilir ve geri yüklenir.
- Güvenlik: panel yalnızca WEB SETUP sayfası açıkken çalışır; her açılışta yeni PIN, beş yanlış denemede kilit. Şifreler (WiFi, MQTT, DMR) panelde gösterilmez, değiştirilemez, yedeğe girmez. Bağlantı şifresiz HTTP'dir, kendi ağınız içindir.
- Hatalı tek bir alan bütün isteği reddeder; yarım kayıt olmaz.

## 4.9
- Uydular: geçiş sayfasına DOPPLER düğmesi. 5 kHz adımlı dinleme / gönderme tablosu (hangi saatte hangi frekans), geçiş sırasında geçerli satır işaretlenir; üstte uydunun o anki yönü ve yüksekliği büyük yazılır.
- APRS: acil durum alarmı. Mic-E "Emergency" durumlu bir konum paketi gelince ekran açılır, LED kırmızı yanıp söner, hoparlörden uyarı çalar; ana menüde ve sayfa köşesinde SOS görünür. SETTINGS > SCREEN & LED > EMERGENCY ALARM ile kapatılır.
- HAM RADIO > TOOLS: GRID & BEARING (lokatora mesafe ve yön, kısa ve uzun yol), ANTENNA & RF CALCULATOR (anten boyları, W-dBm, SWR-geri dönüş kaybı), PHONETIC ALPHABET, Q CODES, RST REPORT. Hepsi çevrimdışı.

## 4.8
- WiFi: en çok üç ağ şifreleriyle saklanır. Açılışta ve bağlantı kopunca çevre taranır, menzildeki kayıtlı ağa kendiliğinden bağlanılır (önce FIRST işaretli, yoksa sinyali en güçlü olan). Dördüncü ağ eklenince en uzun süredir kullanılmayan silinir. Önceki sürümdeki ağ korunur.
- HOME > SETTINGS > WIFI artık kayıtlı ağlar sayfasını açar: bağlantı bilgisi (sinyal, kanal, IP, MAC, kopma sayısı), kayıtlı ağlar, ADD, RECONNECT.
- Ağ seçenekleri: CONNECT NOW, PRIORITY (FIRST), DATA SAVER (harita karosu indirmez, DMR durur, radar üç kat seyrek yenilenir), LOCATION HERE (ağa bağlanınca o konum seçilir), PASSWORD, FORGET NETWORK.
- Gizli ağ: tarama listesinin son satırı HIDDEN NETWORK ile ad elle yazılır.
- Kayıtlı ağ varken açılışta bağlantı kurulamazsa kurulum ekranı açılmaz; cihaz açılış ekranına geçer ve aramayı sürdürür.

## 4.7.1
- APRS: numarasında harf-rakam dışı bayt bulunan alındı / ret paketleri ("rej" + numara) artık mesaj listesinde "rej?" olarak görünmüyor; denetim paketi olarak işleniyor.

## 4.7
- HOME > SETTINGS > **SCREEN & LED** (TOUCH TEST satırının yerine; test bu sayfaya taşındı).
- SCREEN OFF AFTER: NEVER / 1 / 5 / 15 / 30 dk. Süre dolunca ekran siyaha alınır, çizim durur; radar ve DMR veri çekmez, APRS ve MESH bağlantıları sürer. Dokunmak ya da BOOT ekranı aynı sayfada açar; uydu uyarısı da açar. Bu kartta arka ışık yazılımla kapatılamaz.
- Kart üzerindeki RGB LED (GPIO4): 5 saniyede bir kısa yeşil yanış (WiFi yoksa kırmızı); okunmamış mesaj varken sarı (APRS) / mavi (MESH) yanıp sönme. Ekran açıkken de çalışır. STATUS LED, MESSAGE LED ve LED BRIGHTNESS ayarları.
- Ekran kapalıyken DMR modunda da arka plan bağlantıları (STAY CONNECTED) çalışır; MESH kaydı ekran kapalıyken beklemeden yapılır.

## 4.6.1
- MESH: ağın "lisanslı" kipine karar vermek için artık en az 10 düğüm bilgisi ve 2'ye 1 çoğunluk gerekiyor (önceki sürüm 3 örnekle değiştiriyordu); ad en çok yarım saatte bir yeniden duyurulur.
- Seri günlükte tekrar eden paket satırının yazısı düzeltildi.

## 4.6
- MESH: doğrudan mesajlarda alındı onayı. REPLY (DIRECT) ile gönderilen mesaj alıcıdan onay ister; listede ve mesaj sayfasında durumu yazar: waiting / DELIVERED / NO ACK / FAILED.
- Kanal mesajlarında onay yoktur (Meshtastic ağı MQTT'den gelen paketi MQTT'ye geri bildirmez); mesaj sayfasında bu belirtilir.
- Saklanan mesaj dosyasının biçimi değişti: 4.5 ile saklanan MESH mesajları bir kez silinir.

## 4.5
- MESH mesajları ve düğüm listesi artık kalıcı: cihaz kapanıp açılınca geri gelir (FFat'ta `/mesh.dat`; son 40 mesaj, 80 düğüm). Kayıt sayfa değişirken, en sık dakikada bir yapılır; sayfa hiç değişmezse 10 dakikada bir.
- MESH MENU > PACKET LOG: son 60 paketin günlüğü (kimden, kime, tür, geçitteki sinyal).
- STAY CONNECTED üç seçenekli oldu: OFF / IN ALL MODES / ALL MODES + SOUND. Sonuncusunda yeni mesajda iki kısa ses çalar (hoparlör gerekir).
- Uydu geçiş listesinde yeni mesaj göstergesi (alt satırda).

## 4.4
- Arka plan bağlantısı: APRS SETTINGS ve MESH SETTINGS altında **STAY CONNECTED** (varsayılan OFF). Açıkken bağlantı başka modlarda da sürer; mesajlar kaçmaz, APRS beacon ve MESH konum yayını devam eder.
- DMR modunda iki arka plan bağlantısı da bekler, moddan çıkınca yeniden bağlanır.
- Yeni mesaj göstergesi: ana menüde ilgili satırda "n NEW" (bağlıyken "ON"), başlıklı sayfalarda sol üstte, radar ekranında sol üstte, APRS ve MESH durum satırlarında.

## 4.3.1
- MESH: emojiler artık "????" olarak görünmüyor. Sık kullanılanlar kısa karşılıkla ((wave), (+1), :) ...), diğerleri `*` ile gösterilir. Mesajlarda ve düğüm adlarında geçerli.

## 4.3
Meshtastic'in resmi protobuf tanımları ve cihaz yazılımının MQTT koduyla karşılaştırma sonrası:
- Düğüm bilgisi artık ağın "lisanslı" kipine uyar (is_licensed). Cihaz yazılımı, bu değeri kendisininkinden farklı olan düğüm bilgisini yok sayar; ad bu yüzden görünmüyor olabilir.
- Doğrudan bize yazılan mesajlara alındı onayı (ROUTING ack), ad ve konum sorularına yanıt gönderilir.
- Konum paylaşımı açıkken gerçek cihazlar gibi harita raporu da yayınlanır (`<kök>/2/map/`, en çok 15 bit duyarlık).
- Gönderilen bütün paket türleri resmi tanımlarla çözülerek doğrulandı.

## 4.2
- MESH: konum paylaşımı. MENU > MESH SETTINGS > SHARE POSITION: OFF (varsayılan) / APPROX. 3 km / EXACT.
- Açıkken MESH modunda bağlandıktan 30 sn sonra, ardından 15 dakikada bir LOCATION ayarındaki konum yayınlanır.
- APPROX. seçeneğinde konum yaklaşık 3 km'lik ızgaraya yuvarlanır (precision 13 bit); gerçek koordinat gönderilmez.

## 4.1
- MESH: düğümler Türkiye çizgi haritasında (MAP); dokununca yakınlaşır, düğüme dokununca ayrıntısı açılır.
- MESH: mesaj gönderme. WRITE TO CHANNEL kanala yazar; mesaj sayfasındaki REPLY (DIRECT) yalnızca o düğüme yazar. Cihaz ağda çağrı işaretinizle sanal bir düğüm olarak görünür.
- MESH ayarlarına kanal adı eklendi; boş sayfada açıklama.

## 4.0
- Beşinci mod: MESH. Meshtastic ağını MQTT üzerinden izler (varsayılan sunucu: TA Mesh, mqtt.tamesh.org): kanal mesajları, düğüm listesi, düğüm ayrıntısı (konum, uzaklık, pil, sıcaklık, sinyal). Yalnızca dinler.
- MESH ayarları: sunucu, kullanıcı adı, şifre, kök konu.
- HOME yedi satır oldu.

## 3.8.1
- Uzun süren bellek işlemlerinde (harita belleğinde yer açma, haritaları temizleme, röle listesini saklama) ekran boş kalmak yerine açıklama gösteriyor.
- Harita karosu saklanırken yer açma uzun sürerse cihaz artık beklemeyi erken bırakmıyor.

## 3.8
- Harita belleği dolunca artık hepsi silinmiyor: önce ne kendi konumunuzun ne de o an bakılan haritanın çevresinde olan karolar silinir, yeterince yer açılınca durur. Röle listesi korunur.

## 3.7
- Uydu geçiş hesabı hızlandı: uydu ufkun çok altındayken daha büyük adımlarla aranıyor (ISS için hesap sayısı 2609'dan 1466'ya indi).
- Röle ayrıntısında ON MAP: APRS haritası o röleyi ortalayarak açılır.

## 3.6.1
- Arduino IDE'de derleme hatası giderildi (`showScreen` bildirimi).

## 3.6
- APRS mesajları cihaz kapansa da saklanıyor (son 35 mesaj, gerçek tarih ve saatle).
- Mesaj sayfası: mesaja dokununca metnin tamamı büyük yazıyla; REPLY, DELETE.
- Hızlı alıcılar ve hızlı metinler: NEW ile önce alıcı, sonra metin listeden seçilir ya da klavyeyle yazılır. Alıcıya ön ek tanımlanabilir (WhatsApp geçidi WTSAPP için `@takmaad `).
- APRS ayarları: CLEAR MESSAGES ve CLEAR MAP CACHE (harita belleğinin doluluğuyla); ikisi de ikinci dokunuşla onaylanır.

## 3.5
- DMR: konuşanın ülkesi (DMR numarasının ülke kodundan, internetsiz); listede iki harfli ülke kodu.
- DMR konuşma listesi sayfalı: son 35 konuşma, listenin alt yarısına dokununca eskiler, üst yarısına dokununca yeniler.

## 3.4.1
- Röle haritasında yakınlaştırma: haritaya dokununca o bölge üç kat büyür ve il adları yazılır; il oradan seçilir. Kenara dokunmak haritayı kaydırır, ZOOM OUT bütün haritaya döner.

## 3.4
- HAM RADIO > PROPAGATION: güneş akısı, Kp (son üç gün grafiğiyle), güneş rüzgârı hızı ve Bz/Bt; NOAA SWPC verisi, 30 dakikada bir yenilenir.
- REPEATERS > ADD: kendi rölenizi elle ekleme (ad, dinleme frekansı, ton) ve silme; liste güncellense de kalır.

## 3.3
- HAM RADIO > REPEATERS: Türkiye röle listesi, konuma en yakından başlayarak; bant ve mod süzgeçleri, ayrıntı sayfası.
- Türkiye il haritası: röleler nokta olarak; ile dokununca o ilin röleleri.
- Liste depodaki `Code/repeaters.csv` dosyasından indirilir, cihazda saklanır, haftada bir ya da UPDATE ile yenilenir.

## 3.2
- HOME'da yeni satır: HAM RADIO.
- STATION CLOCK: UTC ve yerel saat, locator, gün doğumu ve batımı, gece-gündüz dünya haritası.
- BEACONS: NCDXF/IARU işaret istasyonlarından o an hangisinin hangi bantta yayında olduğu, uzaklık ve yön.
- BAND PLAN: Türkiye VHF (144-146) ve UHF (430-440) bant planı; bölümler, kanallar, çağrı frekansları (kaynak: TA3UFS).
- Uydu geçiş listesi saatte bir yerine altı saatte bir yeniden hesaplanıyor (kartta hesap yaklaşık 25 saniye sürüyor).

## 3.1.1
- Uydu modunda cihazın yeniden başlaması giderildi: geçiş hesabı arka planda işlemciyi bırakmadan çalıştığı için bekçi zamanlayıcı devreye giriyordu.
- Yörünge verisi indirilir indirilmez saklanıyor; geçişler ayrı adımda hesaplanıyor.
- Cihaz art arda yeniden başlasa bile CelesTrak'a 30 dakikada birden sık istek gitmiyor.

## 3.1
- Uydular yeniden tasarlandı: sekiz amatör uydunun (ISS, SO-50, AO-91, PO-101, AO-123, CAS-3H, RS-44, FO-29) 48 saatlik geçişleri zamana göre tek, sayfalı listede.
- Uydu sayfası: frekanslar, ton, şu anki yön ve o uydunun sıradaki geçişleri.
- Geçiş sayfası: gökyüzündeki yol, doğuş / en yüksek / batış saatleri ve yönleri, Doppler'e göre ayarlanacak frekanslar, zaman çubuğu.
- Geçiş için sesli uyarı (ALARM); cihaz kapanınca silinir.
- Uydu ayarları: gösterilecek en alçak geçiş, uyarı süresi, izlenecek uydular.
- Yörünge verisi CelesTrak'ın amatör grubundan tek istekte alınıyor.

## 3.0
- Açılışta HOME ekranı: dört mod ve SETTINGS, satırlarda simgeler. Modlar arası geçiş HOME üzerinden.
- Ortak ayarlar HOME > SETTINGS altında toplandı: WiFi, konum, çağrı işareti, birimler, ekran yönü, dokunmatik testi.
- Her modun menüsünde yalnızca HOME'a dönüş ve o modun ayarları var.
- Fabrika ayarlarına dönüş (FACTORY RESET).
- Cihaz artık son modu hatırlamıyor; her açılışta HOME gelir.

## 2.13
- Dördüncü mod: uydular. ISS'in konumunuzdan görülen sıradaki geçişleri, geri sayım ve geçiş sırasında anlık yön.
- Yörünge verisi CelesTrak'tan alınıp cihazda saklanıyor; hesap (SGP4) cihazda yapılıyor.
- Mod sayfasında dört seçenek.

## 2.12
- DMR sesli dinleme: hangi grupların istendiği ekranda yazıyor.
- Grup istekleri sunucunun ayar onayından sonra gönderiliyor; onaylanmayan istek yeniden deneniyor.
- Sunucudan gelen paketler seri monitöre yazılıyor (tanılama).

## 2.11
- Sesli dinleme BrandMeister'ın Open Terminal protokolüne taşındı: DMR numarası ve hotspot şifresiyle giriş (GROUPS > ACCOUNT).
- Hoseline ses bağlantısı kaldırıldı (sunucu reddediyordu).
- Ses AMBE kodlu gelirse cihaz çözemediğini ekranda bildiriyor.

## 2.10
- Ses sunucusu reddederse cihaz yeniden denemiyor; dinleme kendiliğinden kapanıyor.

## 2.9
- LISTEN düğmesi ve ses düzeyi düğmeleri (Hoseline ses akışı; 2.11'de kaldırıldı).
- Ses çalma kuyruğu ve ayrı çalma görevi.

## 2.8
- Kartın ses yolu kuruldu (ES8311 kodek, I2S, hoparlör yükselteci) ve deneme sesi eklendi.

## 2.7
- DMR izleme: bağlandıktan sonra akışa katılma isteği gönderiliyor (kayıtlar bu olmadan gelmiyordu).

## 2.6
- Üçüncü mod: BrandMeister DMR izleme (kim, hangi grupta konuşuyor).
- MENU > CHANGE MODE sayfası.
- DMR ayarları: Türkiye grupları ve beş grup numarası.

## 2.5
- APRS istasyon listesi sayfası (en yakın ya da en son duyulan sırasıyla).
- Haritada LIST ve mesaj (zarf) düğmeleri; yeni mesajda zarf sarıya dönüyor.

## 2.4
- Mesajlaşma: durum yazıları netleşti, yanıt-alındı biçimi destekleniyor, mesaj numaraları iki basamaklı.
- Kendi çağrı işaretine mesaj engellendi.
- Sunucudan bize yazılan mesajlar açıkça isteniyor.

## 2.3
- APRS mesajlaşma: gönderme, alma, alındı onayı, yeniden deneme.
- Kendi istasyonumuz gönderimden sonra haritada görünüyor.

## 2.2
- APRS konum bildirme (beacon) ve durum yazısı; varsayılan kapalı, konum 1–2 km belirsizlikle.

## 2.1
- APRS-IS giriş kodu çağrı işaretinden hesaplanıyor.
- Ayarlar sayfası moda göre değişiyor; çağrı işareti kendi satırında.

## 2.0
- APRS-IS bağlantısı: istasyonlar haritada, dokununca ayrıntı.
- Harita yüklenirken ekran bozulması giderildi.

## 1.9
- APRS modu için OpenStreetMap haritası; karolar cihazda saklanıyor.
- Radar ile APRS arasında mod geçişi.

## 1.8
- İki ADS-B ağı her turda sorulup birleştiriliyor.
- Veriden düşen uçak 90 saniye tahmini konumla sürdürülüyor.
- Güzergâh, uçağın konumu ve yönüyle bağdaşmıyorsa gösterilmiyor.
- Havayolu adı çağrı adının ön ekinden; uçak tipi veritabanından tamamlanıyor.

## 1.7
- Etiketler daha uzun süre görünüyor.
- Güzergâhta şehir adı düzeltmesi.
- Büyük diziler PSRAM'e taşındı (dahili bellek açıldı).

## 1.6
- Radarda dokunarak uçak seçme ve izleme.
- Güzergâh ve havayolu bilgisi.
- İzler ve güncellemeler arasında akıcı hareket.
- Etiket süresi ayarı.

## 1.5
- Uçak listesi ve ayrıntı sayfası.

## 1.4
- Ayarlar sayfası: konum, menzil, birimler, ekran yönü.

## 1.3
- Dokunmatik ekran ve ekrandan WiFi kurulumu.

## 1.0 – 1.2
- İlk radar ekranı.
- Veri kaynağı adsb.fi ve adsb.lol olarak değişti.
- Titreme giderildi: 16 renkli tuval ve yalnızca değişen bölgelerin çizilmesi.
