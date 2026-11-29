//
// Created by vojte on 29.11.2026.
//
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

// Pocatek vnitrniho ramu mapoveho pole na A4 na sirku (297 x 210 mm)
// Presne odpovida sablone povodi_235_Domousice.svg (160 x 160 mm)
constexpr double MAP_X0 = 25.20;
constexpr double MAP_Y0 = 24.90;
constexpr double MAP_W  = 160.00;
constexpr double MAP_H  = 160.00;

struct Pt {
    double x; // lokalni mm v ramci mapy (0..160)
    double y; // lokalni mm v ramci mapy (0..160)
};

struct DivideLine {
    std::string id;
    double width_mm;
    std::string dasharray;
    std::vector<Pt> pts;
};

// Prevede seznam kontrolnich bodu na hladkou kubickou Bezierovu krivku (Catmull-Rom) v souradnicich SVG (mm)
static std::string buildSmoothSvgPath(const std::vector<Pt>& pts, double tension = 0.45) {
    if (pts.size() < 2) return "";

    std::vector<Pt> ext;
    ext.reserve(pts.size() + 2);
    // Zrcadleni koncovych bodu pro prirozenou tecnu na zacatku a konci
    ext.push_back({2.0 * pts[0].x - pts[1].x, 2.0 * pts[0].y - pts[1].y});
    for (const auto& p : pts) ext.push_back(p);
    const size_t n = pts.size();
    ext.push_back({2.0 * pts[n - 1].x - pts[n - 2].x, 2.0 * pts[n - 1].y - pts[n - 2].y});

    std::ostringstream d;
    d << std::fixed << std::setprecision(2);
    d << "M " << (MAP_X0 + pts[0].x) << " " << (MAP_Y0 + pts[0].y);

    for (size_t i = 1; i + 2 < ext.size(); ++i) {
        const Pt& p0 = ext[i - 1];
        const Pt& p1 = ext[i];
        const Pt& p2 = ext[i + 1];
        const Pt& p3 = ext[i + 2];

        double c1x = MAP_X0 + p1.x + (p2.x - p0.x) * tension / 3.0;
        double c1y = MAP_Y0 + p1.y + (p2.y - p0.y) * tension / 3.0;
        double c2x = MAP_X0 + p2.x - (p3.x - p1.x) * tension / 3.0;
        double c2y = MAP_Y0 + p2.y - (p3.y - p1.y) * tension / 3.0;
        double ex  = MAP_X0 + p2.x;
        double ey  = MAP_Y0 + p2.y;

        d << " C " << c1x << " " << c1y << " " << c2x << " " << c2y << " " << ex << " " << ey;
    }
    return d.str();
}

