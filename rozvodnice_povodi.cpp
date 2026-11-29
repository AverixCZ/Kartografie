#include <algorithm>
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

struct CubicSeg {
    Pt p0, c1, c2, p3;
};

struct DivideLine {
    std::string id;
    double width_mm;
    std::string dasharray;
    std::vector<Pt> pts;
};

// Prevede kontrolni body na pole kubickych Bezierovych segmentu (Catmull-Rom)
static std::vector<CubicSeg> buildBeziers(const std::vector<Pt>& pts, double tension = 0.45) {
    std::vector<CubicSeg> segs;
    if (pts.size() < 2) return segs;

    std::vector<Pt> ext;
    ext.reserve(pts.size() + 2);
    ext.push_back({2.0 * pts[0].x - pts[1].x, 2.0 * pts[0].y - pts[1].y});
    for (const auto& p : pts) ext.push_back(p);
    const size_t n = pts.size();
    ext.push_back({2.0 * pts[n - 1].x - pts[n - 2].x, 2.0 * pts[n - 1].y - pts[n - 2].y});

    for (size_t i = 1; i + 2 < ext.size(); ++i) {
        const Pt& p0 = ext[i - 1];
        const Pt& p1 = ext[i];
        const Pt& p2 = ext[i + 1];
        const Pt& p3 = ext[i + 2];

        Pt c1{p1.x + (p2.x - p0.x) * tension / 3.0,
              p1.y + (p2.y - p0.y) * tension / 3.0};
        Pt c2{p2.x - (p3.x - p1.x) * tension / 3.0,
              p2.y - (p3.y - p1.y) * tension / 3.0};
        segs.push_back({p1, c1, c2, p2});
    }
    return segs;
}

static std::vector<CubicSeg> sliceSegs(const std::vector<CubicSeg>& segs, size_t from_idx, size_t to_idx) {
    // Vrati podusek mezi indexy uzlu from_idx a to_idx (podporuje i obraceny smer)
    std::vector<CubicSeg> out;
    if (from_idx < to_idx) {
        for (size_t i = from_idx; i < to_idx; ++i) out.push_back(segs[i]);
    } else if (from_idx > to_idx) {
        for (size_t i = from_idx; i > to_idx; --i) {
            const auto& s = segs[i - 1];
            out.push_back({s.p3, s.c2, s.c1, s.p0});
        }
    }
    return out;
}

static CubicSeg lineSeg(Pt a, Pt b) {
    Pt c1{a.x + (b.x - a.x) / 3.0, a.y + (b.y - a.y) / 3.0};
    Pt c2{a.x + 2.0 * (b.x - a.x) / 3.0, a.y + 2.0 * (b.y - a.y) / 3.0};
    return {a, c1, c2, b};
}

static std::string segsToPathD(const std::vector<CubicSeg>& segs, bool close_path = false) {
    if (segs.empty()) return "";
    std::ostringstream d;
    d << std::fixed << std::setprecision(2);
    d << "M " << (MAP_X0 + segs[0].p0.x) << " " << (MAP_Y0 + segs[0].p0.y);
    for (const auto& s : segs) {
        d << " C " << (MAP_X0 + s.c1.x) << " " << (MAP_Y0 + s.c1.y)
          << " "   << (MAP_X0 + s.c2.x) << " " << (MAP_Y0 + s.c2.y)
          << " "   << (MAP_X0 + s.p3.x) << " " << (MAP_Y0 + s.p3.y);
    }
    if (close_path) d << " Z";
    return d.str();
}

static void appendSegs(std::vector<CubicSeg>& dst, const std::vector<CubicSeg>& src) {
    dst.insert(dst.end(), src.begin(), src.end());
}

