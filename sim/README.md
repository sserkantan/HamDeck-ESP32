# Simülatör

HamDeck ESP32 çizimini bilgisayarda (Linux, g++) çalıştırır: ekran bellekte bir tuvaldir, Wi-Fi / HTTP / dosya sistemi /
seri port / ses sahte başlıklarla taklit edilir, ağ servislerinin cevapları test dosyasında yazılıdır. Cihazın davranışı
dokunma dokunma sınanır; her denetim bir satır yazar, sonunda toplam verilir.

```
sh sim/calistir.sh            # depodaki EVBoard_AirRadar ile
sh sim/calistir.sh /baska/yol # başka bir çizim klasörüyle
```

Son satır `checks passed=N failed=0` olmalıdır; N `sim/denetim_sayisi.txt` içindeki sayıdır (GitHub Actions her gönderimde
ikisini karşılaştırır). İlk çalıştırma LovyanGFX 1.3.1 ve ArduinoJson 7.4.3'ü GitHub'dan indirip derler (bir iki dakika);
sonrakiler yaklaşık bir dakika sürer. Çıktı `sim/cikti/` altındadır: `run.log` (bütün denetimler) ve `shots/*.ppm`
(ekran görüntüleri). Sonuç belirlenimcidir: aynı makinede iki koşunun `run.log` dosyası bayt bayt aynıdır (başka bir
derleyici sürümünde kayan noktalı ölçüm satırları son basamakta ayrışabilir; denetim sayısı ve sonucu değişmez).

| Dosya | İçerik |
|---|---|
| `sim_impl.inc` | Sahte servisler ve bütün denetimler (`check(koşul, "açıklama")`) |
| `sahte/` | Sahte Arduino / ESP-IDF başlıkları (`Arduino.h`, `WiFi.h`, `Preferences.h`, ...) |
| `veri/` | Sınama verileri: kartta kaydedilmiş CW günlükleri, AMBE çerçeveleri ve başvuru sesi, örnek servis cevapları |
| `mkfull.py`, `mk_sketch_cpp.py` | Çizimi Arduino'nun yaptığı gibi tek dosyada birleştirir ve test dosyasını ekler |
| `kitaplik.sh` | Kitaplıkları indirir ve derler (`sim/.cache/`, depoya girmez) |
| `calistir.sh` | Derler, çalıştırır, sonucu yazar |
| `web/` | Sitedeki tarayıcı simülatörü: aynı çizim emscripten ile derlenir (`sh sim/web/derle.sh`), çıktı `site/web/` içine konur. Harita Natural Earth (kamu malı), bütün istasyon ve mesajlar uydurmadır |

Yeni denetim `sim_impl.inc` içinde `// v5.19.1: storage that cannot be mounted` satırından hemen ÖNCE eklenir (o blok
depolamayı bozar, sonrasında eklenen testler yanıltıcı sonuç verir). Denetim sayısı değişince `denetim_sayisi.txt`,
`AGENTS.md` ve iki README güncellenir.

Simülatör derleyicinin ve donanımın yerini tutmaz: zamanlama, bellek sınırı, kesmeler ve gerçek ağ burada sınanmaz.
"Simülasyonda geçti", "derlendi" ve "kartta denendi" ayrı ayrı bildirilir.
