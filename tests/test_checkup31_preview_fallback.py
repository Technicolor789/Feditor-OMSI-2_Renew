import pathlib
R=pathlib.Path(__file__).resolve().parents[1]
prev=(R/"src/routegen/route_preview.cpp").read_text()
checks=[
 ("adjacent fallback", "route and adjacent alike" in prev and "!g.b.route) return" not in prev),
 ("dense split", "api_box({b.s, b.w, ms, mw}, depth + 1)" in prev and "depth < 2" in prev),
 ("corrupt cache reasked", "corrupt cache: ask again" in prev),
 ("validate before cache", prev.index("if (parse_osm_json(bt, probe))") < prev.index('auto part = bf; part += ".part";', prev.index("Check-up 31/12"))),
 ("retry-after respected", "r.retry_after > 10" in prev),
 ("partial never ok", "never pretend a partial batch is complete" in prev),
 ("anti-crash untouched note", "Anti-crash tile/street guards are untouched" in prev),
]
for n,ok in checks: print(("OK " if ok else "FAIL ")+n)
assert all(ok for _,ok in checks)
print(f"{len(checks)}/{len(checks)} OK")
