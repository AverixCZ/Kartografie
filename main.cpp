#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

constexpr double PI = 3.14159265358979323846;
constexpr double DEG2RAD = PI / 180.0;

// Zadani AZJ_GSPLO_135V: R = 6371.1 km (Krasovskeho koule), meritko 1 : 100 000 000
constexpr double R_MM = 63.711;        // 6371.1 km / 100 000 000 = 63.711 mm
constexpr double LAM0 = 135.0;         // Stredni polednik 135 deg v. z. d.
constexpr double LON_MIN = 99.0;       // 135 - 36 deg
constexpr double LON_MAX = 171.0;      // 135 + 36 deg

// Format A3 na sirku (420 x 297 mm) a stred petilistku (pol jizni polokoule)
constexpr double PAGE_W = 420.0;
constexpr double PAGE_H = 297.0;
constexpr double CX = 192.0;           // Opticke vycentrovani petilistku na A3 (stred BBoxu = 209.75 mm)
constexpr double CY = 166.0;           // Ponechava prostor nahore uprostred pro hlavni nazev

struct GeoPt {
    double lon; // stupne v. z. d.
    double lat; // stupne s. z. s. (jizni sirka zaporna)
};

struct Pt2D {
    double x;
    double y;
};

struct LabelOffset {
    double dx;
    double dy;
};

struct ControlPoint {
    std::string label;
    double lat;
    double lon;
    LabelOffset offsets[5]; // Optimalizovane posuny popisku pro G, S, P, L, O (v mm)
};

struct SectorSpec {
    char code;
    std::string title;
    double az_start_deg;
    double az_end_deg;
    double az_mid_deg;
    double lat_clip; // -30 deg u gnomonicke projekce, 0 deg u ostatnich
};

// Polomer rho (v mm) od jizniho polu (lat <= 0, psi = 90 + lat)
double projectRho(char code, double lat_deg) {
    double psi = (90.0 + lat_deg) * DEG2RAD;
    switch (code) {
        case 'G': return R_MM * std::tan(psi);               // Gnomonicka projekce
        case 'S': return 2.0 * R_MM * std::tan(psi * 0.5);   // Stereograficka projekce
        case 'P': return R_MM * psi;                         // Postelovo zobrazeni
        case 'L': return 2.0 * R_MM * std::sin(psi * 0.5);   // Lambertovo zobrazeni
        case 'O': return R_MM * std::sin(psi);               // Ortograficka projekce
        default:  return 0.0;
    }
}

// Prevod geografickych souradnic (lon, lat) -> SVG souradnice (x, y) v mm
// Pri pohledu shora na jizni pol roste vychodni delka po smeru hodinovych rucicek (+(lon - LAM0))
Pt2D projectPoint(const SectorSpec& sec, double lon_deg, double lat_deg) {
    double rho = projectRho(sec.code, lat_deg);
    double az = (sec.az_mid_deg + (lon_deg - LAM0)) * DEG2RAD;
    return {CX + rho * std::sin(az), CY - rho * std::cos(az)};
}

// Zahusteni lomene cary v geografickych souradnicich (krok max 0.15 deg pro plynule krivky)
std::vector<GeoPt> densifyRing(const std::vector<GeoPt>& ring, double max_step_deg = 0.15) {
    std::vector<GeoPt> out;
    if (ring.empty()) return out;
    for (size_t i = 0; i < ring.size(); ++i) {
        GeoPt p0 = ring[i];
        GeoPt p1 = ring[(i + 1) % ring.size()];
        double dist = std::hypot(p1.lon - p0.lon, p1.lat - p0.lat);
        int steps = std::max(1, static_cast<int>(std::ceil(dist / max_step_deg)));
        for (int s = 0; s < steps; ++s) {
            double t = static_cast<double>(s) / steps;
            out.push_back({p0.lon + t * (p1.lon - p0.lon), p0.lat + t * (p1.lat - p0.lat)});
        }
    }
    out.push_back(out.front());
    return out;
}

