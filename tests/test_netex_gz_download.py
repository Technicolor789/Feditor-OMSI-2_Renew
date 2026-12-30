#!/usr/bin/env python3
"""NeTEx .gz Autoguidovie (Ovi 30/12/2026): browser 11.6 MB completo,
Feditor promuoveva 2.1 MB troncati in cache. Resume/retry, Content-Length,
membri gzip con CRC, .part mai promosso, errore italiano, import locale."""
import gzip
import pathlib
import struct
import zlib

ROOT = pathlib.Path(__file__).resolve().parents[1]
def read(p): return (ROOT / p).read_text(encoding="utf-8", errors="replace")

checks = []
def check(name, ok): checks.append((name, bool(ok)))

hdr = read("include/omsi/http_client.hpp")
http = read("src/core/http_client.cpp")
osm = read("src/routegen/osm_data.cpp")
netex = read("src/routegen/netex_import.cpp")

check("header: bytes_received/range/encoding/validator", all(
    s in hdr for s in ["bytes_received", "range_start", "has_range",
                       "content_encoding", "etag", "last_modified"]))
check("WinHTTP file: HTTP/1.1, niente decompressione trasporto, identity",
      "if (!slow) {\n        DWORD h2" in http and "DWORD zip = 0;" in http
      and 'Accept-Encoding: identity' in http)
check("WinHTTP file: timeout ricezione lungo 300s", "slow ? 300000" in http)
check("niente QueryDataAvailable avail==0 come EOF", "WinHttpQueryDataAvailable" not in http)
check("lettura fissa WinHttpReadData con codice errore", "WinHttpReadData(req, chunk.data()" in http
      and "ERROR_WINHTTP_TIMEOUT" in http and "connection lost" in http)
check("Content-Length/Content-Range 64-bit da header testo",
      'header(L"Content-Length")' in http and 'header(L"Content-Range")' in http
      and "std::strtoull" in http and "WINHTTP_QUERY_FLAG_NUMBER" not in http.split("Content-Length / Content-Range")[1])
check("troncato dichiarato vs ricevuto", "truncated download: received" in http
      and "out.bytes_received != body_length" in http)
check("resume Range + If-Range con validator", 'L"Range: bytes="' in http and 'L"If-Range: "' in http)
check("200 a resume = restart .part, 206 sbagliato rifiutato",
      "range mismatch" in http and "std::ios::trunc" in http)
check(".part.meta url+validator, pezzo senza provenienza scartato",
      ".meta" in http and "meta_url != url_utf8" in http and "validator.empty()" in http)
check("retry 4 tentativi con pausa gentile", "attempt < 4" in http and "Sleep(static_cast<DWORD>(1000 << attempt))" in http)
check("promozione solo completo, .part tenuto su errore",
      "complete || already" in http and "std::filesystem::rename(part, file, ec)" in http
      and "else std::filesystem::remove(part, ec);" not in http)
check("416 gia' completo gestito", "r.status == 416" in http and "held == r.content_length" in http)

check("osm: .part non cancellato prima/dopo download", "fs::remove(part, ec);\n    bool too_big" not in osm
      and "resume piece" in osm)
check("osm: errore italiano MB ricevuti/totali + .part + import locale",
      "Download interrotto o troncato dal portale" in osm and "ricevuti " in osm
      and "import locale" in osm and "Non ho messo il file incompleto in cache" in osm)
check("osm: cache NeTEx troncata invalidata e riscaricata una volta",
      "attempt < 2" in osm and "fs::remove(file, ec);" in osm and "2.1 MB instead of" in osm)
check("osm: import locale dice dimensione copia scelta",
      "file locale scelto" in osm and "copia troncata" in osm)

check("netex: CRC32+ISIZE per membro verificati", "mz_crc32(crc" in netex
      and "le32(trailer)" in netex and "member_bytes & 0xffffffff" in netex)
check("netex: trailer letto, non saltato alla cieca", "in.read(reinterpret_cast<char*>(trailer), 8)" in netex
      and "in.seekg(8, std::ios::cur)" not in netex)
check("netex: membri concatenati tutti letti", "for (int member = 1;; ++member)" in netex)
check("netex: errore italiano con blocco e MB, niente orari a meta'",
      "decompressione interrotta al blocco" in netex and "Non importo orari a meta'" in netex
      and "copia completa scaricata dal browser" in netex)

# Logica gzip speculare: due membri concatenati ok, troncato e CRC rotto no.
xml = b"<PublicationDelivery>" + b"x" * 100000 + b"</PublicationDelivery>"
blob = gzip.compress(xml[:50000]) + gzip.compress(xml[50000:])
out, rest = b"", blob
while rest:
    d = zlib.decompressobj(31)
    out += d.decompress(rest)
    rest = d.unused_data
check("gzip: membri concatenati decompressi tutti", out == xml)
trunc = blob[: int(len(blob) * 0.18)]  # ~2.1 di 11.6 MB
try:
    zlib.decompress(trunc, 31)
    ok = False
except zlib.error:
    ok = True
check("gzip: troncato al 18% rifiutato", ok)
bad = bytearray(gzip.compress(xml))
bad[-8] ^= 0xFF  # CRC trailer
try:
    zlib.decompress(bytes(bad), 31)
    ok = False
except zlib.error:
    ok = True
check("gzip: CRC trailer rotto rifiutato", ok)
check("gzip: ISIZE trailer presente", struct.unpack("<I", gzip.compress(xml)[-4:])[0] == len(xml) & 0xFFFFFFFF)

failed = [n for n, ok in checks if not ok]
for n, ok in checks:
    print(("OK  " if ok else "FAIL"), n)
print(f"{len(checks)-len(failed)}/{len(checks)} OK")
raise SystemExit(1 if failed else 0)
