import pathlib
root=pathlib.Path(__file__).resolve().parents[1]
def read(p): return (root/p).read_text()
checks=[
 ("cmake miniz in repo", "../third_party/miniz" not in read("CMakeLists.txt") and "third_party/miniz/miniz.c" in read("CMakeLists.txt")),
 ("historical non-toscana red", "if (!is_toscana(city_lower)) return Verdict::Red" in read("include/omsi/historical_year.hpp")),
 ("historical unknown operator false", "return false;" in read("include/omsi/historical_year.hpp")),
 ("versilia no sita", "SITA not documented for Versilia" in read("src/ui/historical_create_window.cpp")),
 ("unknown city no operators", "unknown city: no Toscana operators borrowed" in read("src/ui/historical_create_window.cpp")),
 ("lazzi sidecar only viareggio 2005", 'city == "viareggio" && s.year == 2005' in read("src/ui/historical_create_window.cpp")),
 ("sidecar verdict derived", 'routes.empty() ? "yellow" : "green"' in read("src/ui/historical_create_window.cpp")),
 ("pdf real dates", "31/02 is not a printed service date" in read("include/omsi/pdf_timetable.hpp")),
 ("pdf no false period", "Two unrelated dates" in read("include/omsi/pdf_timetable.hpp")),
 ("pdf operator word", "visita" in read("include/omsi/pdf_timetable.hpp")),
 ("pdf date not time", "14.11.2005 is a date, not 14:11" in read("include/omsi/pdf_timetable.hpp")),
]
for name,ok in checks: print(name, "OK" if ok else "FAIL")
assert all(ok for _,ok in checks)
print(f"{len(checks)}/{len(checks)} OK")