// Orez obrysu na vyrez [LON_MIN, LON_MAX] x [-90, lat_max] jako otevrene linie
std::vector<std::vector<GeoPt>> clipRingToSector(const std::vector<GeoPt>& ring, double lat_max) {
    auto inside = [&](const GeoPt& p, int edge) -> bool {
        switch (edge) {
            case 0: return p.lon >= LON_MIN;
            case 1: return p.lon <= LON_MAX;
            case 2: return p.lat >= -90.0;
            case 3: return p.lat <= lat_max;
            default: return true;
        }
    };
    auto intersect = [&](const GeoPt& a, const GeoPt& b, int edge) -> GeoPt {
        double t = 0.0;
        if (edge == 0) t = (LON_MIN - a.lon) / (b.lon - a.lon);
        else if (edge == 1) t = (LON_MAX - a.lon) / (b.lon - a.lon);
        else if (edge == 2) t = (-90.0 - a.lat) / (b.lat - a.lat);
        else if (edge == 3) t = (lat_max - a.lat) / (b.lat - a.lat);
        return {a.lon + t * (b.lon - a.lon), a.lat + t * (b.lat - a.lat)};
    };

    std::vector<std::vector<GeoPt>> polylines;
    std::vector<GeoPt> current;

    for (size_t i = 0; i + 1 < ring.size(); ++i) {
        GeoPt p0 = ring[i];
        GeoPt p1 = ring[i + 1];
        bool ok = true;
        for (int e = 0; e < 4; ++e) {
            bool in0 = inside(p0, e);
            bool in1 = inside(p1, e);
            if (!in0 && !in1) { ok = false; break; }
            if (in0 != in1) {
                GeoPt mid = intersect(p0, p1, e);
                if (!in0) p0 = mid;
                else p1 = mid;
            }
        }
        if (ok) {
            if (current.empty()) {
                current.push_back(p0);
                current.push_back(p1);
            } else {
                double gap = std::hypot(current.back().lon - p0.lon, current.back().lat - p0.lat);
                if (gap < 1e-4) {
                    current.push_back(p1);
                } else {
                    polylines.push_back(current);
                    current = {p0, p1};
                }
            }
        } else if (!current.empty()) {
            polylines.push_back(current);
            current.clear();
        }
    }
    if (!current.empty()) polylines.push_back(current);
    return polylines;
}

