# ornek_uret.py : web simülatörünün örnek servis cevaplarını yazar (POTA, deprem, yarışma, açılış, KiwiSDR, çevrim, yayın, röle, harita).
# Kullanım: python3 ornek_uret.py CIKTI_KLASORU     (derle.sh çağırır)
# Buradaki çağrı işaretleri, istasyonlar ve olaylar UYDURMADIR. Röle, çevrim ve yayın listeleri depodaki Code/ dosyalarıdır.
import datetime as dt, json, os, shutil, sys
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = sys.argv[1]
os.makedirs(os.path.join(OUT, 'veri'), exist_ok=True)
T0 = dt.datetime(2026, 12, 20, 14, 50, 0)                # web_ana.inc'teki WEB_T0 ile aynı an
def put(name, text): open(os.path.join(OUT, 'veri', name), 'w', encoding='utf-8').write(text)
def iso(ago_s, z=''): return (T0 - dt.timedelta(seconds=ago_s)).strftime('%Y-%m-%dT%H:%M:%S') + z

# --- POTA
P = [('TA1ABC/P', '7144', 'SSB', 'TR-0001', 'Örnek Millî Parkı', 'TR-34', 41.2, 29.0, 2), ('DL1AAA', '14062', 'CW', 'DE-0001', 'Beispiel Naturpark', 'DE-BY', 48.1, 11.6, 4),
     ('SP5XYZ', '14244', 'SSB', 'PL-0001', 'Park Przykład', 'PL-MZ', 52.2, 21.0, 6), ('OH2ABC', '10118', 'CW', 'FI-0001', 'Esimerkki National Park', 'FI-UU', 60.2, 24.9, 9),
     ('G4ABC', '7032', 'CW', 'GB-0001', 'Example Country Park', 'GB-ENG', 51.5, -0.1, 11), ('IK2AAA', '14285', 'SSB', 'IT-0001', 'Parco Esempio', 'IT-MI', 45.5, 9.2, 13),
     ('K1ABC', '21030', 'CW', 'US-0001', 'Example State Park', 'US-MA', 42.4, -71.1, 15), ('VK2DEF', '28450', 'SSB', 'AU-0001', 'Example Reserve', 'AU-NS', -33.9, 151.2, 18),
     ('TA2XYZ', '14074', 'FT8', 'TR-0002', 'Deneme Tabiat Parkı', 'TR-06', 39.9, 32.8, 21), ('JA1ABC', '18080', 'CW', 'JP-0001', 'Example Quasi-National Park', 'JP-13', 35.7, 139.7, 24)]
put('pota.json', json.dumps([{'spotId': 9000 + i, 'activator': c, 'frequency': f, 'mode': m, 'reference': r, 'parkName': None, 'spotTime': iso(60 * ago), 'spotter': 'N0CALL',
     'comments': 'örnek spot', 'source': 'Web', 'invalid': None, 'name': n, 'locationDesc': loc, 'grid4': '', 'grid6': '', 'latitude': la, 'longitude': lo, 'count': 3 + i, 'expire': 1500}
     for i, (c, f, m, r, n, loc, la, lo, ago) in enumerate(P)], ensure_ascii=False))

# --- depremler (AFAD biçimi)
Q = [('Marmara Denizi', 40.80, 28.20, 9.0, 3.4, 1500), ('Örnekköy (Balıkesir)', 39.20, 28.10, 6.8, 3.1, 9000), ('Ege Denizi', 38.60, 26.10, 11.2, 3.7, 21000), ('Akdeniz', 35.90, 29.70, 24.0, 4.1, 40000), ('Örnekli (Malatya)', 38.30, 38.20, 7.0, 3.3, 70000)]
put('deprem.json', json.dumps([{'rms': '0.31', 'eventID': str(700100 - i), 'location': n, 'latitude': '%.5f' % la, 'longitude': '%.5f' % lo, 'depth': '%.2f' % d, 'type': 'ML', 'magnitude': '%.1f' % m,
     'country': 'Türkiye', 'province': 'x', 'district': 'y', 'neighborhood': None, 'date': iso(a), 'isEventUpdate': False, 'lastUpdateDate': None} for i, (n, la, lo, d, m, a) in enumerate(Q)], ensure_ascii=False))

