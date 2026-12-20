# Sıradaki istem (sohbet → Claude Code)

Bu dosyayı claude.ai sohbeti yazar ve `main` dalına gönderir; Claude Code yalnızca okur ve uygular, değiştirmez.
Her yeni istemde içerik baştan yazılır; eskileri git geçmişinde durur.
Kullanıcı izni (2026-12-20): sohbet tarafı yalnızca bu dosyayı, her seferinde ayrıca sormadan gönderebilir.

**Tarih:** 2026-12-20 · **Yazılırken depo:** main = `eeecee8` (5.60.1) · **Durum:** bekliyor

---

İki küçük iş ve bir kural; kod davranışı değişmez. Başlamadan önce `AGENTS.md` bölüm 0 kuralına göre bu istemi
"Şu anki durum" bölümüne özetle.

## 1. Otomatik derleme çıktısı güvenli olsun

`.github/workflows/build.yml` iki yerde `build/.../*.bin` kalıbıyla çıktı yüklüyor. arduino-cli aynı klasöre
birleşik (`*.merged.bin`) dosyayı da üretiyorsa pakete o da giriyor. `AGENTS.md`'deki kural: kullanıcıya birleşik
.bin verilmez (0x0'a yazılınca NVS silinir; bir kez oldu).

- Son Actions çıktısını indirip içinde hangi dosyaların olduğuna bak ve kullanıcıya söyle.
- Birleşik dosya varsa çıktıdan çıkar: pakette yalnızca uygulama (`.ino.bin`), gerekirse bootloader, partitions
  ve boot_app0 kalsın.
- Pakete kısa bir `YUKLEME.txt` ekle: hangi dosya hangi adrese (uygulama 0x10000) ve "0x0 adresine hiçbir şey
  yazmayın" uyarısı. Türkçe ve İngilizce.
- Kullanıcıya çıktı bağlantısı verirken her seferinde hangi dosyayı hangi adrese yükleyeceğini de yaz.

## 2. Simülatör depoya girsin mi: kullanıcıya sor

Test dosyaları (`sim_impl.inc`, sahte başlıklar, sınama verileri, hazır kitaplıklar) depoda değil. Sonuçları:
sohbet tarafı testleri çalıştıramıyor ve "N denetim geçti" bilgisini doğrulayamıyor; tarayıcıdaki Claude Code
oturumu da her açılışta depoyu baştan çektiği için simülatörü her seferinde devir paketinden kurmak gerekiyor.
Küçültülmüş hali yaklaşık 2 MB.

Seçenekleri ve sakıncalarını kullanıcıya anlat (aynı depoda `sim/` klasörü, ayrı özel depo, ya da şimdiki gibi
dışarıda). Kullanıcı karar vermeden bir şey ekleme. Karar ve gerekçesi `AGENTS.md`'ye yazılsın.

## 3. İstemlerin yeri (kural)

`AGENTS.md` bölüm 0'a şunu ekle: sohbet tarafı istemleri kök klasördeki `ISTEM.md` dosyasına yazar ve `main`e
gönderir; Claude Code bu dosyayı değiştirmez, yalnızca okur ve uygular. Kullanıcı "ISTEM.md'yi uygula" dediğinde
önce `git pull` ile en güncel halini al. Bir istem bitince sonucu `CHANGELOG.md` ve "Şu anki durum" bölümüne yaz;
`ISTEM.md`'ye dokunma.

## Bitti sayılması için

- Actions derlemesi yeşil.
- `CHANGELOG.md` ve `AGENTS.md` "Şu anki durum" güncel.
- Kullanıcı "gönder" demeden GitHub'a gönderme.

## Kullanıcıdan beklenen kart sınaması (5.60.1; sonucu depoya işle)

1. C6 BOARD > TEST > `C6 > S3` iki kez on saniye: kayıp 0, kesinti 0, donanım taşması 0, ton kesintisiz.
2. SETTINGS > DISPLAY sağ üstte dil düğmesi: Türkçe'de menüler ve Türkçe harfler doğru mu, taşan yazı var mı.
3. İngilizce'ye dönünce ekranlar eskisi gibi mi.
