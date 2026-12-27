# HamDeck ESP32

*(eski adı: EVBoard AirRadar)*

[ESP32-S3-LCD-EV-Board](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-lcd-ev-board/index.html) için çok modlu bir amatör telsiz ve havacılık ekranı. Uçakları, APRS istasyonlarını, DMR konuşmalarını, uydu geçişlerini ve Meshtastic ağını tek dokunmatik ekranda gösterir; bilgisayar ya da ek sunucu gerektirmez.

<p align="center">
  <a href="https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-lcd-ev-board/index.html"><img src="docs/img/board.png" width="220" alt="ESP32-S3-LCD-EV-Board"></a><br>
  <sub><a href="https://www.e-komponent.com/esp32-s3-lcd-ev-board">Türkiye'de satış: e-komponent</a></sub>
</p>

**v5.78.0** · [English](README.en.md) · [Kullanım kılavuzu](docs/KULLANIM.md) · [Sürüm geçmişi](CHANGELOG.md) · [İndir](https://github.com/sserkantan/HamDeck-ESP32/releases)

**▶ [Kart olmadan tarayıcıda deneyin](https://hamdeck.serkantan.com.tr/)** (örnek verilerle, sessiz çalışır)

## Ekran görüntüleri

<table>
  <tr>
    <td align="center"><img src="docs/img/manual/home.png" width="250" alt="Açılış ekranı"><br>Açılış ekranı</td>
    <td align="center"><img src="docs/img/radar.png" width="250" alt="Uçak radarı"><br>Uçak radarı</td>
    <td align="center"><img src="docs/img/aprs-station-list.png" width="250" alt="APRS istasyonları"><br>APRS istasyonları</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/dmr-monitor.png" width="250" alt="DMR izleme"><br>DMR izleme</td>
    <td align="center"><img src="docs/img/sat-pass.png" width="250" alt="Uydu geçişi"><br>Uydu geçişi</td>
    <td align="center"><img src="docs/img/manual/mesh-messages.png" width="250" alt="MESH mesajları"><br>MESH mesajları</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/ham-clock.png" width="250" alt="İstasyon saati"><br>İstasyon saati</td>
    <td align="center"><img src="docs/img/manual/kiwi-listen.png" width="250" alt="KiwiSDR ile HF dinleme"><br>KiwiSDR ile HF dinleme</td>
    <td align="center"><img src="docs/img/manual/radio.png" width="250" alt="Telsizle konuşma"><br>Telsizle konuşma</td>
  </tr>
</table>

Görüntüler bilgisayardaki simülasyondan, örnek verilerle alındı. [Bütün ekran görüntüleri](docs/OZELLIKLER.md#ekran-goruntuleri)

## Neler yapar

- **Uçak radarı:** çevredeki uçaklar, planörler ve balonlar; uçak ayrıntısı, acil durum uyarısı, meydan hava raporu (METAR / TAF)
- **APRS:** harita, istasyon listesi, mesajlaşma, hava istasyonu grafikleri, isteğe bağlı konum bildirme
- **DMR:** BrandMeister gruplarında kim konuşuyor, sesli dinleme ve son konuşmayı tekrar çalma
- **Uydular:** 48 saatlik geçiş listesi, gökyüzündeki yol, Doppler'e göre frekans, geçiş uyarısı
- **MESH:** Meshtastic ağını MQTT üzerinden izleme ve mesajlaşma, ek donanım olmadan
- **HAM RADIO:** röleler, bant planı, yayılım, DX Cluster, POTA, görüşme defteri, SSTV, Mors, DTMF, hafızalı keyer
- **HF dinleme ve internet radyosu:** dünyadaki açık KiwiSDR alıcıları, ülke ve türe göre radyo istasyonları
- **Telsiz:** yardımcı karta (ESP32-C6) bağlı el telsiziyle ekrandan konuşma ve gelen konuşmaların kaydı
- **Kullanım kolaylığı:** Türkçe ya da İngilizce arayüz, web paneli, tarayıcıdan yazılım güncelleme, GPS desteği

Ayrıntılar: [Bütün özellikler](docs/OZELLIKLER.md) · [Kullanım kılavuzu](docs/KULLANIM.md)

## Donanım

| Parça | Durum |
|---|---|
| ESP32-S3-LCD-EV-Board, ana kart v1.4 ya da v1.5 | Gerekli |
| SUB2 ekran (480×480) | Bütün özellikler |
| SUB3 ekran (800×480) | Yalnızca derlendi, kartta hiç denenmedi |
| Hoparlör | İsteğe bağlı; DMR sesi, uyarılar, Mors ve DTMF için |
| GPS modülü (NEO-6M / NEO-7M / NEO-M8N) | İsteğe bağlı; J5 bağlantısı, modülün TX ucu IO19'a |

Telsizle konuşma için ayrıca bir ESP32-C6 yardımcı kart gerekir: [bağlantı şeması](docs/KULLANIM.md#telsizin-baglanti-semasi).

## Kurulum

1. Arduino IDE'ye ESP32 kart paketini, **LovyanGFX** (1.3.1) ve **ArduinoJson** (7.4.3) kütüphanelerini kurun.
2. Bu depoyu indirip `EVBoard_AirRadar/EVBoard_AirRadar.ino` dosyasını açın.
3. Tools menüsünde şunları seçin: `ESP32S3 Dev Module`, `OPI PSRAM`, `QIO 80MHz`, `16MB`, `16M Flash (3MB APP/9.9MB FATFS)`, `USB CDC On Boot: Disabled`.
4. Kartı UART portundan bağlayıp yükleyin. İlk açılışta WiFi ağınızı ekrandan seçin.

Ayrıntılar, PlatformIO ve komut satırıyla derleme: [Kurulum ve derleme](docs/KURULUM.md)

## Bilmeniz gerekenler

- Yalnızca kendi çağrı işaretinizi kullanın; yayının sorumluluğu çağrı işaretinin sahibindedir.
- Konum bildirme herkese açıktır ve arşivlenir. Varsayılan olarak kapalıdır.
- Şifreler cihazda şifrelenmeden saklanır.
- Veriler gönüllü ağlardan gelir: eksik ya da yanlış olabilir, uçuş planlaması için kullanılmaz.

Tamamı: [Güvenlik, bilinen sınırlar ve sınama](docs/SINIRLAR.md)

## Belgeler

| Belge | İçinde ne var |
|---|---|
| [Kullanım kılavuzu](docs/KULLANIM.md) | Bütün ekranlar ve ayarlar, sorun giderme |
| [Özellikler](docs/OZELLIKLER.md) | Ayrıntılı özellik listesi ve bütün ekran görüntüleri |
| [Kurulum ve derleme](docs/KURULUM.md) | Arduino IDE, PlatformIO, dosya düzeni, ilk kullanım |
| [Güvenlik, sınırlar ve sınama](docs/SINIRLAR.md) | Gizlilik, bilinen sınırlar, neyin kartta denendiği |
| [Veri kaynakları ve teşekkür](docs/VERI_KAYNAKLARI.md) | Kullanılan servisler, koşulları, emeği geçenler |
| [Yapılması planlananlar](docs/YAPILACAKLAR.md) | Yazılım ve ek donanım fikirleri |
| [Sürüm geçmişi](CHANGELOG.md) | Sürüm sürüm değişiklikler |

## Lisans

[GNU GPL v3.0](LICENSE) (`GPL-3.0-or-later`); DMR ses çözücüsü `GPL-2.0-or-later`. AMBE+2 yöntemi bazı ülkelerde patentle korunuyor olabilir, kullanmadan önce bulunduğunuz yerin kurallarına bakın. [Lisans ayrıntıları](docs/VERI_KAYNAKLARI.md#lisans)

73