// Presny vektorovy obrys pevninske Australie (Natural Earth 1:110m, bez Tasmanie)
std::vector<GeoPt> getNaturalEarthMainlandAustralia() {
    return {
        {126.148714, -32.215966}, {125.088623, -32.728751}, {124.221648, -32.959487}, {124.028947, -33.483847},
        {123.659667, -33.890179}, {122.811036, -33.914467}, {122.183064, -34.003402}, {121.299191, -33.821036},
        {120.580268, -33.930177}, {119.893695, -33.976065}, {119.298899, -34.509366}, {119.007341, -34.464149},
        {118.505718, -34.746819}, {118.024972, -35.064733}, {117.295507, -35.025459}, {116.625109, -35.025097},
        {115.564347, -34.386428}, {115.026809, -34.196517}, {115.048616, -33.623425}, {115.545123, -33.487258},
        {115.714674, -33.259572}, {115.679379, -32.900369}, {115.801645, -32.205062}, {115.689611, -31.612437},
        {115.160909, -30.601594}, {114.997043, -30.030725}, {115.040038, -29.461095}, {114.641974, -28.810231},
        {114.616498, -28.516399}, {114.173579, -28.118077}, {114.048884, -27.334765}, {113.477498, -26.543134},
        {113.338953, -26.116545}, {113.778358, -26.549025}, {113.440962, -25.621278}, {113.936901, -25.911235},
        {114.232852, -26.298446}, {114.216161, -25.786281}, {113.721255, -24.998939}, {113.625344, -24.683971},
        {113.393523, -24.384764}, {113.502044, -23.806350}, {113.706993, -23.560215}, {113.843418, -23.059987},
        {113.736552, -22.475475}, {114.149756, -21.755881}, {114.225307, -22.517488}, {114.647762, -21.829520},
        {115.460167, -21.495173}, {115.947373, -21.068688}, {116.711615, -20.701682}, {117.166316, -20.623599},
        {117.441545, -20.746899}, {118.229559, -20.374208}, {118.836085, -20.263311}, {118.987807, -20.044203},
        {119.252494, -19.952942}, {119.805225, -19.976506}, {120.856220, -19.683708}, {121.399856, -19.239756},
        {121.655138, -18.705318}, {122.241665, -18.197649}, {122.286624, -17.798603}, {122.312772, -17.254967},
        {123.012574, -16.405200}, {123.433789, -17.268558}, {123.859345, -17.069035}, {123.503242, -16.596506},
        {123.817073, -16.111316}, {124.258287, -16.327944}, {124.379726, -15.567060}, {124.926153, -15.075100},
        {125.167275, -14.680396}, {125.670087, -14.510070}, {125.685796, -14.230656}, {126.125149, -14.347341},
        {126.142823, -14.095987}, {126.582589, -13.952791}, {127.065867, -13.817968}, {127.804633, -14.276906},
        {128.359690, -14.869170}, {128.985543, -14.875991}, {129.621473, -14.969784}, {129.409600, -14.420670},
        {129.888641, -13.618703}, {130.339466, -13.357376}, {130.183506, -13.107520}, {130.617795, -12.536392},
        {131.223495, -12.183649}, {131.735091, -12.302453}, {132.575298, -12.114041}, {132.557212, -11.603012},
        {131.824698, -11.273782}, {132.357224, -11.128519}, {133.019561, -11.376411}, {133.550846, -11.786515},
        {134.393068, -12.042365}, {134.678632, -11.941183}, {135.298491, -12.248606}, {135.882693, -11.962267},
        {136.258381, -12.049342}, {136.492475, -11.857209}, {136.951620, -12.351959}, {136.685125, -12.887223},
        {136.305407, -13.291230}, {135.961758, -13.324509}, {136.077617, -13.724278}, {135.783836, -14.223989},
        {135.428664, -14.715432}, {135.500184, -14.997741}, {136.295175, -15.550265}, {137.065360, -15.870762},
        {137.580471, -16.215082}, {138.303217, -16.807604}, {138.585164, -16.806622}, {139.108543, -17.062679},
        {139.260575, -17.371601}, {140.215245, -17.710805}, {140.875463, -17.369069}, {141.071110, -16.832047},
        {141.274095, -16.388870}, {141.398222, -15.840532}, {141.702183, -15.044921}, {141.563380, -14.561333},
        {141.635520, -14.270395}, {141.519869, -13.698078}, {141.650920, -12.944688}, {141.842691, -12.741548},
        {141.686990, -12.407614}, {141.928629, -11.877466}, {142.118488, -11.328042}, {142.143706, -11.042737},
        {142.515260, -10.668186}, {142.797310, -11.157355}, {142.866763, -11.784707}, {143.115947, -11.905630},
        {143.158632, -12.325656}, {143.522124, -12.834358}, {143.597158, -13.400422}, {143.561811, -13.763656},
        {143.922099, -14.548311}, {144.563714, -14.171176}, {144.894908, -14.594458}, {145.374724, -14.984976},
        {145.271991, -15.428205}, {145.485260, -16.285672}, {145.637033, -16.784918}, {145.888904, -16.906926},
        {146.160309, -17.761655}, {146.063674, -18.280073}, {146.387478, -18.958274}, {147.471082, -19.480723},
        {148.177602, -19.955939}, {148.848414, -20.391210}, {148.717465, -20.633469}, {149.289420, -21.260511},
        {149.678337, -22.342512}, {150.077382, -22.122784}, {150.482939, -22.556142}, {150.727265, -22.402405},
        {150.899554, -23.462237}, {151.609175, -24.076256}, {152.073540, -24.457887}, {152.855197, -25.267501},
        {153.136162, -26.071173}, {153.161949, -26.641319}, {153.092909, -27.260300}, {153.569469, -28.110067},
        {153.512108, -28.995077}, {153.339095, -29.458202}, {153.069241, -30.350240}, {153.089602, -30.923642},
        {152.891578, -31.640446}, {152.450002, -32.550003}, {151.709117, -33.041342}, {151.343972, -33.816023},
        {151.010555, -34.310360}, {150.714139, -35.173460}, {150.328220, -35.671879}, {150.075212, -36.420206},
        {149.946124, -37.109052}, {149.997284, -37.425261}, {149.423882, -37.772681}, {148.304622, -37.809061},
        {147.381733, -38.219217}, {146.922123, -38.606532}, {146.317922, -39.035757}, {145.489652, -38.593768},
        {144.876976, -38.417448}, {145.032212, -37.896188}, {144.485682, -38.085324}, {143.609974, -38.809465},
        {142.745427, -38.538268}, {142.178330, -38.380034}, {141.606582, -38.308514}, {140.638579, -38.019333},
        {139.992158, -37.402936}, {139.806588, -36.643603}, {139.574148, -36.138362}, {139.082808, -35.732754},
        {138.120748, -35.612296}, {138.449462, -35.127261}, {138.207564, -34.384723}, {137.719170, -35.076825},
        {136.829406, -35.260535}, {137.352371, -34.707339}, {137.503886, -34.130268}, {137.890116, -33.640479},
        {137.810328, -32.900007}, {136.996837, -33.752771}, {136.372069, -34.094766}, {135.989043, -34.890118},
        {135.208213, -34.478670}, {135.239218, -33.947953}, {134.613417, -33.222778}, {134.085904, -32.848072},
        {134.273903, -32.617234}, {132.990777, -32.011224}, {132.288081, -31.982647}, {131.326331, -31.495803},
        {129.535794, -31.590423}, {128.240938, -31.948489}, {127.102867, -32.282267}, {126.148714, -32.215966},
    };
}

