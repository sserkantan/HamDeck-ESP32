# Sıradaki istem (sohbet → Claude Code)

Bu dosyayı claude.ai sohbeti yazar ve `main` dalına gönderir; Claude Code yalnızca okur ve uygular, değiştirmez.
Her yeni istemde içerik baştan yazılır; eskileri git geçmişinde durur.
Kullanıcı izni (2026-12-20): sohbet tarafı yalnızca bu dosyayı, her seferinde ayrıca sormadan gönderebilir.

**Tarih:** 2026-12-20 · **Yazılırken depo:** main = `4d2c372` (5.60.1) · **Durum:** bekliyor (küçük iş)

---

## Sohbetin son denetimi (bilgi; iş değil)

- Depo çekildi ve bağımsız olarak denetlendi: `sh sim/calistir.sh` → 2158 / 0, `run.log` md5 `3c380a34...`
  (AGENTS'ta yazanla aynı); gerçek derleyiciyle S3 derlendi, iç RAM 89 360.
- Önceki istemin iki işi (Actions çıktısının güvenliği, simülatörün depoya girmesi) yapılmış ve belgelenmiş.
  Tekrar yapma.

## 1. İstemlerin yeri (kural; tek satırlık belge işi)

`AGENTS.md` bölüm 0'a ekle: sohbet tarafı istemleri kök klasördeki `ISTEM.md` dosyasına yazar ve `main`e
gönderir; Claude Code bu dosyayı değiştirmez, yalnızca okur ve uygular. Kullanıcı "ISTEM.md'yi uygula" dediğinde
önce `git pull` ile en güncel halini al. Bir istem bitince sonucu `CHANGELOG.md` ve "Şu anki durum" bölümüne yaz.

## 2. Açık soru üzerine sohbetin görüşü: donanım taşması 1 ve 3 (kayda geç; kod değişmez)

"Şu anki durum" bölümündeki açık soruya şu notu ekle:

- Bu bir gerileme kanıtı değil. Aynı ölçüm 5.59.3'te 1 / 0 / 0 / 1 / 0, 5.59.4'te 4 / 1 / 4 / 1, 5.59.6'da 0 / 0
  vermişti. 5.59.6'daki "0" iki sınamalık bir örnekti; 0 - 4 arası bu düzenin olağan saçılımı görünüyor.
- Olası kaynak: seri kesme artık çekirdek 0'da ve orada Wi-Fi işi var; kesme 1,2 ms'den (16 baytlık eşikle kalan
  pay) uzun gecikince bir çerçeve kayboluyor. Doğrulanmadı.
- Etkisi: 2000 parçada 1 - 3 parça (her biri 5 ms); kullanıcı duymuyor.
- Karar: şimdi iş açılmıyor. Gerçek telsiz sesi bağlanırken iki ucuz önlem değerlendirilecek: kayıp parçada son
  parçayı yinelemek (gizleme) ve hızı 460800'e indirmek (pay 2,4 ms'ye çıkar; C6 yazılımı da değişir).
  İngilizce / Türkçe ve MESH açık / kapalı karşılaştırması ancak taşma belirgin artarsa yapılır.

## Bitti sayılması için

- Yalnızca `AGENTS.md` değişir; sürüm numarası artmaz.
- Kullanıcı "gönder" deyince gönder.

## Sıradaki büyük iş

Henüz seçilmedi; kullanıcı sohbette karar verecek. Adaylar README'deki "Yapılması planlananlar" listesinde.
