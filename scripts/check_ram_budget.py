#!/usr/bin/env python3
"""Derleme çıktısındaki "Global variables use N bytes" değerini bütçeyle karşılaştırır.

Kullanım: check_ram_budget.py <derleme çıktısı dosyası> <bütçe dosyası>

Neden: sabit (global / static) diziler ESP32'nin iç RAM'inde durur. Orası Wi-Fi, TLS ve görev yığınlarıyla
paylaşılır; 5.44 - 5.48'de yeni tablolar iç RAM'i tüketti ve cihaz hiçbir yere bağlanamadı. Simülatör bunu
göremez. Bu denetim, sabit değişkenlerin toplamı bütçeyi aşınca derlemeyi kırmızıya çevirir.
Aşılırsa: yeni tabloyu PSRAM'e alın (işaretçi + memTab, AGENTS.md "iç RAM" kuralı); bütçeyi büyütmek son çaredir.
"""
import re
import sys


def main() -> int:
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    log = open(sys.argv[1], encoding="utf-8", errors="replace").read()
    budget = int(open(sys.argv[2], encoding="utf-8").read().split()[0])
    found = re.findall(r"Global variables use (\d+) bytes", log)
    if not found:
        print("HATA: derleme çıktısında 'Global variables use' satırı yok")
        return 1
    used = int(found[-1])
    print(f"Sabit değişkenler: {used} bayt; bütçe {budget} bayt; pay {budget - used} bayt")
    if used > budget:
        print("HATA: iç RAM bütçesi aşıldı. Yeni tabloyu PSRAM'e taşıyın (AGENTS.md, 'iç RAM' kuralı).")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
