# harita_uret.py : web simülatörünün APRS haritası için kıyı / göl / sınır çizgilerini Natural Earth'ten (kamu malı) hazırlar.
# Kullanım: python3 sim/web/harita_uret.py GEOJSON_KLASORU     (ne_10m_land, ne_10m_lakes, ne_10m_admin_0_boundary_lines_land .geojson)
# Kaynak: https://github.com/nvkelso/natural-earth-vector (geojson/). Çıktı: sim/web/harita.bin (depoda; yalnızca alan değişirse yeniden üretilir)
# Biçim: çizgi başına uint8 tür (0 kara, 1 göl, 2 sınır), uint32 nokta sayısı, sonra int32 boylam, enlem (derece x 100000)
import json, os, struct, sys
W, S, E, N = 22.0, 33.5, 49.0, 45.5

def clip(ring):
    """Sutherland-Hodgman: çokgeni dikdörtgene kırpar."""
    for ax, lim, keep in ((0, W, 1), (0, E, -1), (1, S, 1), (1, N, -1)):
        out = []
        for i, b in enumerate(ring):
            a = ring[i - 1]
            ia, ib = (a[ax] - lim) * keep >= 0, (b[ax] - lim) * keep >= 0
            if ia != ib:
                t = (lim - a[ax]) / (b[ax] - a[ax])
                p = [a[0] + t * (b[0] - a[0]), a[1] + t * (b[1] - a[1])]
                p[ax] = lim
                out.append(p)
            if ib: out.append(b)
        ring = out
        if len(ring) < 3: return []
    return ring

def polys(g):
    return [g['coordinates']] if g['type'] == 'Polygon' else g['coordinates'] if g['type'] == 'MultiPolygon' else []

def main():
    d, out, count = sys.argv[1], bytearray(), {}
    def add(kind, pts):
        pts = [(round(p[0] * 1e5), round(p[1] * 1e5)) for p in pts]
        out.extend(struct.pack('<BI', kind, len(pts)))
        for p in pts: out.extend(struct.pack('<ii', *p))
        count[kind] = count.get(kind, 0) + len(pts)
    for kind, name in ((0, 'ne_10m_land'), (1, 'ne_10m_lakes')):
        for f in json.load(open(os.path.join(d, name + '.geojson'), encoding='utf-8'))['features']:
            for poly in polys(f['geometry']):
                for ring in poly:
                    r = clip([p[:2] for p in ring])
                    if r: add(kind, r)
    for f in json.load(open(os.path.join(d, 'ne_10m_admin_0_boundary_lines_land.geojson'), encoding='utf-8'))['features']:
        g = f['geometry']
        for line in ([g['coordinates']] if g['type'] == 'LineString' else g['coordinates']):
            run = []
            for p in line + [None]:
                if p and W <= p[0] <= E and S <= p[1] <= N: run.append(p[:2])
                else:
                    if len(run) > 1: add(2, run)
                    run = []
    open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'harita.bin'), 'wb').write(out)
    print(len(out), 'bayt; nokta:', count)
main()
