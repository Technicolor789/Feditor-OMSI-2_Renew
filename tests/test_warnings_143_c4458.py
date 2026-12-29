import pathlib, re
R=pathlib.Path(__file__).resolve().parents[1]
def t(p): return (R/p).read_text()
FILES=['src/routegen/route_map_gen.cpp','src/routegen/route_map_gen_real.inc.cpp','src/routegen/route_map_gen_water.inc.cpp','src/routegen/route_map_gen_outdoors.inc.cpp','src/routegen/route_map_gen_ground.inc.cpp','src/routegen/route_map_gen_houses.inc.cpp','src/routegen/route_map_gen_decor.inc.cpp','src/routegen/route_map_gen_mouths.inc.cpp','src/routegen/route_map_gen_build.inc.cpp','src/routegen/route_map_gen_extend.inc.cpp']
def test_no_local_shadows_gen_members():
    decl=re.compile(r"(?:bool|int|double|const auto|std::vector<[^>]+>)[ &*]+(mine|far_|decks|groups|told)\b|for \(int far_|, told =")
    for p in FILES:
        for i,l in enumerate(t(p).splitlines(),1):
            if p.endswith('route_map_gen.cpp') and i<1536 and ('decks;' in l or 'told;' in l): continue  # the members themselves
            assert not decl.search(l), (p,i,l)
def test_renamed_locals_present():
    all_s="\n".join(t(p) for p in FILES)
    for name in ['mine_photo','falloff','on_tile','shore_gap_m','layer_found','ring','photos_best','lots_it','bridge_decks','kind_of','ngroups','height_told','far_cluster','splines_it','own_cluster']:
        assert name in all_s, name
def test_members_untouched():
    s=t('src/routegen/route_map_gen.cpp')
    assert 'std::array<std::vector<ListedObject>, kObjectKinds> mine;' in s
    assert 'std::future<std::unique_ptr<Far>> far_;' in s
    assert 'std::vector<Deck> decks;' in s and 'std::deque<Group> groups;' in s and 'std::vector<Told> told;' in s
def test_c4702_uv_drag_explicit():
    s=t('src/app/detail/modules/mod_edit_test_mesh.inc.cpp')
    assert 'const std::function<void(bool, bool)> uv_drag' in s
def test_no_suppressions():
    for p in FILES+['src/app/detail/modules/mod_edit_test_mesh.inc.cpp']:
        s=t(p); assert '4458' not in s and '#pragma warning' not in s