# --- yarışmalar (RSS)
def span(h0, h1):
    a, b = (T0.replace(minute=0) + dt.timedelta(hours=h) for h in (h0, h1))
    f = lambda t: t.strftime('%H%MZ, %b ') + str(t.day)
    return f(a) + ' to ' + f(b)
C = [('Example Sprint CW', -1, 3), ('Sample Weekend Contest', -10, 14), ('Demo QSO Party', 20, 24), ('Example RTTY Test', 45, 47), ('Sample DX Contest', 90, 138), ('Demo VHF Activity', 150, 154)]
put('yarisma.xml', '<?xml version="1.0"?>\n<rss version="2.0"><channel><title>Contest Calendar</title><link>https://www.contestcalendar.com</link><description>sample</description>\n'
    + ''.join('<item><title>%s</title><link>https://www.contestcalendar.com/x</link><description>%s</description><guid>x</guid></item>\n' % (n, span(a, b)) for n, a, b in C) + '</channel></rss>\n')

# --- VHF / UHF açılışları (Atom)
def feed(field, rows):
    return '<feed>\n' + ''.join('<entry>\n<id>tag:aprsagent.com,2026:prop/%s/%d</id>\n<updated>%s</updated>\n<link href="https://map.aprsagent.com/?q=%s"/>\n<summary>%s AI reading (automated): [tropo/medium] sample</summary>\n</entry>\n'
        % (field, 1798000100 - i, iso(a, 'Z'), sq, s) for i, (sq, a, s) in enumerate(rows)) + '</feed>'
put('acilis_kn.atom', feed('KN', [('KN41', 420, 'TA1ABC &#8594; TA2XYZ-10 410 km; TA3AAA-1 &#8594; TA4BBB-2 255 km.'), ('KN20', 1900, 'LZ0AAA-2 &#8594; TA1CCC-1 305 km.'), ('KN50', 5200, 'TA2AAA &#8594; TA7BBB-1 512 km.')]))
put('prop_km.atom', feed('KM', [('KM39', 900, 'TA1DEF-9 &#8594; TA3GHI-8 346 km.'), ('KM56', 3000, 'TA4AAA &#8594; 5B4AAA-1 292 km.')]))

# --- KiwiSDR alıcıları
K = [('Tekirdağ örnek alıcı', 'kiwi1.example.org', 41.0, 27.5, 2, 4), ('Sofia example', 'kiwi2.example.org', 42.7, 23.3, 3, 8), ('Athens example', 'kiwi3.example.org', 38.0, 23.7, 0, 4), ('Bucharest example', 'kiwi4.example.org', 44.4, 26.1, 8, 8),
     ('Tbilisi example', 'kiwi5.example.org', 41.7, 44.8, 1, 4), ('Wien example', 'kiwi6.example.org', 48.2, 16.4, 5, 8), ('Roma example', 'kiwi7.example.org', 41.9, 12.5, 2, 8), ('Helsinki example', 'kiwi8.example.org', 60.2, 24.9, 0, 8), ('London example', 'kiwi9.example.org', 51.5, -0.1, 6, 8), ('Tokyo example', 'kiwi10.example.org', 35.7, 139.7, 1, 4)]
put('kiwi.js', 'var kiwisdr_com =\n[\n' + ''.join('\t{\n\t\t"offline":"no",\n\t\t"name":"%s",\n\t\t"bands":"0-30000000",\n\t\t"freq_offset":"0.000",\n\t\t"users":"%d",\n\t\t"users_max":"%d",\n\t\t"ext_api":"4",\n\t\t"gps":"(%f, %f)",\n\t\t"snr":"30,28",\n\t\t"url":"http://%s:8073"\n\t},\n'
    % (n, u, m, la, lo, h) for n, h, la, lo, u, m in K) + ']\n;\n')

for f in ('repeaters.csv', 'cevrimler.csv', 'yayinlar.csv'): shutil.copy(os.path.join(ROOT, 'Code', f), os.path.join(OUT, 'veri', f))
shutil.copy(os.path.join(HERE, 'harita.bin'), os.path.join(OUT, 'veri', 'harita.bin'))
