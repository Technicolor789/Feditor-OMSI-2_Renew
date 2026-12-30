import pathlib
s=pathlib.Path('src/ui/historical_create_window.cpp').read_text()
for city in ['camaiore','pietrasanta','forte dei marmi','seravezza','stazzema','massarosa','torre del lago']:
    assert city in s, city
assert 'Macchina del tempo Versilia' in s
assert 'feditor_versilia_macchina_del_tempo.json' in s
assert '"block":1600' in s or 'block\\":1600' in s
assert 'mai rietichett' in s
print('versilia macchina del tempo: 5/5 OK')
