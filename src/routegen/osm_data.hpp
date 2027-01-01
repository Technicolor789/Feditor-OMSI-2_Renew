#pragma once
// OpenStreetMap / GTFS reading for the route map generator (route_map_gen.hpp).
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "omsi/route_map_gen.hpp"

namespace omsi::routegen {

using Tags = std::vector<std::pair<std::string, std::string>>;
[[nodiscard]] const std::string& tag(const Tags& t, const char* k); // "" when missing

struct ONode {
    double lat = 0, lon = 0;
    Tags tags;
};
struct OWay {
    std::int64_t id = 0;
    std::vector<std::int64_t> nodes;
    Tags tags;
};
struct OMember {
    char type = 'w'; // n w r
    std::int64_t ref = 0;
    std::string role;
};
struct ORelation {
    std::int64_t id = 0;
    std::vector<OMember> members;
    Tags tags;
};
struct OsmData {
    std::unordered_map<std::int64_t, ONode> nodes;
    std::unordered_map<std::int64_t, OWay> ways;
    std::unordered_map<std::int64_t, ORelation> rels;
};
struct Box {
    double s = 0, w = 0, n = 0, e = 0;
};

// Adds a reply's elements (Overpass / OSM API JSON) to `d`. False: not a valid reply.
bool parse_osm_json(const std::string& text, OsmData& d);
// One Overpass query, tried on several servers with growing pauses. "" + err when none answered.
// What was downloaded and kept: old enough to be asked for again (ten days, or since ask_osm_again()).
[[nodiscard]] bool osm_stale(const std::filesystem::path& kept);
void ask_osm_again();
[[nodiscard]] std::string overpass(const std::string& query, std::string& err, const Job* job, int rounds = 4);
// "" while some query server may be asked. When all of them asked to be left alone: until what time, to show.
[[nodiscard]] std::string servers_rest();
// Epoch second when the first resting server may be asked again; 0: one may be asked now.
[[nodiscard]] long long servers_rest_until();
// The answers to searches (a city, a line) are kept in this folder.
void keep_answers_in(const std::filesystem::path& dir);
// overpass() for something being waited for: several servers at a time, answers kept a week.
[[nodiscard]] std::string overpass_quick(const std::string& query, std::string& err);
// A route relation with its ways and nodes (OpenStreetMap API, Overpass as the spare).
[[nodiscard]] bool fetch_relation(std::int64_t id, OsmData& d, std::string& err, const Job* job);
// Streets, buildings, trees, water... inside the boxes. cache: reply files kept there.
[[nodiscard]] bool fetch_features(const std::vector<Box>& boxes, OsmData& d, const std::filesystem::path& cache,
                                  std::string& err, Job& job, const std::function<void(int, int)>& progress);

// The places a city's name may mean (one per country and region, the best known first).
struct CityHit {
    std::string name; // "Córdoba, Argentina"
    double s = 0, w = 0, n = 0, e = 0;
    std::string cc;   // "AR"
    std::string country;
    double lat = 0, lon = 0; // its middle
};
// cc: only in that country ("" any)
[[nodiscard]] std::vector<CityHit> find_cities(const std::string& city, std::string& err, const std::string& cc = {});
[[nodiscard]] std::vector<LineVariant> search_lines(const CityHit& city, const std::string& line, std::string& err);
// gone: the ones withdrawn from the catalogue instead (old_lines.hpp).
[[nodiscard]] std::vector<Feed> find_feeds(const CityHit& city, const std::filesystem::path& cache, std::string& err, bool gone = false);
// A line as the list of its country has it (line_index.hpp).
struct IndexLine {
    std::string ref, name, op, zone; // "60C", "Barracas - Est. Vicente Lopez", its company, where it is
    // Renew (Ovi 2026-12-29, linea 175 NeTEx): the exact GTFS route_id/agency_id
    // from the index, so ways_of finds the line even when the converted NeTEx
    // agency name or long name is written differently in the file.
    std::string route_id, agency_id;
};
// near: only that city's, where the file covers more (null: all of them). of: only that line, the way it goes most first.
// Renew (Ovi, 2026-12-29): "Link al gtfs.zip oppure link al .PDF degli orari completi oppure
// orari singola fermata". A pasted https URL is read inside the app, never handed to the
// browser: a direct GTFS .zip is downloaded to the cache and previewed (agency, routes, stops,
// trips, feed period); a direct timetable PDF (complete or single stop) is downloaded too. An
// operator/comune site with no direct file (e.g. Autoguidovie) is understood by a bounded
// same-domain crawl of its orari/linee/fermate/palina pages, classifying what it finds as
// GTFS zip, complete-timetable PDF or single-stop PDF for the user to pick. Importing the
// previewed zip into the line search happens only on the user's explicit OK in the UI.
struct PortalResource {
    std::string url, label, kind; // kind: "gtfs_zip", "pdf_completi", "pdf_fermata" or "netex"
};
struct GtfsUrlPreview {
    std::filesystem::path file; // cached .zip (or .pdf) on disk, empty when only resources were found
    std::string source_url, agency, period, error;
    std::vector<std::string> sample_routes; // first route names, for the preview
    std::vector<PortalResource> resources;  // links found on a portal page
    std::uint64_t bytes = 0;
    int routes = 0, stops = 0, trips = 0;
    int pages_scanned = 0; // site pages read by the bounded same-domain crawl
    bool is_pdf = false;
    bool is_netex = false; // converted NeTEx: file is the internal GTFS zip
    int operators = 0;
    std::string notes; // honest conversion limits, Italian
    // PDF preview payload: the sidecar is written only on the user's import
    // OK (import_pdf_sidecar), never silently during preview.
    std::string pdf_kind, pdf_text;
    std::vector<std::string> pdf_codes, pdf_times;
    bool pdf_imported = false;
    // Printed-period facts (pdf_timetable.hpp): green only when the
    // period printed in the PDF covers the chosen year; no period =
    // yellow (proves nothing), wrong period = red, never relabelled.
    std::string pdf_operator, pdf_printed_period;
    int pdf_period_from_year = 0, pdf_period_to_year = 0;
    bool pdf_period_anomaly = false;
    std::vector<std::string> pdf_rows; // timetable rows: stop text + times
};
// Blocking (call it on a worker thread). progress receives bytes downloaded so far.
[[nodiscard]] GtfsUrlPreview preview_gtfs_url(const std::string& url, const std::filesystem::path& cache,
                                              const std::shared_ptr<std::atomic<std::uint64_t>>& progress);
// A NeTEx .xml/.xml.gz file already on disk: converted to internal GTFS and previewed.
[[nodiscard]] GtfsUrlPreview preview_netex_path(const std::filesystem::path& input,
                                                const std::filesystem::path& cache);
// A timetable PDF already on disk (complete or single stop): text extracted
// inside the app, preview + sidecar .txt/.json next to the cached PDF.
[[nodiscard]] GtfsUrlPreview preview_pdf_path(const std::filesystem::path& input,
                                              const std::filesystem::path& cache);
// Write the previewed PDF sidecar .txt/.json next to the cached PDF. This is
// the import step: call only on the user's explicit OK. False + err on failure.
[[nodiscard]] bool import_pdf_sidecar(GtfsUrlPreview& preview, std::string& err);

[[nodiscard]] std::vector<LineVariant> search_gtfs(const std::filesystem::path& zip, const std::string& line, const CityHit* near_, std::string& err, const IndexLine* of = nullptr);
// Everything there is about a line in a city: the files of all its agencies (GTFS, fetched when they are not here yet) and
// OpenStreetMap, at the same time. The lines come into `lines` as they are found.
struct Sweep {
    std::mutex mu; // of what follows
    std::vector<LineVariant> lines;
    std::string now, error; // the agency being fetched; what went wrong
    int done = 0, total = 0;
    int version = 0;
    std::atomic<std::uint64_t> bytes{0};
    std::atomic<bool> stop{false};
};
// want: not OpenStreetMap's, and no further than where these ones are found (see official_of).
void search_everywhere(const CityHit& city, const std::string& line, const std::filesystem::path& gtfs_cache, const std::shared_ptr<Sweep>& s,
                       const std::vector<LineVariant>* want = nullptr);
// Every line of the world with that number (OpenStreetMap); with cc one country's, its branches too, by name as well: into `s`, first the lines and then,
// bit by bit, the town and country of each (LineVariant::place, cc). One request at a time, the answers kept on disk.
void search_world(const std::string& line, const std::string& cc, const std::shared_ptr<Sweep>& s);
// The same ways in the files of their city's agencies, which have their timetable too. None: not found there. Blocking.
[[nodiscard]] std::vector<LineVariant> find_official(std::vector<LineVariant> osm, const std::filesystem::path& gtfs_cache, const std::shared_ptr<Sweep>& s);
// Which of the lines found are those ways of OpenStreetMap.
[[nodiscard]] std::vector<LineVariant> official_of(const std::vector<LineVariant>& found, const std::vector<LineVariant>& osm);
// The line a pasted OpenStreetMap link (or its number) stands for, with its town and country. No ref and no name: err.
[[nodiscard]] LineVariant line_of_link(const std::string& link, std::string& err);
[[nodiscard]] std::string plain_text(const std::string& s); // small letters with no accents, to compare
// "AR" -> "Argentina", in the editor's language.
[[nodiscard]] std::string country_name(const std::string& cc);
[[nodiscard]] const std::vector<std::string>& country_codes(); // every one there is
// How well a line fits what was typed ("8a", "505 r4"): 0 the very one, 1 a branch of it, 2 its name says that branch,
// 3 only its number is the same, 9 not at all.
[[nodiscard]] int line_rank(const LineVariant& v, const std::string& line);
// A pasted OpenStreetMap relation (its link or number); 0: it is not one.
[[nodiscard]] std::int64_t pasted_relation(const std::string& s);

struct GtfsStop {
    std::string name;
    double lat = 0, lon = 0;
    int at = -1; // seconds since the first one (-1 not known)
    std::string bay; // the platform_code of its place in a station ("" none)
};
struct GtfsTrip {
    std::vector<std::pair<double, double>> shape; // lat, lon
    std::vector<GtfsStop> stops;
    bool drawn = false; // its file has the way it goes (else shape is straight from stop to stop)
};
// The bus lines of a GTFS file that run at least `least` metres over the places `here` says yes to: each one's usual way
// per direction (no stops), one entry for every stretch there; the longest first.
struct GtfsNear {
    std::string ref, name, to;
    std::vector<std::pair<double, double>> shape;
    std::filesystem::path zip;
    std::string trip;             // one that runs it, for its departures (gtfs_times)
    double before = 0, whole = 0; // metres of its way before this stretch, and of all of it
    double metres = 0;
};
[[nodiscard]] std::vector<GtfsNear> gtfs_near(const std::filesystem::path& zip, const std::function<bool(double, double)>& here, double least);
[[nodiscard]] bool gtfs_trip(const std::filesystem::path& zip, const std::string& trip_id, GtfsTrip& out, std::string& err);
[[nodiscard]] std::vector<std::filesystem::path> gtfs_files(const Options& o); // every one its lines and the ones nearby come from
[[nodiscard]] std::vector<GtfsNear> gtfs_near(const Options& o, const std::function<bool(double, double)>& here, double least);
// The way along the streets from stop to stop (lat, lon), for the agencies that give their stops and not the way between them
// (all of Great Britain, all of Switzerland). ref: the line's number. left_hand: 1 yes, 0 no, -1 not known.
[[nodiscard]] std::vector<std::pair<double, double>> way_by_stops(const OsmData& d, const std::vector<std::pair<double, double>>& stops, int left_hand, const std::string& ref);
// How a bus may drive a street: 0 both ways, 1 only along its nodes, -1 only against them.
[[nodiscard]] int one_way_of(const Tags& t);
[[nodiscard]] int left_hand_in(const std::string& cc); // does one drive on the left there: 1 yes, 0 no, -1 not known
[[nodiscard]] bool line_trip(const Options& o, const LineVariant& v, GtfsTrip& out, std::string& err); // of a GTFS line or a place

} // namespace omsi::routegen
