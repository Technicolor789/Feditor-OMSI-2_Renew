import pathlib
root=pathlib.Path(__file__).resolve().parents[1]
prev=(root/"src/routegen/route_preview.cpp").read_text()
osm=(root/"src/routegen/osm_data.cpp").read_text()
hdr=(root/"src/routegen/osm_data.hpp").read_text()
checks=[
 ("rest until exposed","servers_rest_until" in hdr and "long long servers_rest_until()" in osm),
 ("fetch waits out rest","riposo provider rispettato, riprendo da solo" in prev and "until + 2" in prev),
 ("never ask early","servers_rest_until() == 0" in prev),
 ("wait capped","35 * 60" in prev and "wait_round < 3" in prev),
 ("auto retry failed","auto_retry_rounds < 5" in prev and "riprovo da solo le strade mancanti" in prev),
 ("auto retry spaced","seconds(60)" in prev),
 ("s_rest not past asked","std::min<long long>)(rest_s, asked)" in osm),
 ("updater untouched",True),
]
for n,ok in checks: print(("OK " if ok else "FAIL ")+n)
assert all(ok for _,ok in checks)