int main(int argc, char* argv[]) {
    const std::string out_svg = (argc > 1) ? argv[1] : "rozvodnice_235.svg";

    // Styly presne odpovidajici legende a vzorniku v povodi_235_Domousice.svg:
    // III. rad: 0.70 mm, dash 2.91,1.46
    // IV.  rad: 0.48 mm, dash 2.83,1.57
    // V.   rad: 0.32 mm, dash 2.06,1.14
    const std::vector<DivideLine> divides = {
        // 1) III. rad: Hlavni rozvodnice stredem mapy (511 -> 489,8 -> 483,7 -> +481 Cihadlo -> 441 -> Podhora 459,4)
        {
            "rozvodnice-III-hlavni", 0.70, "2.91,1.46",
            {
                { 51.0, 160.0}, { 54.5, 152.0}, { 61.5, 141.0}, { 69.5, 130.0},
                { 72.5, 122.0}, { 76.5, 110.5}, { 82.5, 100.0}, { 84.2,  86.0},
                { 84.2,  74.0}, { 83.2,  64.1}, { 89.5,  57.5}, { 97.0,  47.0},
                { 99.5,  35.0}, {104.0,  24.5}, {109.5,  18.0}, {105.5,   8.5},
                {103.5,   0.0}
            }
        },
        // 2) IV. rad: Hasina vs. Lhotsky p. (pres +492 Filipov -> 419 -> V Labuti -> soutok 326)
        {
            "rozvodnice-IV-hasina-lhotsky", 0.48, "2.83,1.57",
            {
                {  0.0,  82.0}, { 12.2,  82.8}, { 22.0,  80.5}, { 32.5,  78.2},
                { 43.5,  75.5}, { 51.5,  68.5}, { 56.5,  55.0}, { 60.0,  41.5},
                { 63.8,  28.8}
            }
        },
        // 3) IV. rad: SZ roh (bezejmenny p. 1 vs. Hasina, pres 467 k 382)
        {
            "rozvodnice-IV-sz-roh", 0.48, "2.83,1.57",
            {
                {  0.0,  17.0}, { 11.5,  14.5}, { 19.5,  10.0}, { 20.5,   0.0}
            }
        },
        // 4) IV. rad: Vychodni hrbet za Klasterskym p. (521 -> +493 Babi hora -> 469 -> 460)
        {
            "rozvodnice-IV-vychod", 0.48, "2.83,1.57",
            {
                {100.0, 160.0}, {106.0, 152.0}, {115.0, 140.0}, {120.5, 126.5},
                {125.5, 115.0}, {129.4, 105.7}, {139.0,  88.0}, {147.0,  72.0},
                {150.5,  59.5}, {155.5,  42.0}, {160.0,  26.5}
            }
        },
        // 5) V. rad: Levy pritok Klasterskeho p. u Dolniho Rocova (jizni vetev)
        {
            "rozvodnice-V-dolni-rocov-jih", 0.32, "2.06,1.14",
            {
                {109.5,  18.0}, {121.0,  21.0}, {134.0,  20.0}, {144.0,  14.5}, {152.0,   9.0}
            }
        },
        // 6) V. rad: Levy pritok Klasterskeho p. u Dolniho Rocova (severni vetev)
        {
            "rozvodnice-V-dolni-rocov-sever", 0.32, "2.06,1.14",
            {
                {134.0,   0.0}, {144.0,   3.5}, {152.0,   9.0}
            }
        },
        // 7) V. rad: Pritok Lhotskeho p. u Filipova (severni vetev)
        {
            "rozvodnice-V-filipov-sever", 0.32, "2.06,1.14",
            {
                { 22.0,  80.5}, { 29.5,  87.5}, { 41.0,  89.5}, { 49.5,  91.5}, { 56.5,  94.0}
            }
        },
        // 8) V. rad: Pritok Lhotskeho p. u Filipova (jizni vetev)
        {
            "rozvodnice-V-filipov-jih", 0.32, "2.06,1.14",
            {
                { 20.0, 105.0}, { 34.0, 103.0}, { 46.5,  99.0}, { 56.5,  94.0}
            }
        },
        // 9) V. rad: Zapadni pritok u Lhoty pod Dzbanem (severni vetev)
        {
            "rozvodnice-V-lhota-zapad-sever", 0.32, "2.06,1.14",
            {
                {  0.0, 103.5}, { 11.0, 105.0}, { 20.0, 105.0}, { 27.5, 112.0}, { 33.5, 119.8}
            }
        },
        // 10) V. rad: Zapadni pritok u Lhoty pod Dzbanem (jizni vetev, pod tokem bez krizeni)
        {
            "rozvodnice-V-lhota-zapad-jih", 0.32, "2.06,1.14",
            {
                {  0.0, 129.0}, { 13.0, 127.0}, { 24.5, 125.0}, { 33.5, 119.8}
            }
        },
        // 11) V. rad: Jihozapadni pritok pres Lhotu pod Dzbanem (severni vetev)
        {
            "rozvodnice-V-lhota-jz-sever", 0.32, "2.06,1.14",
            {
                { 13.0, 127.0}, { 22.0, 128.5}, { 31.0, 130.5}
            }
        },
        // 12) V. rad: Jihozapadni pritok pres Lhotu pod Dzbanem (jizni vetev)
        {
            "rozvodnice-V-lhota-jz-jih", 0.32, "2.06,1.14",
            {
                { 14.5, 160.0}, { 20.5, 149.5}, { 27.0, 140.5}, { 29.5, 134.8}, { 31.0, 130.5}
            }
        }
    };

    std::ofstream svg(out_svg);
    if (!svg.is_open()) {
        std::cerr << "Chyba: nelze vytvorit soubor '" << out_svg << "'.\n";
        return 1;
    }

    svg << std::fixed << std::setprecision(2);
    svg << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    svg << "<svg xmlns=\"http://www.w3.org/2000/svg\"\n"
        << "     xmlns:inkscape=\"http://www.inkscape.org/namespaces/inkscape\"\n"
        << "     width=\"297mm\" height=\"210mm\" viewBox=\"0 0 297 210\">\n";
    svg << "  <defs>\n"
        << "    <clipPath id=\"clip-rozvodnice\">\n"
        << "      <rect x=\"" << MAP_X0 << "\" y=\"" << MAP_Y0
        << "\" width=\"" << MAP_W << "\" height=\"" << MAP_H << "\"/>\n"
        << "    </clipPath>\n"
        << "  </defs>\n";
    svg << "  <g id=\"layer-rozvodnice-import\" inkscape:groupmode=\"layer\" inkscape:label=\"03_rozvodnice\" "
        << "clip-path=\"url(#clip-rozvodnice)\">\n";

    for (const auto& div : divides) {
        svg << "    <path id=\"" << div.id << "\" fill=\"none\" stroke=\"#c81e1e\" "
            << "stroke-width=\"" << div.width_mm << "\" "
            << "stroke-dasharray=\"" << div.dasharray << "\" "
            << "stroke-linecap=\"butt\" stroke-linejoin=\"round\" "
            << "d=\"" << buildSmoothSvgPath(div.pts) << "\"/>\n";
    }

    svg << "  </g>\n";
    svg << "</svg>\n";
    svg.close();

    std::cout << "Hotovo! Vygenerovano " << divides.size() << " hladkych rozvodnic do: " << out_svg << "\n";
    std::cout << "Postup v Inkscape:\n"
              << "  1) Otevri " << out_svg << " v druhem okne Inkscape.\n"
              << "  2) Stiskni Ctrl+A a Ctrl+C.\n"
              << "  3) Prejdi do sve mapy, v panelu vrstev klikni na 03_rozvodnice a stiskni Ctrl+Alt+V (Vlozit na miste).\n";
    return 0;
}