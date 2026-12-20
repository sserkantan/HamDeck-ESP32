#!/bin/sh
# Yayın ağacı: bu deponun `main` dalındaki dosyaları, `.yayin-haric` listesindekiler
# çıkarılmış olarak verilen BOŞ klasöre kopyalar ve neyi çıkardığını yazar.
# Ağa ve git uzak depolarına dokunmaz; çalışma kopyasındaki kaydedilmemiş değişiklikler
# alınmaz (yalnızca `main` kaydı). Açık depoya yayını sohbet tarafı yapar (AGENTS.md bölüm 0).
#
# Kullanım: sh scripts/yayin_agaci.sh HEDEF_KLASOR [DAL]   (DAL varsayılanı: main)
set -eu

if [ $# -lt 1 ] || [ $# -gt 2 ]; then
  echo "kullanim: sh scripts/yayin_agaci.sh HEDEF_KLASOR [DAL]" >&2
  exit 2
fi
HEDEF=$1
DAL=${2:-main}

KOK=$(git -C "$(dirname "$0")" rev-parse --show-toplevel)
git -C "$KOK" rev-parse --verify --quiet "$DAL^{commit}" >/dev/null || {
  echo "hata: '$DAL' dalı bulunamadı" >&2; exit 1; }

if [ -e "$HEDEF" ]; then
  [ -d "$HEDEF" ] || { echo "hata: $HEDEF klasör değil" >&2; exit 1; }
  if [ -n "$(ls -A "$HEDEF")" ]; then
    echo "hata: $HEDEF boş değil" >&2; exit 1
  fi
else
  mkdir -p "$HEDEF"
fi
HEDEF=$(cd "$HEDEF" && pwd)
case "$HEDEF/" in
  "$KOK"/*) echo "hata: hedef klasör deponun içinde olamaz" >&2; exit 1 ;;
esac

KAYIT=$(git -C "$KOK" rev-parse --short "$DAL")
git -C "$KOK" archive --format=tar "$DAL" | tar -x -C "$HEDEF"

# Liste `main` kaydındaki sürümünden okunur (çalışma kopyasındakinden değil).
LISTE=$(git -C "$KOK" show "$DAL:.yayin-haric" 2>/dev/null) || {
  echo "hata: $DAL dalında .yayin-haric yok; hiçbir şey çıkarılmadan yayın yapılmaz" >&2
  rm -rf "$HEDEF"/* "$HEDEF"/.[!.]* 2>/dev/null || true
  exit 1; }

echo "kaynak: $DAL ($KAYIT)"
echo "hedef:  $HEDEF"
echo "cikarilanlar:"
echo "$LISTE" | while IFS= read -r satir || [ -n "$satir" ]; do
  yol=$(printf '%s' "$satir" | sed 's/[[:space:]]*$//; s/^[[:space:]]*//')
  case "$yol" in ''|\#*) continue ;; esac
  case "$yol" in
    /*|*..*) echo "hata: gecersiz yol: $yol" >&2; exit 1 ;;
  esac
  yol=${yol%/}
  if [ -e "$HEDEF/$yol" ]; then
    rm -rf "$HEDEF/$yol"
    echo "  - $yol"
  else
    echo "  ? $yol (agacta yok)"
  fi
done

# AGENTS.md sade sürümü (AGENTS.md bölüm 0, kullanıcı kararı 2026-12-20): yalnızca hemen
# üstünde "<!-- yayin: acik -->" satırı olan bölümler kalır; işaretsiz her şey çıkarılır.
# Bölüm = "## " başlığından bir sonrakine kadar (kod bloklarının içi sayılmaz). En baştaki
# işaret, ilk "## " başlığına kadarki giriş içindir. İşaret satırları yayına girmez.
if [ -f "$HEDEF/AGENTS.md" ]; then
  if ! grep -qx '<!-- yayin: acik -->' "$HEDEF/AGENTS.md"; then
    echo "hata: AGENTS.md'de hic '<!-- yayin: acik -->' isareti yok; yayin agaci olusturulmadi" >&2
    rm -rf "$HEDEF"/* "$HEDEF"/.[!.]* 2>/dev/null || true
    exit 1
  fi
  awk -v cikan="$HEDEF/.agents_cikan" '
    BEGIN { keep = 0; pending = 0; fence = 0 }
    /^```/ { fence = !fence }
    !fence && $0 == "<!-- yayin: acik -->" { keep = 1; pending = 1; next }
    !fence && /^## / {
      keep = pending; pending = 0
      if (!keep) print "  - AGENTS.md: " $0 > cikan
    }
    !fence && !/^## / && $0 != "" { pending = 0 }
    keep { print }
  ' "$HEDEF/AGENTS.md" > "$HEDEF/AGENTS.md.yeni"
  mv "$HEDEF/AGENTS.md.yeni" "$HEDEF/AGENTS.md"
  echo "AGENTS.md sade surum, cikarilan bolumler:"
  if [ -f "$HEDEF/.agents_cikan" ]; then cat "$HEDEF/.agents_cikan"; rm -f "$HEDEF/.agents_cikan"
  else echo "  (yok)"; fi
fi

ADET=$(find "$HEDEF" -type f | wc -l | tr -d ' ')
echo "kalan dosya: $ADET"