int main() {
    const std::string out_file = "AZJ_GSPLO_135V.svg";
    auto aus_raw = getNaturalEarthMainlandAustralia();
    auto aus_dense = densifyRing(aus_raw, 0.15);

    // Poradi GSPLO od 12. hodiny po smeru hodinovych rucicek
    std::vector<SectorSpec> sectors = {
        {'G', "gnómonická projekce",      0.0,  72.0,  36.0, -30.0},
        {'S', "stereografická projekce", 72.0, 144.0, 108.0,   0.0},
        {'P', "Postelovo zobrazení",    144.0, 216.0, 180.0,   0.0},
        {'L', "Lambertovo zobrazení",   216.0, 288.0, 252.0,   0.0},
        {'O', "ortografická projekce",  288.0, 360.0, 324.0,   0.0}
    };

    // Kontrolni body pro AZJ ze zadani (zobrazeni_obrys_body.pdf)
    // Posuny popisku (dx, dy) jsou ladene zvlast pro kazdy z 5 vyrezu [G, S, P, L, O]
    std::vector<ControlPoint> ctrl_pts = {
        {"A", -28.634, 153.638, {{ 0.0,  0.0}, { 2.0,  2.6}, {-3.4, -1.0}, { 1.8, -1.5}, { 2.0,  2.2}}},
        {"B", -10.688, 142.531, {{ 0.0,  0.0}, { 2.0, -1.4}, { 1.8, -1.6}, { 1.8,  2.6}, {-3.2,  2.4}}},
        {"C", -34.375, 115.136, {{-3.5, -1.2}, {-3.2, -1.4}, { 2.0, -1.2}, { 2.0,  2.5}, {-3.4,  2.2}}},
        {"D", -16.359, 123.039, {{ 0.0,  0.0}, { 1.8, -1.6}, { 1.8, -1.5}, { 1.8, -1.4}, {-3.3, -1.2}}},
        {"E", -32.235, 133.823, {{-3.2,  3.2}, {-3.2, -1.4}, {-3.2, -1.4}, { 1.8,  2.6}, { 1.8,  2.5}}}
    };

    std::ofstream svg(out_file);
    svg << std::fixed << std::setprecision(4);

    // Hlavicka SVG 1:1 A3 na sirku (420 mm x 297 mm)
    svg << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    svg << "<svg xmlns=\"http://www.w3.org/2000/svg\" "
        << "xmlns:xlink=\"http://www.w3.org/1999/xlink\" "
        << "width=\"420mm\" height=\"297mm\" viewBox=\"0 0 420 297\">\n";
    svg << "<rect x=\"0\" y=\"0\" width=\"420\" height=\"297\" fill=\"#ffffff\"/>\n";

    // Definice soustrednych kruhovych oblouku pro ohnute popisy jednotlivych zobrazeni (oprava LZP)
    double rho_stereo_eq_def = projectRho('S', 0.0); // 127.4220 mm
    svg << "<defs>\n";
    for (const auto& sec : sectors) {
        double rho_outer = (sec.code == 'G') ? rho_stereo_eq_def : projectRho(sec.code, 0.0);
        bool bottom_half = (sec.az_mid_deg > 90.0 && sec.az_mid_deg < 270.0);
        // Pro horni polovinu (G, O) lezi baseline 4.5 mm vne okraje, pro dolni (S, P, L) o vysku pisma dale (+7.5 mm)
        double rho_arc = rho_outer + (bottom_half ? 7.5 : 4.5);
        // Sirsi oblouk nez vyrez (+-45 deg od osy) zabrani oriznuti textu u mensich vyrezu (napr. O)
        double a_ccw = (sec.az_mid_deg - 45.0) * DEG2RAD;
        double a_cw  = (sec.az_mid_deg + 45.0) * DEG2RAD;
        double x_start, y_start, x_end, y_end;
        int sweep;
        if (!bottom_half) {
            // Horni polokruh: cte se po smeru hodinovych rucicek (zleva doprava)
            x_start = CX + rho_arc * std::sin(a_ccw);
            y_start = CY - rho_arc * std::cos(a_ccw);
            x_end   = CX + rho_arc * std::sin(a_cw);
            y_end   = CY - rho_arc * std::cos(a_cw);
            sweep = 1;
        } else {
            // Dolni polokruh: cte se proti smeru hodinovych rucicek (hlavicky pismen k polu, ne vzhuru nohama)
            x_start = CX + rho_arc * std::sin(a_cw);
            y_start = CY - rho_arc * std::cos(a_cw);
            x_end   = CX + rho_arc * std::sin(a_ccw);
            y_end   = CY - rho_arc * std::cos(a_ccw);
            sweep = 0;
        }
        svg << "  <path id=\"label-arc-" << sec.code << "\" d=\"M "
            << x_start << " " << y_start << " A " << rho_arc << " " << rho_arc
            << " 0 0 " << sweep << " " << x_end << " " << y_end << "\"/>\n";
    }
    svg << "</defs>\n";

    // =========================================================================
    // 1. VRSTVA: Tenka cervena linie obrysu Australie (bez Tasmanie)
    // =========================================================================
    svg << "<g id=\"layer-coastline\" stroke=\"#d61a1a\" stroke-width=\"0.25\" "
        << "fill=\"none\" stroke-linejoin=\"round\" stroke-linecap=\"round\">\n";
    for (const auto& sec : sectors) {
        auto clipped_lines = clipRingToSector(aus_dense, sec.lat_clip);
        for (const auto& line : clipped_lines) {
            if (line.size() < 2) continue;
            svg << "  <path d=\"";
            for (size_t i = 0; i < line.size(); ++i) {
                Pt2D p = projectPoint(sec, line[i].lon, line[i].lat);
                svg << (i == 0 ? "M " : " L ") << p.x << " " << p.y;
            }
            svg << "\"/>\n";
        }
    }
    svg << "</g>\n";

    // =========================================================================
    // 2. VRSTVA: Zemepisna sit (prekryva cervenou linii obrysu)
    // =========================================================================
    svg << "<g id=\"layer-graticule\" stroke=\"#000000\" stroke-width=\"0.20\" fill=\"none\">\n";
    double rho_stereo_eq = projectRho('S', 0.0); // 2 * R_MM = 127.4220 mm

    for (const auto& sec : sectors) {
        double a0 = sec.az_start_deg * DEG2RAD;
        double a1 = sec.az_end_deg * DEG2RAD;

        // Rovnobezky po 10 deg (-80 deg az -30 deg u G, resp. 0 deg u S, P, L, O)
        int lat_top = static_cast<int>(sec.lat_clip);
        for (int lat = -80; lat <= lat_top; lat += 10) {
            double rho = projectRho(sec.code, static_cast<double>(lat));
            double x0 = CX + rho * std::sin(a0);
            double y0 = CY - rho * std::cos(a0);
            double x1 = CX + rho * std::sin(a1);
            double y1 = CY - rho * std::cos(a1);
            svg << "  <path d=\"M " << x0 << " " << y0
                << " A " << rho << " " << rho << " 0 0 1 " << x1 << " " << y1 << "\"/>\n";
        }

        // Poledniky po 9 deg (99, 108, 117, 126, 135, 144, 153, 162, 171 deg v. z. d.)
        double rho_outer = (sec.code == 'G') ? rho_stereo_eq : projectRho(sec.code, 0.0);
        double rho_80 = projectRho(sec.code, -80.0);

        for (int k = -4; k <= 4; ++k) {
            double lon = LAM0 + k * 9.0;
            double az = (sec.az_mid_deg + (lon - LAM0)) * DEG2RAD;
            // Uvnitr 80. rovnobezky ponechat pouze hranicni poledniky vyrezu (k = -4, +4)
            double rho_inner = (k == -4 || k == 4) ? 0.0 : rho_80;
            double x0 = CX + rho_inner * std::sin(az);
            double y0 = CY - rho_inner * std::cos(az);
            double x1 = CX + rho_outer * std::sin(az);
            double y1 = CY - rho_outer * std::cos(az);
            svg << "  <line x1=\"" << x0 << "\" y1=\"" << y0
                << "\" x2=\"" << x1 << "\" y2=\"" << y1 << "\"/>\n";
        }
    }
    svg << "</g>\n";

    // =========================================================================
    // 3. VRSTVA: Bile masky prerusujici sit i obrys kolem tecek (d=2mm) a pismen
    // =========================================================================
    svg << "<g id=\"layer-masks\" fill=\"#ffffff\" stroke=\"none\">\n";
    for (size_t s = 0; s < sectors.size(); ++s) {
        const auto& sec = sectors[s];
        for (const auto& cp : ctrl_pts) {
            if (cp.lat > sec.lat_clip + 1e-6) continue;
            Pt2D p = projectPoint(sec, cp.lon, cp.lat);
            // Kruhova maska kolem cerne tecky (r = 1.65 mm -> cista mezera 0.65 mm)
            svg << "  <circle cx=\"" << p.x << "\" cy=\"" << p.y << "\" r=\"1.65\"/>\n";
            // Zaoblena maska primo kolem pismene
            double lx = p.x + cp.offsets[s].dx;
            double ly = p.y + cp.offsets[s].dy;
            svg << "  <rect x=\"" << (lx - 0.45) << "\" y=\"" << (ly - 2.45)
                << "\" width=\"2.9\" height=\"3.0\" rx=\"0.8\"/>\n";
        }
    }
    svg << "</g>\n";

    // =========================================================================
    // 4. VRSTVA: Cerne tecky (d = 2 mm), popisky bodu, nazvy zobrazeni, titul, meritko, tiraz
    // =========================================================================
    svg << "<g id=\"layer-annotations\" fill=\"#000000\" font-family=\"Arial, Helvetica, sans-serif\">\n";
    for (size_t s = 0; s < sectors.size(); ++s) {
        const auto& sec = sectors[s];
        for (const auto& cp : ctrl_pts) {
            if (cp.lat > sec.lat_clip + 1e-6) continue;
            Pt2D p = projectPoint(sec, cp.lon, cp.lat);
            svg << "  <circle cx=\"" << p.x << "\" cy=\"" << p.y << "\" r=\"1.0\"/>\n";
            svg << "  <text x=\"" << (p.x + cp.offsets[s].dx) << "\" y=\"" << (p.y + cp.offsets[s].dy)
                << "\" font-size=\"3.1\" font-weight=\"bold\">" << cp.label << "</text>\n";
        }
    }

    // Popisy jednotlivych zobrazeni ohnute presne podel kruhovych oblouku vyrezu (oprava LZP)
    for (const auto& sec : sectors) {
        svg << "  <text font-size=\"4.0\">"
            << "<textPath xlink:href=\"#label-arc-" << sec.code
            << "\" href=\"#label-arc-" << sec.code
            << "\" startOffset=\"50%\" text-anchor=\"middle\">"
            << sec.title << "</textPath></text>\n";
    }

    // Hlavni nazev a podtitul (zvetseno podle pripominky "vetsi", stale s cistym odstupem od site)
    svg << "  <text x=\"210.0\" y=\"17.5\" font-size=\"9.6\" font-weight=\"bold\" text-anchor=\"middle\">"
        << "AZIMUTÁLNÍ ZOBRAZENÍ</text>\n";
    svg << "  <text x=\"210.0\" y=\"26.0\" font-size=\"5.6\" text-anchor=\"middle\">"
        << "v normální poloze, střední poledník 135° v. z. d.</text>\n";

    // Graficke a ciselne meritko (oprava LD, LDe, ZCS a stejne velke pismo):
    // - dekadicky rozsah 0 az 5 000 km = 50.000 mm pri 1 : 100 000 000
    // - deleni po 1 000 km (5 dilku po 10.000 mm, vsechny rysky nahoru)
    // - cisla "0" a "5 000" vycentrovana presne na stred krajnich rysek, jednotka "km" vpravo za cislem
    // - graficke i ciselne meritko maji naprosto stejne velke pismo (3.8 mm)
    double sx = 22.0;
    double sy = 266.0;
    svg << "  <g stroke=\"#000000\" stroke-width=\"0.25\" stroke-linecap=\"square\">\n";
    svg << "    <line x1=\"" << sx << "\" y1=\"" << sy << "\" x2=\"" << (sx + 50.0) << "\" y2=\"" << sy << "\"/>\n";
    for (int i = 0; i <= 5; ++i) {
        double tx = sx + i * 10.0;
        double th = (i == 0 || i == 5) ? 2.2 : 1.3;
        svg << "    <line x1=\"" << tx << "\" y1=\"" << (sy - th) << "\" x2=\"" << tx << "\" y2=\"" << sy << "\"/>\n";
    }
    svg << "  </g>\n";
    svg << "  <text x=\"" << sx << "\" y=\"" << (sy - 3.2) << "\" font-size=\"3.8\" text-anchor=\"middle\">0</text>\n";
    svg << "  <text x=\"" << (sx + 50.0) << "\" y=\"" << (sy - 3.2) << "\" font-size=\"3.8\" text-anchor=\"middle\">5 000</text>\n";
    svg << "  <text x=\"" << (sx + 55.8) << "\" y=\"" << (sy - 3.2) << "\" font-size=\"3.8\" text-anchor=\"start\">km</text>\n";
    svg << "  <text x=\"" << (sx + 25.0) << "\" y=\"" << (sy + 5.2) << "\" font-size=\"3.8\" text-anchor=\"middle\">1 : 100 000 000</text>\n";

    // Tiraz vpravo dole
    svg << "  <text x=\"398.0\" y=\"268.0\" font-size=\"4.2\" text-anchor=\"end\">Vojtěch KUČERA</text>\n";
    svg << "  <text x=\"398.0\" y=\"274.0\" font-size=\"4.2\" text-anchor=\"end\">Praha 2026</text>\n";

    svg << "</g>\n";
    svg << "</svg>\n";
    svg.close();

    std::cout << "Vygenerovano: " << out_file << " (420 x 297 mm, R = 6371.1 km, 1 : 100 000 000)\n";
    return 0;
}
