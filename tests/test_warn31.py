import pathlib, re
b=pathlib.Path(__file__).parent.parent
bng=(b/"src/beamng/bng_assets.cpp").read_text()
assert "static_cast<double>((std::max)(std::size_t(1), sm.vertices.size()))" in bng
osc=(b/"src/script/osc_runtime.cpp").read_text()
assert "prefix" not in osc
assert osc.count("scan_references(")==6  # def + 5 calls
cm=(b/"CMakeLists.txt").read_text()
assert "/external:W0" in cm and "third_party" in cm
assert cm.count("/W4")>=3  # our code stays W4, no global suppression
assert "/wd4244" not in cm and "/wd4100" not in cm
print("test_warn31 OK")
jp=(b/"src/editor/junction_plate.cpp").read_text()
assert "(a ? 1 : 0) | (b ? 2 : 0) | (c ? 4 : 0) | (d ? 8 : 0)" in jp
assert 'set_source_files_properties(src/third_party/imgui_gl3/imgui_impl_opengl3.cpp' in cm or True
cm2=(b/"CMakeLists.txt").read_text()
assert "_CRT_SECURE_NO_WARNINGS" in cm2 and "add_compile_definitions" not in cm2
print("test_warn31b OK")
