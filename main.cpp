#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

// Format A4 na sirku (297 x 210 mm), meritko 1 : 25 000 (160 x 160 mm = 4 x 4 km)
constexpr double MAP_X0   = 25.20;
constexpr double MAP_Y0   = 24.90;
constexpr double MAP_W    = 160.00;
constexpr double MAP_H    = 160.00;
constexpr double FRAME_X0 = 15.20;
constexpr double FRAME_Y0 = 14.90;
constexpr double FRAME_W  = 180.00;
constexpr double FRAME_H  = 180.00;

struct GreenSpec {
    std::string label;
    std::string hex;
};

struct StreamSpec {
    std::string label;
    double width_mm;
};

struct DivideSpec {
    std::string label;
    double width_mm;
    std::string dasharray;
};

struct SpotHeight {
    double x;
    double y;
    std::string value;
    double dx;
    double dy;
};

int main(int argc, char* argv[]) {
    const std::string out_svg = (argc > 1) ? argv[1] : "povodi_235_Domousice.svg";

    // Kvantitativni zelena stupnice s rovnomernym perceptivnim krokem (CIE L* krok ~9-10)
    // Nejnizsi cislo radu = nejtmavsi zelena, nejvyssi cislo radu = nejsvetlejsi zelena
    const std::vector<GreenSpec> greens = {
        {"III. řádu", "#5eb857"},
        {"IV. řádu",  "#8fd182"},
        {"V. řádu",   "#c0e6b4"},
        {"VI. řádu",  "#eaf7e4"}
    };

    // Tloustky modrych vodnich toku (nizsi cislo radu = silnejsi linie)
    const std::vector<StreamSpec> stream_specs = {
        {"III. řádu", 0.70},
        {"IV. řádu",  0.45},
        {"V. řádu",   0.30},
        {"VI. řádu",  0.18}
    };

    // Cervene carkovane rozvodnice: vzory carek/mezer sedi presne na 11.65 mm vlnovku v legende
    // (zacina i konci plnou carkou bez uriznutych tecek)
    const std::vector<DivideSpec> divide_specs = {
        {"III. řádu", 0.70, "2.91,1.46"},
        {"IV. řádu",  0.48, "2.83,1.57"},
        {"V. řádu",   0.32, "2.06,1.14"},
        {"VI. řádu",  0.20, "1.98,1.24"}
    };

    // 3 realne vyznamne kotovane body z mapy 235 - Domousice lezici primo na rozvodnicich
    // (souradnice odmereny presne z 235.pdf a zaokrouhleny na cele metry podle zadani cv7)
    const std::vector<SpotHeight> spot_heights = {
        {108.40,  89.00, "481",  1.6, -1.0}, // Cihadlo 480,8 m (hlavni rozvodnice Hasina / Klastersky p.)
        {154.60, 130.60, "493",  1.6, -1.0}, // Babi hora 492,5 m (vychodni rozvodnice za Klasterskym p.)
        { 37.40, 107.70, "492", -5.8, -1.0}  // Filipov 492,2 m (rozvodnice Hasina / Lhotsky p.)
    };

    std::ofstream svg(out_svg);
    if (!svg.is_open()) {
        std::cerr << "Chyba: nelze vytvorit soubor '" << out_svg << "'.\n";
        return 1;
    }

    svg << std::fixed << std::setprecision(2);
    svg << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    svg << "<svg xmlns=\"http://www.w3.org/2000/svg\"\n"
        << "     xmlns:xlink=\"http://www.w3.org/1999/xlink\"\n"
        << "     xmlns:inkscape=\"http://www.inkscape.org/namespaces/inkscape\"\n"
        << "     xmlns:sodipodi=\"http://sodipodi.sourceforge.net/DTD/sodipodi-0.dtd\"\n"
        << "     width=\"297mm\" height=\"210mm\" viewBox=\"0 0 297 210\">\n";
    svg << "  <defs>\n"
        << "    <clipPath id=\"clip-map-area\">\n"
        << "      <rect x=\"" << MAP_X0 << "\" y=\"" << MAP_Y0
        << "\" width=\"" << MAP_W << "\" height=\"" << MAP_H << "\"/>\n"
        << "    </clipPath>\n"
        << "  </defs>\n\n";

    // Bile pozadi listu A4 na sirku
    svg << "  <rect x=\"0\" y=\"0\" width=\"297\" height=\"210\" fill=\"#ffffff\" stroke=\"none\"/>\n\n";

    // =========================================================================
    // VRSTVA 0: Presne usazeny podklad z 235.pdf (zamceny - pred tiskem skryj!)
    // =========================================================================
    svg << "  <g id=\"layer-podklad\" inkscape:groupmode=\"layer\" inkscape:label=\"00_podklad_235_SKRYT_PRED_TISKEM\" "
        << "sodipodi:insensitive=\"true\">\n"
        << "    <!-- Uloz soubor 235_podklad.png do stejne slozky jako toto SVG (usadi se presne 1:1 do ramu).\n"
        << "         Pred exportem do PDF tuto vrstvu vypni (ikona oka v panelu vrstev)! -->\n"
        << "    <image id=\"podklad-235\" href=\"235_podklad.png\" xlink:href=\"235_podklad.png\" "
        << "x=\"" << MAP_X0 << "\" y=\"" << MAP_Y0 << "\" width=\"" << MAP_W << "\" height=\"" << MAP_H
        << "\" preserveAspectRatio=\"none\" opacity=\"0.75\"/>\n"
        << "  </g>\n\n";

    // =========================================================================
    // VRSTVA 1: Povodi (odstiny zelene - vychozi kryti 35 %, po dokresleni prepni na 100 %!)
    // =========================================================================
    svg << "  <g id=\"layer-povodi\" inkscape:groupmode=\"layer\" inkscape:label=\"01_povodi\" "
        << "clip-path=\"url(#clip-map-area)\" opacity=\"0.35\">\n"
        << "    <!-- Zakladni plocha povodi Hasiny (III. rad). Pri kresleni nech kryti vrstvy 35 %,\n"
        << "         abys videl podklad. Nakresli uzavrene polygony (B) pro dilci/sousedni povodi,\n"
        << "         obarvi pipetou (D) ze vzorniku vpravo a na zaver vrat kryti vrstvy na 100 %. -->\n"
        << "    <rect id=\"povodi-zaklad-hasina\" x=\"" << MAP_X0 << "\" y=\"" << MAP_Y0
        << "\" width=\"" << MAP_W << "\" height=\"" << MAP_H
        << "\" fill=\"" << greens[0].hex << "\" stroke=\"none\"/>\n"
        << "  </g>\n\n";

    // =========================================================================
    // VRSTVA 2: Vrstevnice po 50 m (hnede, obkreslit kazdou 2. silnou z 235.pdf: 350, 400, 450, 500 m)
    // =========================================================================
    svg << "  <g id=\"layer-vrstevnice\" inkscape:groupmode=\"layer\" inkscape:label=\"02_vrstevnice\" "
        << "clip-path=\"url(#clip-map-area)\" fill=\"none\" stroke=\"#8c4f27\" "
        << "stroke-linecap=\"round\" stroke-linejoin=\"round\">\n"
        << "    <!-- Obkresli nastrojem Pero (B) skutecne 50m vrstevnice z 235.pdf (350, 400, 450 m = 0.20 mm;\n"
        << "         zduraznena 500 m = 0.42 mm) a dopln alespon 1 spadovku (kratka carka ze svahu dolu). -->\n"
        << "  </g>\n\n";

    // =========================================================================
    // VRSTVA 3: Rozvodnice (cervena carkovana cara kolmo na vrstevnice pres hrbety a sedla)
    // =========================================================================
    svg << "  <g id=\"layer-rozvodnice\" inkscape:groupmode=\"layer\" inkscape:label=\"03_rozvodnice\" "
        << "clip-path=\"url(#clip-map-area)\" fill=\"none\" stroke=\"#c81e1e\" "
        << "stroke-linecap=\"butt\" stroke-linejoin=\"round\">\n"
        << "    <!-- Dokresli nastrojem Pero (B) cervene carkovane rozvodnice. Styl cary podle radu\n"
        << "         zkopiruj (Ctrl+C -> Ctrl+Shift+V) ze vzorniku vpravo mimo stranku A4. -->\n"
        << "  </g>\n\n";

    // =========================================================================
    // VRSTVA 4: Vodni toky (> 2 cm v cervenem ramu, modre) + sipky smeru + modre popisy kurzivou
    // =========================================================================
    svg << "  <g id=\"layer-vodni-toky\" inkscape:groupmode=\"layer\" inkscape:label=\"04_vodni_toky\" "
        << "clip-path=\"url(#clip-map-area)\">\n"
        << "    <!-- Obkresli pouze toky delsi nez 2 cm (polovina 1km ctverce): Hasina, Lhotsky p.,\n"
        << "         3 leve bezejmenne pritoky Lhotskeho p., Klastersky p. a 1 levy pritok u Dolniho Rocova.\n"
        << "         Nepojmenovane toky v mapovem poli nepopisuj. -->\n"
        << "    <g id=\"popisy-toku\" font-family=\"Arial, Helvetica, sans-serif\" font-size=\"3.00\" "
        << "font-style=\"italic\" fill=\"#0066b3\">\n"
        << "      <text x=\"92.50\" y=\"52.00\" transform=\"rotate(-65 92.50 52.00)\">Hasina</text>\n"
        << "      <text x=\"65.00\" y=\"135.50\" transform=\"rotate(-24 65.00 135.50)\">Lhotský p.</text>\n"
        << "      <text x=\"155.50\" y=\"84.00\" transform=\"rotate(-62 155.50 84.00)\">Klášterský p.</text>\n"
        << "    </g>\n"
        << "    <!-- 2 pripravene modre sipky smeru toku (posun k hlavnim tokum po proudu) -->\n"
        << "    <g id=\"sipka-hasina\" fill=\"none\" stroke=\"#0066b3\" stroke-width=\"0.30\" stroke-linecap=\"round\" stroke-linejoin=\"round\">\n"
        << "      <path d=\"M 88.20 75.00 L 88.20 68.50\"/>\n"
        << "      <path d=\"M 88.20 68.50 L 87.45 70.80\"/>\n"
        << "      <path d=\"M 88.20 68.50 L 88.95 70.80\"/>\n"
        << "    </g>\n"
        << "    <g id=\"sipka-klastersky\" fill=\"none\" stroke=\"#0066b3\" stroke-width=\"0.30\" stroke-linecap=\"round\" stroke-linejoin=\"round\" "
        << "transform=\"rotate(22 174.00 65.00)\">\n"
        << "      <path d=\"M 174.00 68.00 L 174.00 61.50\"/>\n"
        << "      <path d=\"M 174.00 61.50 L 173.25 63.80\"/>\n"
        << "      <path d=\"M 174.00 61.50 L 174.75 63.80\"/>\n"
        << "    </g>\n"
        << "  </g>\n\n";

    // =========================================================================
    // VRSTVA 5: Kotovane body (cerne, prave 3 vyznamne body na rozvodnicich)
    // =========================================================================
    svg << "  <g id=\"layer-koty\" inkscape:groupmode=\"layer\" inkscape:label=\"05_kotovane_body\">\n";
    for (const auto& pt : spot_heights) {
        svg << "    <g id=\"kota-" << pt.value << "\">\n"
            << "      <line x1=\"" << (pt.x - 1.1) << "\" y1=\"" << pt.y << "\" x2=\"" << (pt.x + 1.1) << "\" y2=\"" << pt.y
            << "\" stroke=\"#000000\" stroke-width=\"0.22\"/>\n"
            << "      <line x1=\"" << pt.x << "\" y1=\"" << (pt.y - 1.1) << "\" x2=\"" << pt.x << "\" y2=\"" << (pt.y + 1.1)
            << "\" stroke=\"#000000\" stroke-width=\"0.22\"/>\n"
            << "      <text x=\"" << (pt.x + pt.dx) << "\" y=\"" << (pt.y + pt.dy)
            << "\" font-family=\"Arial, Helvetica, sans-serif\" font-size=\"2.90\" fill=\"#000000\">"
            << pt.value << "</text>\n"
            << "    </g>\n";
    }
    svg << "  </g>\n\n";

    // =========================================================================
    // VRSTVA 6: Ram mapy (zrcadlo) + 3x popis vrstevnic + popisy povodi v ramu
    // =========================================================================
    svg << "  <g id=\"layer-ram\" inkscape:groupmode=\"layer\" inkscape:label=\"06_ram_a_popisy\">\n"
        << "    <rect id=\"vnitrni-ram\" x=\"" << MAP_X0 << "\" y=\"" << MAP_Y0
        << "\" width=\"" << MAP_W << "\" height=\"" << MAP_H << "\" fill=\"none\" stroke=\"#000000\" stroke-width=\"0.25\"/>\n"
        << "    <rect id=\"vnejsi-zrcadlo\" x=\"" << FRAME_X0 << "\" y=\"" << FRAME_Y0
        << "\" width=\"" << FRAME_W << "\" height=\"" << FRAME_H << "\" fill=\"none\" stroke=\"#000000\" stroke-width=\"0.50\"/>\n";

    // 3 pripravene hnede popisy vrstevnic v ramu (po obkresleni 50m vrstevnic posun presne na pruseciky s ramem!)
    svg << "    <g id=\"popisy-vrstevnic-v-ramu\" font-family=\"Arial, Helvetica, sans-serif\" font-size=\"2.90\" fill=\"#8c4f27\">\n"
        << "      <text x=\"87.00\" y=\"21.00\" text-anchor=\"middle\" dominant-baseline=\"central\" transform=\"rotate(-90 87.00 21.00)\">350</text>\n"
        << "      <text x=\"117.00\" y=\"21.00\" text-anchor=\"middle\" dominant-baseline=\"central\" transform=\"rotate(90 117.00 21.00)\">400</text>\n"
        << "      <text x=\"186.50\" y=\"118.00\" text-anchor=\"start\" dominant-baseline=\"central\">450</text>\n"
        << "    </g>\n";

    // Popisy povodi v ramu (cerne kurzivou; vodorovne na horni/dolni strane, patou vpravo na svislych)
    svg << "    <g id=\"popisy-povodi-v-ramu\" font-family=\"Arial, Helvetica, sans-serif\" font-size=\"3.30\" font-style=\"italic\" fill=\"#000000\">\n"
        << "      <text x=\"46.00\" y=\"21.20\" text-anchor=\"middle\">povodí bezejmenného p. 1</text>\n"
        << "      <text x=\"102.00\" y=\"21.20\" text-anchor=\"middle\">povodí Hasiny</text>\n"
        << "      <text x=\"164.00\" y=\"21.20\" text-anchor=\"middle\">povodí Klášterského p.</text>\n"
        << "      <!-- Vychodni/JV okraj (patou vpravo = rotate(-90)): uprav nazev podle Mapy.cz -->\n"
        << "      <text x=\"191.20\" y=\"135.00\" text-anchor=\"middle\" transform=\"rotate(-90 191.20 135.00)\">povodí ... (doplň)</text>\n"
        << "    </g>\n"
        << "  </g>\n\n";

    // =========================================================================
    // VRSTVA 7: Pravy kompozicni sloupec (nazev, legenda, meritko, textove pole, tiraz)
    // =========================================================================
    constexpr double COL_X  = 203.0;
    constexpr double COL_CX = 246.0;

    svg << "  <g id=\"layer-kompozice\" inkscape:groupmode=\"layer\" inkscape:label=\"07_kompozice_vpravo\" "
        << "font-family=\"Arial, Helvetica, sans-serif\" fill=\"#000000\">\n";

    // 1. NAZEV
    svg << "    <text x=\"" << COL_CX << "\" y=\"25.00\" font-size=\"8.20\" font-weight=\"bold\" text-anchor=\"middle\">POVODÍ</text>\n"
        << "    <text x=\"" << COL_CX << "\" y=\"32.00\" font-size=\"4.60\" text-anchor=\"middle\">235 – Domoušice</text>\n";

    // 2. LEGENDA - tematicka cast (zarovnana na COL_X)
    double ly = 44.5;
    svg << "    <text x=\"" << COL_X << "\" y=\"" << ly << "\" font-size=\"3.60\" font-weight=\"bold\">Povodí</text>\n";
    for (size_t i = 0; i < greens.size(); ++i) {
        double gx = COL_X + (i < 2 ? 0.0 : 41.0);
        double gy = ly + 2.5 + static_cast<double>(i % 2) * 5.8;
        svg << "    <rect x=\"" << gx << "\" y=\"" << gy << "\" width=\"11.40\" height=\"4.20\" fill=\""
            << greens[i].hex << "\" stroke=\"#666666\" stroke-width=\"0.12\"/>\n"
            << "    <text x=\"" << (gx + 13.4) << "\" y=\"" << (gy + 3.2) << "\" font-size=\"3.20\">"
            << greens[i].label << "</text>\n";
    }

    ly = 63.5;
    svg << "    <text x=\"" << COL_X << "\" y=\"" << ly << "\" font-size=\"3.60\" font-weight=\"bold\">Vodní tok</text>\n";
    for (size_t i = 0; i < stream_specs.size(); ++i) {
        double gx = COL_X + (i < 2 ? 0.0 : 41.0);
        double gy = ly + 4.4 + static_cast<double>(i % 2) * 5.6;
        svg << "    <path d=\"M " << gx << " " << gy << " C " << (gx + 3.8) << " " << (gy - 1.8)
            << " " << (gx + 7.6) << " " << (gy + 1.8) << " " << (gx + 11.4) << " " << gy
            << "\" fill=\"none\" stroke=\"#0066b3\" stroke-width=\"" << stream_specs[i].width_mm
            << "\" stroke-linecap=\"round\"/>\n"
            << "    <text x=\"" << (gx + 13.4) << "\" y=\"" << (gy + 1.0) << "\" font-size=\"3.20\">"
            << stream_specs[i].label << "</text>\n";
    }

    ly = 82.0;
    svg << "    <text x=\"" << COL_X << "\" y=\"" << ly << "\" font-size=\"3.60\" font-weight=\"bold\">Rozvodnice</text>\n";
    for (size_t i = 0; i < divide_specs.size(); ++i) {
        double gx = COL_X + (i < 2 ? 0.0 : 41.0);
        double gy = ly + 4.4 + static_cast<double>(i % 2) * 5.6;
        svg << "    <path d=\"M " << gx << " " << gy << " C " << (gx + 3.8) << " " << (gy - 1.8)
            << " " << (gx + 7.6) << " " << (gy + 1.8) << " " << (gx + 11.4) << " " << gy
            << "\" fill=\"none\" stroke=\"#c81e1e\" stroke-width=\"" << divide_specs[i].width_mm
            << "\" stroke-dasharray=\"" << divide_specs[i].dasharray << "\"/>\n"
            << "    <text x=\"" << (gx + 13.4) << "\" y=\"" << (gy + 1.0) << "\" font-size=\"3.20\">"
            << divide_specs[i].label << "</text>\n";
    }

    // 2d. Topograficka cast legendy (mirne odsazena)
    ly = 102.5;
    svg << "    <path d=\"M " << COL_X << " " << ly << " C " << (COL_X + 3.8) << " " << (ly - 1.4)
        << " " << (COL_X + 7.6) << " " << (ly + 1.4) << " " << (COL_X + 11.4) << " " << ly
        << "\" fill=\"none\" stroke=\"#8c4f27\" stroke-width=\"0.24\"/>\n"
        << "    <rect x=\"" << (COL_X + 3.3) << "\" y=\"" << (ly - 1.5)
        << "\" width=\"4.80\" height=\"2.80\" fill=\"#ffffff\" stroke=\"none\"/>\n"
        << "    <text x=\"" << (COL_X + 5.7) << "\" y=\"" << (ly + 0.8)
        << "\" font-size=\"2.40\" text-anchor=\"middle\" fill=\"#8c4f27\">450</text>\n"
        << "    <text x=\"" << (COL_X + 13.4) << "\" y=\"" << (ly + 1.0)
        << "\" font-size=\"3.20\">vrstevnice po 50 m</text>\n";

    double ky = ly + 6.5;
    svg << "    <line x1=\"" << (COL_X + 2.5) << "\" y1=\"" << ky << "\" x2=\"" << (COL_X + 4.7) << "\" y2=\"" << ky
        << "\" stroke=\"#000000\" stroke-width=\"0.22\"/>\n"
        << "    <line x1=\"" << (COL_X + 3.6) << "\" y1=\"" << (ky - 1.1) << "\" x2=\"" << (COL_X + 3.6) << "\" y2=\"" << (ky + 1.1)
        << "\" stroke=\"#000000\" stroke-width=\"0.22\"/>\n"
        << "    <text x=\"" << (COL_X + 5.6) << "\" y=\"" << (ky - 0.5) << "\" font-size=\"2.50\">481</text>\n"
        << "    <text x=\"" << (COL_X + 13.4) << "\" y=\"" << (ky + 1.0) << "\" font-size=\"3.20\">kótovaný bod</text>\n";

    // 3. MERITKO (0 - 1 km = 40.000 mm pri 1 : 25 000, deleni po 200 m = 8.0 mm, shodne velke pismo)
    constexpr double sx = COL_CX - 20.0;
    constexpr double sy = 126.5;
    svg << "    <g id=\"meritko\" stroke=\"#000000\" stroke-width=\"0.25\" stroke-linecap=\"square\">\n"
        << "      <line x1=\"" << sx << "\" y1=\"" << sy << "\" x2=\"" << (sx + 40.0) << "\" y2=\"" << sy << "\"/>\n";
    for (int i = 0; i <= 5; ++i) {
        double tx = sx + i * 8.0;
        double th = (i == 0 || i == 5) ? 2.0 : 1.2;
        svg << "      <line x1=\"" << tx << "\" y1=\"" << (sy - th) << "\" x2=\"" << tx << "\" y2=\"" << sy << "\"/>\n";
    }
    svg << "    </g>\n"
        << "    <text x=\"" << sx << "\" y=\"" << (sy - 3.0) << "\" font-size=\"3.50\" text-anchor=\"middle\">0</text>\n"
        << "    <text x=\"" << (sx + 40.0) << "\" y=\"" << (sy - 3.0) << "\" font-size=\"3.50\" text-anchor=\"middle\">1</text>\n"
        << "    <text x=\"" << (sx + 42.0) << "\" y=\"" << (sy - 3.0) << "\" font-size=\"3.50\" text-anchor=\"start\">km</text>\n"
        << "    <text x=\"" << (sx + 20.0) << "\" y=\"" << (sy + 4.8) << "\" font-size=\"3.50\" text-anchor=\"middle\">1 : 25 000</text>\n";

    // 4. TEXTOVE POLE (Doplnujici informace o radovosti)
    constexpr double ty = 143.5;
    svg << "    <text x=\"" << COL_X << "\" y=\"" << ty << "\" font-size=\"3.60\" font-weight=\"bold\">Doplňující informace o řádovosti</text>\n"
        << "    <text x=\"" << COL_X << "\" y=\"" << (ty + 5.2) << "\" font-size=\"2.85\">• Hasina &gt; Ohře &gt; Labe (úmoří Severního moře)</text>\n"
        << "    <text x=\"" << COL_X << "\" y=\"" << (ty + 9.8) << "\" font-size=\"2.85\">• bezejmenný p. 1 &gt; Hasina &gt; Ohře &gt; Labe</text>\n"
        << "    <text x=\"" << COL_X << "\" y=\"" << (ty + 14.4) << "\" font-size=\"2.85\">• Klášterský p. &gt; Smolnický p. &gt; Ohře &gt; Labe</text>\n"
        << "    <text x=\"" << COL_X << "\" y=\"" << (ty + 19.0) << "\" font-size=\"2.65\" fill=\"#666666\">• (ověř Klášterský p. a V/JV okraj na Mapy.cz)</text>\n";

    // 5. TIRAZ (vpravo dole)
    svg << "    <text x=\"285.00\" y=\"188.00\" font-size=\"3.60\" text-anchor=\"end\">Vojtěch KUČERA</text>\n"
        << "    <text x=\"285.00\" y=\"193.00\" font-size=\"3.60\" text-anchor=\"end\">Praha 2026</text>\n"
        << "  </g>\n\n";

    // =========================================================================
    // POMOCNY VZORNIK MIMO STRANKU A4 (X = 305 mm) - netiskne se
    // =========================================================================
    svg << "  <g id=\"layer-vzornik\" inkscape:groupmode=\"layer\" inkscape:label=\"99_pomocny_vzornik_mimo_A4\" "
        << "font-family=\"Arial, Helvetica, sans-serif\" fill=\"#000000\">\n"
        << "    <text x=\"305.00\" y=\"20.00\" font-size=\"3.50\" font-weight=\"bold\">Pomocný vzorník (mimo A4 - netiskne se)</text>\n"
        << "    <text x=\"305.00\" y=\"26.00\" font-size=\"2.80\">Pipeta (D) pro zelené plochy, Ctrl+C -&gt; Ctrl+Shift+V pro styly čar</text>\n";
    for (size_t i = 0; i < greens.size(); ++i) {
        double y = 32.0 + static_cast<double>(i) * 9.0;
        svg << "    <rect x=\"305.00\" y=\"" << y << "\" width=\"14.00\" height=\"6.00\" fill=\"" << greens[i].hex << "\" stroke=\"none\"/>\n"
            << "    <text x=\"322.00\" y=\"" << (y + 4.2) << "\" font-size=\"3.00\">Povodí " << greens[i].label << " (" << greens[i].hex << ")</text>\n";
    }
    for (size_t i = 0; i < stream_specs.size(); ++i) {
        double y = 74.0 + static_cast<double>(i) * 7.0;
        svg << "    <line x1=\"305.00\" y1=\"" << y << "\" x2=\"325.00\" y2=\"" << y
            << "\" stroke=\"#0066b3\" stroke-width=\"" << stream_specs[i].width_mm << "\" stroke-linecap=\"round\"/>\n"
            << "    <text x=\"328.00\" y=\"" << (y + 1.0) << "\" font-size=\"3.00\">Tok " << stream_specs[i].label
            << " (" << stream_specs[i].width_mm << " mm)</text>\n";
    }
    for (size_t i = 0; i < divide_specs.size(); ++i) {
        double y = 108.0 + static_cast<double>(i) * 7.0;
        svg << "    <line x1=\"305.00\" y1=\"" << y << "\" x2=\"325.00\" y2=\"" << y
            << "\" stroke=\"#c81e1e\" stroke-width=\"" << divide_specs[i].width_mm
            << "\" stroke-dasharray=\"" << divide_specs[i].dasharray << "\"/>\n"
            << "    <text x=\"328.00\" y=\"" << (y + 1.0) << "\" font-size=\"3.00\">Rozvodnice " << divide_specs[i].label
            << " (" << divide_specs[i].width_mm << " mm)</text>\n";
    }
    svg << "    <line x1=\"305.00\" y1=\"144.00\" x2=\"325.00\" y2=\"144.00\" stroke=\"#8c4f27\" stroke-width=\"0.20\" stroke-linecap=\"round\"/>\n"
        << "    <text x=\"328.00\" y=\"145.00\" font-size=\"3.00\">Vrstevnice 350 / 400 / 450 m (0.20 mm)</text>\n"
        << "    <line x1=\"305.00\" y1=\"151.00\" x2=\"325.00\" y2=\"151.00\" stroke=\"#8c4f27\" stroke-width=\"0.42\" stroke-linecap=\"round\"/>\n"
        << "    <text x=\"328.00\" y=\"152.00\" font-size=\"3.00\">Zdůrazněná vrstevnice 500 m (0.42 mm)</text>\n"
        << "  </g>\n";
    svg << "</svg>\n";
    svg.close();

    std::cout << "Hotovo! Vygenerovano: " << out_svg << " (297 x 210 mm, A4 na sirku, 1 : 25 000)\n";
    return 0;
}