int main() {
    const std::string out_divides = "rozvodnice_235.svg";
    const std::string out_basins  = "povodi_plochy_235.svg";

    // =========================================================================
    // DEFINICE ROZVODNIC (styly presne odpovidaji legende a vzorniku):
    //   III. rad: 0.70 mm, dash 2.91,1.46
    //   IV.  rad: 0.48 mm, dash 2.83,1.57
    //   V.   rad: 0.32 mm, dash 2.06,1.14
    //   VI.  rad: 0.20 mm, dash 1.98,1.24
    // =========================================================================

    // Indexy dulezitych uzlu na hlavni rozvodnici III. radu:
    //   0: (51.0, 160.0) dolni okraj
    //   4: (72.5, 122.0) napojeni V. rozvodnice Mlynsky les / 489,8
    //   9: (83.2,  64.1) kota +481 Cihadlo
    //  11: (97.0,  47.0) napojeni IV. rozvodnice ze soutoku Hasina / Lhotsky p.
    //  14: (109.5, 18.0) napojeni V. rozvodnice Dolni Rocov
    //  16: (103.5,  0.0) horni okraj (Podhora 459,4)
    const DivideLine d_III = {
        "rozvodnice-III-hlavni", 0.70, "2.91,1.46",
        {
            { 51.0, 160.0}, { 54.5, 152.0}, { 61.5, 141.0}, { 69.5, 130.0},
            { 72.5, 122.0}, { 76.5, 110.5}, { 82.5, 100.0}, { 84.2,  86.0},
            { 84.2,  74.0}, { 83.2,  64.1}, { 89.5,  57.5}, { 97.0,  47.0},
            { 99.5,  35.0}, {104.0,  24.5}, {109.5,  18.0}, {105.5,   8.5},
            {103.5,   0.0}
        }
    };

    // Hasina (III.) vs. Lhotsky p. (IV.) - zapadni vetev (uzel 1 = +492 Filipov, uzel 2 = napojeni Filipov sever, uzel 8 = soutok 326)
    const DivideLine d_IV_hl_w = {
        "rozvodnice-IV-hasina-lhotsky-zapad", 0.48, "2.83,1.57",
        {
            {  0.0,  82.0}, { 12.2,  82.8}, { 22.0,  80.5}, { 32.5,  78.2},
            { 43.5,  75.5}, { 51.5,  68.5}, { 56.5,  55.0}, { 60.0,  41.5},
            { 63.8,  28.8}
        }
    };

    // NOVA! Hasina (III.) vs. Lhotsky p. (IV.) - vychodni vetev ze soutoku 326 na hlavni rozvodnici III. radu
    const DivideLine d_IV_hl_e = {
        "rozvodnice-IV-hasina-lhotsky-vychod", 0.48, "2.83,1.57",
        {
            { 63.8,  28.8}, { 70.0,  32.5}, { 78.0,  37.5}, { 87.5,  42.5},
            { 97.0,  47.0}
        }
    };

    // SZ roh: bezejmenny p. 1 (IV.) vs. Hasina (III.)
    const DivideLine d_IV_sz = {
        "rozvodnice-IV-sz-roh", 0.48, "2.83,1.57",
        {
            {  0.0,  17.0}, { 11.5,  14.5}, { 19.5,  10.0}, { 20.5,   0.0}
        }
    };

    // Vychodni hrbet za Klasterskym p. pres +493 Babi hora (IV. rad)
    const DivideLine d_IV_east = {
        "rozvodnice-IV-vychod", 0.48, "2.83,1.57",
        {
            {100.0, 160.0}, {106.0, 152.0}, {115.0, 140.0}, {120.5, 126.5},
            {125.5, 115.0}, {129.4, 105.7}, {139.0,  88.0}, {147.0,  72.0},
            {150.5,  59.5}, {155.5,  42.0}, {160.0,  26.5}
        }
    };

    // Dolni Rocov - levy pritok Klasterskeho p. (V. rad)
    const DivideLine d_V_dr_s = {
        "rozvodnice-V-dolni-rocov-jih", 0.32, "2.06,1.14",
        {
            {109.5,  18.0}, {121.0,  21.0}, {134.0,  20.0}, {144.0,  14.5}, {152.0,   9.0}
        }
    };
    const DivideLine d_V_dr_n = {
        "rozvodnice-V-dolni-rocov-sever", 0.32, "2.06,1.14",
        {
            {134.0,   0.0}, {144.0,   3.5}, {152.0,   9.0}
        }
    };

    // Filipov - levy pritok Lhotskeho p. (V. rad, uzavren pres hrbet od +492)
    const DivideLine d_V_fil_n = {
        "rozvodnice-V-filipov-sever", 0.32, "2.06,1.14",
        {
            { 22.0,  80.5}, { 29.5,  87.5}, { 41.0,  89.5}, { 49.5,  91.5}, { 56.5,  94.0}
        }
    };
    const DivideLine d_V_fil_s = {
        "rozvodnice-V-filipov-jih", 0.32, "2.06,1.14",
        {
            { 12.2,  82.8}, { 11.8,  91.5}, { 15.5,  99.5}, { 24.0, 102.8},
            { 36.0, 102.5}, { 46.5,  99.0}, { 56.5,  94.0}
        }
    };

    // Jizni bezejmenny pritok Lhotskeho p. (V. rad) - Lhotsky p. (IV.) tece od ZAPADU,
    // tento pritok (V.) tece od JIHU do soutoku (33.5, 119.8)!
    // Zapadni vetev (uzel 1 = (13.0, 127.0) napojeni VI. radu):
    const DivideLine d_V_lh_w = {
        "rozvodnice-V-lhota-jih-zapad", 0.32, "2.06,1.14",
        {
            {  0.0, 128.5}, { 13.0, 127.0}, { 24.5, 124.5}, { 33.5, 119.8}
        }
    };
    // NOVA! Vychodni vetev ze soutoku (33.5, 119.8) pres Mlynsky les na hlavni rozvodnici (72.5, 122.0):
    const DivideLine d_V_lh_e = {
        "rozvodnice-V-lhota-jih-vychod", 0.32, "2.06,1.14",
        {
            { 33.5, 119.8}, { 40.5, 125.0}, { 49.5, 127.5}, { 60.5, 126.5}, { 72.5, 122.0}
        }
    };

    // JZ bezejmenny pritok (vliva se do jizniho V. radoveho pritoku v (31.0, 130.5) => VI. RAD!)
    // Tloustka 0.20 mm, carkovani 1.98,1.24 presne podle legendy VI. radu!
    const DivideLine d_VI_jz_n = {
        "rozvodnice-VI-lhota-jz-sever", 0.20, "1.98,1.24",
        {
            { 13.0, 127.0}, { 22.0, 128.5}, { 31.0, 130.5}
        }
    };
    const DivideLine d_VI_jz_s = {
        "rozvodnice-VI-lhota-jz-jih", 0.20, "1.98,1.24",
        {
            { 14.5, 160.0}, { 20.5, 149.5}, { 27.0, 140.5}, { 29.5, 134.8}, { 31.0, 130.5}
        }
    };

    const std::vector<DivideLine> all_divides = {
        d_III, d_IV_hl_w, d_IV_hl_e, d_IV_sz, d_IV_east,
        d_V_dr_s, d_V_dr_n, d_V_fil_n, d_V_fil_s, d_V_lh_w, d_V_lh_e,
        d_VI_jz_n, d_VI_jz_s
    };

    // -------------------------------------------------------------------------
    // 1) ZAPIS SVG S ROZVODNICEMI (rozvodnice_235.svg)
    // -------------------------------------------------------------------------
    {
        std::ofstream svg(out_divides);
        if (!svg.is_open()) {
            std::cerr << "Chyba: nelze vytvorit " << out_divides << "\n";
            return 1;
        }
        svg << std::fixed << std::setprecision(2);
        svg << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            << "<svg xmlns=\"http://www.w3.org/2000/svg\"\n"
            << "     xmlns:inkscape=\"http://www.inkscape.org/namespaces/inkscape\"\n"
            << "     width=\"297mm\" height=\"210mm\" viewBox=\"0 0 297 210\">\n"
            << "  <defs>\n"
            << "    <clipPath id=\"clip-rozvodnice\">\n"
            << "      <rect x=\"" << MAP_X0 << "\" y=\"" << MAP_Y0
            << "\" width=\"" << MAP_W << "\" height=\"" << MAP_H << "\"/>\n"
            << "    </clipPath>\n"
            << "  </defs>\n"
            << "  <g id=\"layer-rozvodnice-import\" inkscape:groupmode=\"layer\" inkscape:label=\"03_rozvodnice\" "
            << "clip-path=\"url(#clip-rozvodnice)\">\n";

        for (const auto& div : all_divides) {
            auto segs = buildBeziers(div.pts);
            svg << "    <path id=\"" << div.id << "\" fill=\"none\" stroke=\"#c81e1e\" "
                << "stroke-width=\"" << div.width_mm << "\" "
                << "stroke-dasharray=\"" << div.dasharray << "\" "
                << "stroke-linecap=\"butt\" stroke-linejoin=\"round\" "
                << "d=\"" << segsToPathD(segs, false) << "\"/>\n";
        }
        svg << "  </g>\n</svg>\n";
    }

    // -------------------------------------------------------------------------
    // 2) VYPOCET A ZAPIS PRESNYCH ZELENYCH PLOCH POVODI (povodi_plochy_235.svg)
    //    Kazdy polygon vyuziva identicke Bezierovy krivky rozvodnic => 0 mm mezery!
    // -------------------------------------------------------------------------
    const auto s_III     = buildBeziers(d_III.pts);
    const auto s_IV_hl_w = buildBeziers(d_IV_hl_w.pts);
    const auto s_IV_hl_e = buildBeziers(d_IV_hl_e.pts);
    const auto s_IV_sz   = buildBeziers(d_IV_sz.pts);
    const auto s_IV_east = buildBeziers(d_IV_east.pts);
    const auto s_V_dr_s  = buildBeziers(d_V_dr_s.pts);
    const auto s_V_dr_n  = buildBeziers(d_V_dr_n.pts);
    const auto s_V_fil_n = buildBeziers(d_V_fil_n.pts);
    const auto s_V_fil_s = buildBeziers(d_V_fil_s.pts);
    const auto s_V_lh_w  = buildBeziers(d_V_lh_w.pts);
    const auto s_V_lh_e  = buildBeziers(d_V_lh_e.pts);
    const auto s_VI_jz_n = buildBeziers(d_VI_jz_n.pts);
    const auto s_VI_jz_s = buildBeziers(d_VI_jz_s.pts);

    struct BasinPoly {
        std::string id;
        std::string hex;
        std::vector<CubicSeg> segs;
    };

    const std::string C_III = "#5eb857"; // III. rad (nejtmavsi zelena)
    const std::string C_IV  = "#8fd182"; // IV. rad
    const std::string C_V   = "#c0e6b4"; // V. rad
    const std::string C_VI  = "#eaf7e4"; // VI. rad (nejsvetlejsi zelena)

    std::vector<BasinPoly> basins;

    // 1) Povodi Hasiny (III. rad)
    {
        std::vector<CubicSeg> p;
        appendSegs(p, sliceSegs(s_IV_sz, 0, s_IV_sz.size()));
        p.push_back(lineSeg({20.5, 0.0}, {103.5, 0.0}));
        appendSegs(p, sliceSegs(s_III, 16, 11));
        appendSegs(p, sliceSegs(s_IV_hl_e, s_IV_hl_e.size(), 0));
        appendSegs(p, sliceSegs(s_IV_hl_w, s_IV_hl_w.size(), 0));
        p.push_back(lineSeg({0.0, 82.0}, {0.0, 17.0}));
        basins.push_back({"povodi-III-hasina", C_III, p});
    }
    // 2) SZ roh - bezejmenny p. 1 (IV. rad)
    {
        std::vector<CubicSeg> p;
        p.push_back(lineSeg({0.0, 0.0}, {20.5, 0.0}));
        appendSegs(p, sliceSegs(s_IV_sz, s_IV_sz.size(), 0));
        p.push_back(lineSeg({0.0, 17.0}, {0.0, 0.0}));
        basins.push_back({"povodi-IV-sz-roh", C_IV, p});
    }
    // 3) Povodi Lhotskeho p. (IV. rad)
    {
        std::vector<CubicSeg> p;
        appendSegs(p, sliceSegs(s_IV_hl_w, 0, s_IV_hl_w.size()));
        appendSegs(p, sliceSegs(s_IV_hl_e, 0, s_IV_hl_e.size()));
        appendSegs(p, sliceSegs(s_III, 11, 4));
        appendSegs(p, sliceSegs(s_V_lh_e, s_V_lh_e.size(), 0));
        appendSegs(p, sliceSegs(s_V_lh_w, s_V_lh_w.size(), 0));
        p.push_back(lineSeg({0.0, 128.5}, {0.0, 82.0}));
        basins.push_back({"povodi-IV-lhotsky", C_IV, p});
    }
    // 4) Filipov - levy pritok Lhotskeho p. (V. rad, lezi nad Lhotskym p.)
    {
        std::vector<CubicSeg> p;
        appendSegs(p, sliceSegs(s_IV_hl_w, 1, 2));
        appendSegs(p, sliceSegs(s_V_fil_n, 0, s_V_fil_n.size()));
        appendSegs(p, sliceSegs(s_V_fil_s, s_V_fil_s.size(), 0));
        basins.push_back({"povodi-V-filipov", C_V, p});
    }
    // 5) Jizni bezejmenny pritok Lhotskeho p. (V. rad)
    {
        std::vector<CubicSeg> p;
        appendSegs(p, sliceSegs(s_V_lh_w, 0, s_V_lh_w.size()));
        appendSegs(p, sliceSegs(s_V_lh_e, 0, s_V_lh_e.size()));
        appendSegs(p, sliceSegs(s_III, 4, 0));
        p.push_back(lineSeg({51.0, 160.0}, {0.0, 160.0}));
        p.push_back(lineSeg({0.0, 160.0}, {0.0, 128.5}));
        basins.push_back({"povodi-V-lhota-jih", C_V, p});
    }
    // 6) JZ bezejmenny pritok (VI. rad, lezi nad jiznim pritokem)
    {
        std::vector<CubicSeg> p;
        appendSegs(p, sliceSegs(s_V_lh_w, 0, 1));
        appendSegs(p, sliceSegs(s_VI_jz_n, 0, s_VI_jz_n.size()));
        appendSegs(p, sliceSegs(s_VI_jz_s, s_VI_jz_s.size(), 0));
        p.push_back(lineSeg({14.5, 160.0}, {0.0, 160.0}));
        p.push_back(lineSeg({0.0, 160.0}, {0.0, 128.5}));
        basins.push_back({"povodi-VI-lhota-jz", C_VI, p});
    }
    // 7) Povodi Klasterskeho p. (IV. rad)
    {
        std::vector<CubicSeg> p;
        appendSegs(p, sliceSegs(s_III, 0, 16));
        p.push_back(lineSeg({103.5, 0.0}, {160.0, 0.0}));
        p.push_back(lineSeg({160.0, 0.0}, {160.0, 26.5}));
        appendSegs(p, sliceSegs(s_IV_east, s_IV_east.size(), 0));
        p.push_back(lineSeg({100.0, 160.0}, {51.0, 160.0}));
        basins.push_back({"povodi-IV-klastersky", C_IV, p});
    }
    // 8) Dolni Rocov - levy pritok Klasterskeho p. (V. rad, lezi nad Klasterskym p.)
    {
        std::vector<CubicSeg> p;
        appendSegs(p, sliceSegs(s_III, 14, 16));
        p.push_back(lineSeg({103.5, 0.0}, {134.0, 0.0}));
        appendSegs(p, sliceSegs(s_V_dr_n, 0, s_V_dr_n.size()));
        appendSegs(p, sliceSegs(s_V_dr_s, s_V_dr_s.size(), 0));
        basins.push_back({"povodi-V-dolni-rocov", C_V, p});
    }
    // 9) Vychodni svah za Babi horou (IV. rad - Klastersky p.)
    {
        std::vector<CubicSeg> p;
        appendSegs(p, sliceSegs(s_IV_east, 0, s_IV_east.size()));
        p.push_back(lineSeg({160.0, 26.5}, {160.0, 160.0}));
        p.push_back(lineSeg({160.0, 160.0}, {100.0, 160.0}));
        basins.push_back({"povodi-IV-vychod", C_IV, p});
    }

    {
        std::ofstream svg(out_basins);
        if (!svg.is_open()) {
            std::cerr << "Chyba: nelze vytvorit " << out_basins << "\n";
            return 1;
        }
        svg << std::fixed << std::setprecision(2);
        svg << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            << "<svg xmlns=\"http://www.w3.org/2000/svg\"\n"
            << "     xmlns:inkscape=\"http://www.inkscape.org/namespaces/inkscape\"\n"
            << "     width=\"297mm\" height=\"210mm\" viewBox=\"0 0 297 210\">\n"
            << "  <defs>\n"
            << "    <clipPath id=\"clip-povodi\">\n"
            << "      <rect x=\"" << MAP_X0 << "\" y=\"" << MAP_Y0
            << "\" width=\"" << MAP_W << "\" height=\"" << MAP_H << "\"/>\n"
            << "    </clipPath>\n"
            << "  </defs>\n"
            << "  <g id=\"layer-povodi-import\" inkscape:groupmode=\"layer\" inkscape:label=\"01_povodi\" "
            << "clip-path=\"url(#clip-povodi)\">\n";

        // Podkladovy obdelnik IV. radu eliminuje tenke bile antialiasingove spary mezi sousednimi polygony
        svg << "    <rect id=\"povodi-podklad-iv\" x=\"" << MAP_X0 << "\" y=\"" << MAP_Y0
            << "\" width=\"" << MAP_W << "\" height=\"" << MAP_H
            << "\" fill=\"" << C_IV << "\" stroke=\"none\"/>\n";

        for (const auto& b : basins) {
            svg << "    <path id=\"" << b.id << "\" fill=\"" << b.hex << "\" stroke=\"none\" "
                << "d=\"" << segsToPathD(b.segs, true) << "\"/>\n";
        }
        svg << "  </g>\n</svg>\n";
    }

    std::cout << "Hotovo!\n"
              << "  1) " << out_divides << " (" << all_divides.size() << " rozvodnic III.-VI. radu)\n"
              << "  2) " << out_basins  << " (" << basins.size()      << " presnych ploch povodi III.-VI. radu)\n";
    return 0;
}