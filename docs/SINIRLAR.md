# Güvenlik, bilinen sınırlar ve sınama

[← Ana sayfa](../README.md) · [Kullanım kılavuzu](KULLANIM.md) · [English](LIMITS.md)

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
- **DMR sesi yazılımla çözülür.** LISTEN, BrandMeister'dan gelen AMBE+2 sesini cihazda açık kaynaklı bir çözücüyle (OpenDMR / `mbelib-neo`, Golay C0+C1 hata gizleme + 11-tap FIR yükseltme) çalar; ses telsize göre biraz daha metaliktir. Cihaz DMR'da yalnızca dinler; konuşmak için ek donanım gerekir ([Yapılması planlananlar](YAPILACAKLAR.md)).
- **APRS istasyon listesi cihaz kapanınca silinir.** APRS mesajları (son 35) ve kurulan uydu uyarıları (en çok 6) NVS'te; MESH mesajları (son 40) ve düğümleri (80), görüşme defteri (500 QSO), hava istasyonu grafikleri (son 24 saat) ve 24 resimli SSTV galerisi FFat bölümünde atomik (`.tmp` + `rename`) olarak saklanır.
- **Cihaz bir uydunun o an açık olup olmadığını bilmez;** yalnızca gökyüzündeki yerini ve güneş/gölge durumunu hesaplar. Bazı uydular programla ya da yalnızca güneş ışığında çalışır.
- **Yerleşik uydu listesi sekiz uydudur** (frekansları koda yazılıdır); ayrıca 2 özel NORAD `CATNR` yuvası eklenebilir.
- **Mesaj metni** en çok 64 karakter ve yalnızca ASCII'dir.
- **DMR modu sürekli veri çeker** (yaklaşık saatte 25 MB).
- **SSTV gönderirken kart PTT'ye basamaz:** telsizin VOX'u ya da elle PTT gerekir. Kart D sınıfı BTL hoparlör yükselteci kullandığından `CABLE` bağlantısında ses izolasyon trafosu ve zayıflatıcı kullanın.
- **Harita belleği, görüşme defteri, MESH kayıtları, hava geçmişi ve 24 resimli SSTV galerisi FFat bölümünü paylaşır** (APRS mesajları NVS'tedir). CLEAR MAP CACHE 5.18.1'den beri yalnızca harita karolarını siler; bölüm açılamazsa hiçbir şey silinmez (5.19.1). Bölümü yalnızca FACTORY RESET biçimlendirir. Önemli kayıtları web panelinden yedekleyin.

## Nasıl sınandı

Kod, donanımı ve ağ servislerini taklit eden bir bilgisayar simülasyonunda çalıştırıldı: 5.82.0'da 2991 denetimin tamamı geçti (dokunmatik akışlar, kayıt dosyaları ve elektrik kesintisinden kurtarma, CW / DTMF / SSTV çözücüleri, AMBE+2 çözücünün bilgisayardaki referans çözümle karşılaştırılması, web paneli). 5.30.0'a kadar ESP32-S3 araç zinciriyle (kart paketi 4.0.0, Arduino IDE'nin otomatik prototip kuralıyla) yerelde de hatasız derlendi; 5.31.0'dan bu yana derlemeyi yalnızca GitHub Actions yapar. 5.31 arkadaş uyarısı, 5.32 hava durumu, 5.33 yaklaşma alarmı, 5.34 X-ışını / iyonosonda ve 5.35 DX CLUSTER ekleri (yeni ülke işareti, yorum sözcüğü) 2026-12-14'te kartta denendi ve çalıştığı görüldü. **5.35.1 ALL VIEW düzeltmesi, 5.36 açılış listesi / ayrıntı sayfası, 5.37–5.38 açılışlardaki istasyon yerleri (APRS-IS süzgeci) ve 5.39–5.40 planörler / balonlar / balon izleme (OGN, SondeHub; gerçek sunucularla denenmedi) yalnızca simülasyonda sınandı; APRS RF çözücü gerçek telsiz sesiyle henüz denenemedi.** APRS paket çözücü `aprslib`, uydu yörünge hesabı `sgp4` ve `skyfield` ile karşılaştırıldı; röle listesi `scripts/validate_repeaters.py` ile denetlendi. 5.19.1'e kadarki özellikler ESP32-S3 EV Board v1.5 kartta doğrulandı. 5.22.0 sürümü SUB2 (480×480) kartta denendi (2026-12-09): eski kayıtların açılması, bölünen modüller, VHF DX, APRS RF çözücü ve 5.20.1 düzeltmeleri. **5.23 tema ve sayfa döngüsü ile 5.24 kutulu menüler ve 5.25 yayılım özeti / Ay sayfası yalnızca simülasyonda sınandı. SUB3 (800×480) dokunmatik desteği yalnızca derlendi; hiçbir kartta denenmedi.** GitHub Actions her gönderimde kodu `arduino-cli` ile SUB2 ve SUB3 için derler.
