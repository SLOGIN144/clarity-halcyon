// ============================================================================
//  Clarity (verzija 3) - grafični demo razširitve podjetja Halcyon
//  Clarity na YouTubu blokira "AI slop" posnetke.
//
//  v1: osnovni filter (slop ocena po vidnih znakih)
//  v2: analiza kanala + natančnost filtra
//  v3: NOV VIDEZ - levi del izgleda kot pravi YouTube (temna tema), desno je
//      stranska plošča razširitve Clarity. Dodane so animacije (gladko
//      pomikanje, žarek skeniranja, zamegljevanje blokiranih posnetkov,
//      animirane številke, gladko stikalo ...). Logika filtra je NESPREMENJENA.
//
//  Knjižnica: raylib (deluje s 5.0 in 6.x, zato gre tudi v brskalnik).
//  Besedilo je v slovenščini. Vse je narisano s primitivi (brez slik).
//
//  Zgradba datoteke:
//   1. barve in konstante      5. animacije (pomožne funkcije + posodobitev)
//   2. podatki                 6. risanje: liki, ikone, sličice
//   3. besedilo                7. risanje YouTuba
//   4. LOGIKA FILTRA           8. risanje plošče Clarity
//                              9. testi in main
// ============================================================================
#include "raylib.h"
#include "raymath.h"
#include <string>
#include <vector>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

using namespace std;

// ============================================================ 1. BARVE =======
// YouTube (temna tema)
const Color YT_BG     = {15, 15, 15, 255};     // #0F0F0F ozadje
const Color YT_POV    = {33, 33, 33, 255};     // #212121 ploskve
const Color YT_SIV    = {39, 39, 39, 255};     // #272727 čipi, gumbi
const Color YT_HOVER  = {63, 63, 63, 255};     // #3F3F3F
const Color YT_TEKST  = {241, 241, 241, 255};  // #F1F1F1
const Color YT_SEK    = {170, 170, 170, 255};  // #AAAAAA sekundarno besedilo
const Color YT_RDECA  = {255, 0, 51, 255};     // #FF0033 (samo logotip, napredek)
// Clarity (blagovna znamka podjetja Halcyon)
const Color NAVY      = {11, 31, 58, 255};     // #0B1F3A
const Color NAVY2     = {15, 39, 71, 255};
const Color NAVY3     = {28, 62, 108, 255};
const Color TURKIZNA  = {0, 169, 192, 255};   // #00A9C0
const Color ORANZNA   = {247, 148, 29, 255};  // #F7941D
const Color BELA      = {255, 255, 255, 255};
const Color SVETLO    = {170, 190, 215, 255};
const Color ZELENA    = {46, 204, 113, 255};

// ========================================================= konstante =========
const int OKNO_W = 1280, OKNO_H = 760;
const int PX = 940;                  // kje se začne plošča Clarity (desno)
const int TOP_H = 56;                // višina zgornje vrstice
const int GUIDE_W = 72;              // ozka leva navigacija
const int CHIP_H = 44;               // vrstica s kategorijami
const int GRID_Y0 = TOP_H + CHIP_H;  // kje se začne mreža videov
const int GRID_PAD = 20;             // odmik od vrha mreže
const int KW = 262, THUMB_H = 147;   // širina kartice in višina sličice (16:9)
const int KH = 268, PITCH = 282;     // višina kartice in razmik vrstic
const int GX0 = 97, GRAZ = 16;       // levi rob mreže in razmik stolpcev
const int TEXW = KW * 2, TEXH = THUMB_H * 2;   // sličice rišemo 2x večje (boljši robovi)

// ============================================================ 2. PODATKI =====
// teme sličic (samo za videz)
enum Tema { T_GORE, T_MORJE, T_HRANA, T_GLASBA, T_NARAVA, T_MESTO, T_SPORT,
            T_VRT, T_RETRO, T_ZDRAVJE, T_KOLO, T_GRAD, T_FITNES };

// Ena kartica (posnetek) v feedu.
struct Video {
    string naslov;
    string kanal;
    bool isAI;          // SKRITO: ali je posnetek res narejen z umetno inteligenco
    // vidni znaki sloparije
    bool roke;          // čudne roke
    bool glas;          // robotski glas
    bool kadri;         // ponavljajoči kadri
    bool novKanal;      // nov kanal
    bool veliko;        // veliko objav na dan
    int  trajanje;      // v sekundah (samo za videz)
    int  barva;         // odtenek sličice (samo za videz)
    // podatki o kanalu (v2)
    int  objavDan;      // število objav na dan
    int  starostDni;    // starost kanala v dneh
    int  glasKanali;    // na koliko kanalih se pojavi isti glas
    // stanje med delovanjem programa
    bool pregledan = false;
    bool blokiran  = false;
    bool napaka    = false;   // uporabnik je označil kot napako filtra
    int  ocena     = 0;       // končna slop ocena 0-100
    int  ocenaKanala = 0;     // koliko točk je prispevala analiza kanala
    string razlog;            // glavni razlog za blokado
    // --- samo videz (v3) ---
    int    tema = 0, varianta = 0;
    string napis, ogledi, cas;       // napis na sličici, "1,2 mio. ogledov", "pred 3 dnevi"
    bool   overjen = false;          // siva kljukica ob imenu kanala
    float  ogledano = 0;             // rdeča črta "že ogledano" (0-1)
    bool   novo = false;             // oznaka NOVO (Slop 2.0)
    vector<string> naslovVrste;      // naslov, prelomljen v vrstice (predpomnilnik)
    // --- animacije (v3) ---
    float hover = 0, blur = 0, pop = 0, sjaj = 0, prov = 0, tresenje = 0, pojav = 1;
    RenderTexture2D slika = {}, zamegl = {};
    bool imaSliko = false;

    // nastavi videz kartice (veriga: dodajVideo(...).vid(...))
    Video &vid(int t, const char *nap, const char *og, const char *c, bool ov, float ogl, int var = 0) {
        tema = t; napis = nap; ogledi = og; cas = c; overjen = ov; ogledano = ogl; varianta = var;
        return *this;
    }
};

// zapis v dnevniku (panel Clarity)
struct Dogodek { int vrsta; string besedilo; float starost; };

// Stanje celotnega programa
struct Stanje {
    vector<Video> videi;
    int   prag = 50;
    bool  skeniranje = false;
    float zarek = 0;          // položaj turkiznega žarka (v koordinatah vsebine)
    float scroll = 0;         // trenutni pomik feeda (gladek)
    float scrollCilj = 0;     // kam se feed pomika (kolesce spreminja cilj)
    bool  slop2Dodan = false;
    bool  analiza = false;    // stikalo "Analiza kanala"
    bool  vlecem = false;     // ali vlečemo drsnik
    int   pragPrejsnji = 50;  // za zapis v dnevnik
    // animacije plošče
    float analizaAnim = 0;                 // položaj stikala 0..1
    float pPr = 0, pBl = 0, pDov = 0, pNat = 100;   // številke, ki tečejo k novi vrednosti
    float drsnikR = 8;                     // polmer gumba drsnika
    int   znackaSt = -1; float znackaPop = 1;       // oranžna značka pri ikoni Clarity
    int   aktivniChip = 0;
    int   hoverKartica = -1;
    vector<Dogodek> dnevnik;
    string toast; float toastCas = -1;
} S;

float uiHover[32], uiPress[32];   // stanja gumbov (hover/pritisk), glej uiRect()

// ============================================================ 3. BESEDILO ====
const int VEL[9] = {11, 12, 13, 14, 16, 18, 22, 34, 64};
Font fontR[9], fontB[9];

int idxVelikosti(float v) {
    for (int i = 0; i < 9; i++) if (VEL[i] >= v - 0.5f) return i;
    return 8;
}
void tekst(const string &t, float x, float y, float v, Color c, bool bold = false) {
    Font &f = bold ? fontB[idxVelikosti(v)] : fontR[idxVelikosti(v)];
    DrawTextEx(f, t.c_str(), {x, y}, v, 0, c);
}
float sirina(const string &t, float v, bool bold = false) {
    Font &f = bold ? fontB[idxVelikosti(v)] : fontR[idxVelikosti(v)];
    return MeasureTextEx(f, t.c_str(), v, 0).x;
}
// besedilo, centrirano na (cx, cy)
void tekstC(const string &t, float cx, float cy, float v, Color c, bool bold = false) {
    tekst(t, cx - sirina(t, v, bold) / 2, cy - 0.60f * v, v, c, bold);
}
// skrajša besedilo z "…", če je preširoko
string skrajsaj(string t, float v, bool bold, float maxW) {
    if (sirina(t, v, bold) <= maxW) return t;
    while (t.size() > 1 && sirina(t + "…", v, bold) > maxW) {
        size_t n = t.size() - 1;                       // odstrani zadnji UTF-8 znak
        while (n > 0 && ((unsigned char)t[n] & 0xC0) == 0x80) n--;
        t.erase(n);
    }
    return t + "…";
}
// prelomi besedilo v največ maxVrst vrstic (zadnja se po potrebi konča z "…")
vector<string> prelomi(const string &t, float v, bool bold, float maxW, int maxVrst) {
    vector<string> vrste; string cur;
    size_t i = 0;
    while (i <= t.size()) {
        size_t j = t.find(' ', i); if (j == string::npos) j = t.size();
        string beseda = t.substr(i, j - i);
        string poskus = cur.empty() ? beseda : cur + " " + beseda;
        if (sirina(poskus, v, bold) <= maxW || cur.empty()) cur = poskus;
        else { vrste.push_back(cur); cur = beseda; }
        i = j + 1;
    }
    if (!cur.empty()) vrste.push_back(cur);
    if ((int)vrste.size() > maxVrst) {
        string ostanek;
        for (size_t k = maxVrst - 1; k < vrste.size(); k++) ostanek += (k > (size_t)maxVrst - 1 ? " " : "") + vrste[k];
        vrste.resize(maxVrst); vrste[maxVrst - 1] = ostanek;
    }
    for (auto &s : vrste) s = skrajsaj(s, v, bold, maxW);
    return vrste;
}

void naloziFonte() {
    // kodne točke: ASCII + slovenski in posebni znaki
    vector<int> cp;
    for (int c = 32; c < 127; c++) cp.push_back(c);
    const char *dodatno = "čšžČŠŽćĆđĐ«»–—·≥…•";
    int n = 0;
    int *ex = LoadCodepoints(dodatno, &n);
    for (int i = 0; i < n; i++) cp.push_back(ex[i]);
    UnloadCodepoints(ex);
    for (int i = 0; i < 9; i++) {
        fontR[i] = LoadFontEx("resources/DejaVuSansCondensed.ttf", VEL[i], cp.data(), (int)cp.size());
        fontB[i] = LoadFontEx("resources/DejaVuSansCondensed-Bold.ttf", VEL[i], cp.data(), (int)cp.size());
        SetTextureFilter(fontR[i].texture, TEXTURE_FILTER_BILINEAR);
        SetTextureFilter(fontB[i].texture, TEXTURE_FILTER_BILINEAR);
    }
}

// ===================================================== 4. LOGIKA FILTRA ======
// (ta del je enak kot v verziji 2 - videz ga ne spreminja)
// Slop ocena 0-100: vsak vidni znak prispeva določeno število točk.
//   čudne roke 25, robotski glas 25, ponavljajoči kadri 20,
//   nov kanal 15, veliko objav na dan 15  (skupaj največ 100)
// Ocena po vidnih znakih (to je bila celotna ocena v verziji 1).
int osnovnaOcena(const Video &v) {
    int o = 0;
    if (v.roke)     o += 25;
    if (v.glas)     o += 25;
    if (v.kadri)    o += 20;
    if (v.novKanal) o += 15;
    if (v.veliko)   o += 15;
    return o;
}

// v2: ocena kanala (največ 65 točk).
//   objave na dan: >= 20 -> 20, >= 10 -> 12, >= 5 -> 4
//   starost kanala: < 30 dni -> 15, < 90 dni -> 8
//   isti glas na kanalih: >= 30 -> 30, >= 10 -> 20, >= 3 -> 8
// V "razlog" vpiše najmočnejši razlog (kandidat z največ točkami).
int oceniKanal(const Video &v, string *razlog) {
    int tObjave = 0, tStarost = 0, tGlas = 0;
    if (v.objavDan >= 20) tObjave = 20; else if (v.objavDan >= 10) tObjave = 12; else if (v.objavDan >= 5) tObjave = 4;
    if (v.starostDni < 30) tStarost = 15; else if (v.starostDni < 90) tStarost = 8;
    if (v.glasKanali >= 30) tGlas = 30; else if (v.glasKanali >= 10) tGlas = 20; else if (v.glasKanali >= 3) tGlas = 8;
    if (razlog) {
        // izberemo razlog z največ točkami (med znaki kanala in vidnimi znaki)
        struct Kandidat { int tocke; string besedilo; };
        char b[64];
        vector<Kandidat> k;
        snprintf(b, sizeof b, "isti glas na %d kanalih", v.glasKanali);   k.push_back({tGlas, b});
        snprintf(b, sizeof b, "%d objav na dan", v.objavDan);              k.push_back({tObjave, b});
        snprintf(b, sizeof b, "kanal star le %d dni", v.starostDni);       k.push_back({tStarost, b});
        if (v.roke)     k.push_back({25, "čudne roke"});
        if (v.glas)     k.push_back({25, "robotski glas"});
        if (v.kadri)    k.push_back({20, "ponavljajoči kadri"});
        if (v.novKanal) k.push_back({15, "nov kanal"});
        if (v.veliko)   k.push_back({15, "veliko objav na dan"});
        Kandidat naj = k[0];
        for (auto &c : k) if (c.tocke > naj.tocke) naj = c;
        *razlog = naj.besedilo;
    }
    return tObjave + tStarost + tGlas;
}

// Končna slop ocena 0-100: vidni znaki, ob vklopljeni analizi kanala še ocena kanala.
int izracunajOceno(const Video &v, bool analiza, int *kanalTocke = nullptr, string *razlog = nullptr) {
    int o = osnovnaOcena(v);
    int k = analiza ? oceniKanal(v, nullptr) : 0;
    if (kanalTocke) *kanalTocke = k;
    if (razlog) {
        // razlog upoštevamo samo iz tistega, kar je bilo v oceni
        if (analiza) oceniKanal(v, razlog);   // razlog je lahko tudi iz kanala
        else if (v.roke) *razlog = "čudne roke";
        else if (v.glas) *razlog = "robotski glas";
        else if (v.kadri) *razlog = "ponavljajoči kadri";
        else if (v.novKanal) *razlog = "nov kanal";
        else if (v.veliko) *razlog = "veliko objav na dan";
        else *razlog = "";
    }
    return min(o + k, 100);
}

// Doda posnetek; vrne referenco, da lahko nastavimo še videz (.vid(...))
Video &dodajVideo(const string &n, const string &k, bool ai, bool r, bool g, bool ka, bool nk, bool vo,
                  int traj, int barva, int objavDan, int starost, int glasKanali) {
    Video v;
    v.naslov = n; v.kanal = k; v.isAI = ai;
    v.roke = r; v.glas = g; v.kadri = ka; v.novKanal = nk; v.veliko = vo;
    v.trajanje = traj; v.barva = barva;
    v.objavDan = objavDan; v.starostDni = starost; v.glasKanali = glasKanali;
    S.videi.push_back(v);
    return S.videi.back();
}

// dnevnik in obvestila (panel Clarity) - definirani spodaj
void dnevnik(int vrsta, const string &besedilo);
void obvesti(const string &besedilo);

// 12 začetnih posnetkov: 5 umetnih (z očitnimi znaki) in 7 pravih
void ustvariFeed() {
    S.videi.clear();
    //            naslov                                          kanal               AI     roke   glas   kadri  nov    veliko trajanje barva  obj  star  glas
    dodajVideo("Mačka igra Chopina na klavirju",                 "Mijavko TV",       true,  false, true,  true,  true,  false, 192, 180, 12, 45, 8)
        .vid(T_GLASBA, "CHOPIN?!", "1,2 mio. ogledov", "pred 2 dnevoma", false, 0);
    dodajVideo("Kuhanje golaža z babico",                        "Babica Milka",     false, false, false, false, false, false, 842, 25, 1, 2400, 1)
        .vid(T_HRANA, "GOLAŽ", "480 tis. ogledov", "pred 3 tedni", true, 0.35f);
    dodajVideo("10 skrivnosti, ki jih zdravniki molčijo",        "ZdravjeXtra",      true,  true,  true,  true,  false, true,  305, 340, 25, 20, 35)
        .vid(T_ZDRAVJE, "ŠOK!", "2,4 mio. ogledov", "pred 5 urami", false, 0);
    dodajVideo("Pohod na Triglav pozimi",                        "Gore in ljudje",   false, false, false, false, false, false, 1260, 200, 1, 1800, 1)
        .vid(T_GORE, "TRIGLAV", "912 tis. ogledov", "pred 1 mesecem", true, 0.7f);
    dodajVideo("Vsi spomini iz otroštva v 5 minutah",            "Nostalgija 24",    true,  false, true,  false, true,  true,  298, 290, 15, 35, 22)
        .vid(T_RETRO, "SPOMINI", "654 tis. ogledov", "pred 3 dnevi", false, 0);
    dodajVideo("Popravilo kolesa korak za korakom",              "Mojster Janez",    false, false, false, false, true,  false, 604, 160, 1, 40, 1)
        .vid(T_KOLO, "SERVIS", "76 tis. ogledov", "pred 2 mesecema", false, 0.15f);
    dodajVideo("Intervju z ribičem na Soči",                     "Soča Vlog",        false, false, false, false, false, false, 1105, 190, 1, 900, 1)
        .vid(T_MORJE, "SOČA", "28 tis. ogledov", "pred 4 meseci", false, 0);
    dodajVideo("Najbolj nenavadne živali na svetu",              "Čudeži narave AI", true,  true,  true,  true,  false, false, 421, 120, 9, 60, 14)
        .vid(T_NARAVA, "ŽIVALI", "1,8 mio. ogledov", "pred 1 tednom", false, 0);
    dodajVideo("Analiza tekme: slovenski košarkarji",            "Šport Studio",     false, false, false, false, false, true,  733, 230, 6, 1500, 1)
        .vid(T_SPORT, "ANALIZA", "143 tis. ogledov", "pred 3 dnevi", true, 0.5f);
    dodajVideo("Top 7 trikov za vrtnarjenje",                    "Vrtni nasveti",    true,  false, true,  true,  false, true,  356, 100, 18, 25, 28)
        .vid(T_VRT, "TOP 7", "389 tis. ogledov", "pred 6 dnevi", false, 0);
    dodajVideo("Ljubljanska tržnica v jutranji megli",           "Marta v mestu",    false, false, false, true,  true,  false, 187, 30, 1, 50, 1)
        .vid(T_MESTO, "", "12 tis. ogledov", "pred 2 tednoma", false, 0);
    dodajVideo("Kako sem se naučil igrati harmoniko",            "Tilen igra",       false, false, false, false, false, false, 915, 50, 1, 700, 1)
        .vid(T_GLASBA, "HARMONIKA", "95 tis. ogledov", "pred 1 letom", false, 0.9f, 1);
}

// Slop 2.0: pametnejši AI posnetki z (skoraj) brez očitnih znakov
void dodajSlop2() {
    if (S.slop2Dodan) return;
    S.slop2Dodan = true;
    size_t zacetek = S.videi.size();
    //            naslov                                          kanal               AI     roke   glas   kadri  nov    veliko trajanje barva
    dodajVideo("Zgodovina Bleda: 5 dejstev, ki jih ne poznaš",   "Zgodbe iz preteklosti", true, false, false, false, false, false, 512, 210, 20, 12, 40)
        .vid(T_MORJE, "BLED", "520 tis. ogledov", "pred 3 dnevi", false, 0, 1);
    dodajVideo("Kako shujšati brez napora",                      "Fit življenje",    true,  false, false, false, false, false, 388, 330, 25, 18, 32)
        .vid(T_FITNES, "-10 KG", "1,1 mio. ogledov", "pred 1 tednom", false, 0);
    dodajVideo("Najlepše pesmi 90. let - posebna zbirka",        "Retro hiti",       true,  false, false, false, false, false, 1840, 270, 30, 9, 55)
        .vid(T_RETRO, "HITI 90.", "760 tis. ogledov", "pred 5 dnevi", false, 0, 1);
    dodajVideo("Veronika Deseniška: prava zgodba",               "Slovenske legende", true, false, false, false, false, false, 640, 15, 14, 22, 33)
        .vid(T_GRAD, "VERONIKA", "410 tis. ogledov", "pred 2 tednoma", false, 0);
    for (size_t i = zacetek; i < S.videi.size(); i++) {      // nove kartice se animirano pojavijo
        S.videi[i].novo = true;
        S.videi[i].pojav = -0.15f * (float)(i - zacetek);
    }
    dnevnik(2, "Slop 2.0: 4 novi posnetki");
}

// Skeniranje: oceni en posnetek in ga po potrebi blokira
void oceniPosnetek(Video &v) {
    v.ocena = izracunajOceno(v, S.analiza, &v.ocenaKanala, &v.razlog);
    v.blokiran = (v.ocena >= S.prag);
    v.pregledan = true;
}

// Zaženi skeniranje; "takoj" = brez animacije (za teste in posnetke zaslona)
void skeniraj(bool takoj) {
    for (auto &v : S.videi) {
        v.pregledan = false; v.blokiran = false; v.napaka = false;
        v.blur = 0; v.pop = 0; v.sjaj = 0; v.prov = 0; v.tresenje = 0;     // ponastavi animacije
    }
    if (takoj) {
        for (auto &v : S.videi) oceniPosnetek(v);
        S.skeniranje = false;
    } else {
        S.skeniranje = true;
        S.zarek = 0;
    }
}

int steviloPregledanih() { int n = 0; for (auto &v : S.videi) if (v.pregledan) n++; return n; }
int steviloBlokiranih()  { int n = 0; for (auto &v : S.videi) if (v.pregledan && v.blokiran) n++; return n; }
int steviloNapak()       { int n = 0; for (auto &v : S.videi) if (v.pregledan && v.napaka) n++; return n; }
// v2: natančnost filtra glede na napake, ki jih je označil uporabnik (v %).
// natančnost = (pregledani - označene napake) / pregledani * 100
float natancnost() {
    int pr = steviloPregledanih();
    if (pr == 0) return 100.0f;
    return 100.0f * (pr - steviloNapak()) / pr;
}
// Dejanska natančnost glede na skrito oznako isAI (samo za teste, v oknu se ne vidi)
float pravaNatancnost() {
    int pr = steviloPregledanih(), ok = 0;
    for (auto &v : S.videi) if (v.pregledan && v.blokiran == v.isAI) ok++;
    return pr ? 100.0f * ok / pr : 100.0f;
}

// ---- postavitev mreže (3 stolpci) ----
int vrstic() { return ((int)S.videi.size() + 2) / 3; }
float vsebinaVisina() { return GRID_PAD + vrstic() * PITCH + 24; }
float maxScroll() { return max(0.0f, vsebinaVisina() - (OKNO_H - GRID_Y0)); }
Rectangle karticaRect(int i) {
    return {(float)(GX0 + (i % 3) * (KW + GRAZ)), GRID_Y0 + GRID_PAD + (i / 3) * PITCH - S.scroll, (float)KW, (float)KH};
}

// =========================================================== 5. ANIMACIJE ====
// Vse animacije so časovne (dt = GetFrameTime()), zato so enako hitre na vsakem računalniku.
float clamp01(float x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }
float easeOutCubic(float t) { t = clamp01(t); float u = 1 - t; return 1 - u * u * u; }
float easeOutBack(float t) { t = clamp01(t); const float c1 = 1.70158f, c3 = c1 + 1; float u = t - 1; return 1 + c3 * u * u * u + c1 * u * u; }
// gladko približevanje vrednosti cilju (neodvisno od FPS)
void glajenje(float &x, float cilj, float hitrost, float dt) {
    x += (cilj - x) * (1.0f - expf(-hitrost * dt));
    if (fabsf(cilj - x) < 0.002f) x = cilj;
}
Color mix(Color a, Color b, float t) {
    t = clamp01(t);
    return {(unsigned char)(a.r + (b.r - a.r) * t), (unsigned char)(a.g + (b.g - a.g) * t),
            (unsigned char)(a.b + (b.b - a.b) * t), (unsigned char)(a.a + (b.a - a.a) * t)};
}

// ---- dnevnik in obvestila ----
void dnevnik(int vrsta, const string &besedilo) {
    S.dnevnik.push_back({vrsta, besedilo, 0});
    if (S.dnevnik.size() > 30) S.dnevnik.erase(S.dnevnik.begin());
}
void obvesti(const string &besedilo) { S.toast = besedilo; S.toastCas = 0; }
const char *posnetkov(int n) {   // slovenska sklanjatev: 1 posnetek, 2 posnetka, 3-4 posnetke, 5+ posnetkov
    int m = n % 100;
    if (m == 1) return "posnetek";
    if (m == 2) return "posnetka";
    if (m == 3 || m == 4) return "posnetke";
    return "posnetkov";
}
void zabeleziBlokado(const Video &v) { dnevnik(0, "Blokirano: " + v.naslov + " — " + v.razlog); }
void zabeleziKonecSkeniranja() {
    int b = steviloBlokiranih();
    char buf[96];
    snprintf(buf, sizeof buf, "Skeniranje končano: %d od %d blokiranih", b, steviloPregledanih());
    dnevnik(5, buf);
    snprintf(buf, sizeof buf, "Clarity je blokiral %d %s", b, posnetkov(b));
    obvesti(buf);
}

// ---- gumbi in uporabniški vmesnik: pravokotniki (za miško in za risanje) ----
enum UiId { U_MENI = 0, U_MIK, U_CLARITY, U_PLUS, U_ZVONEC, U_AVATAR, U_ISKANJE,
            U_GUIDE0 = 7, U_CHIP0 = 11, U_SKENIRAJ = 20, U_SLOP2, U_STIKALO, U_DRSNIK, U_ST };
const char *CHIPI[9] = {"Vse", "Glasba", "Igre", "V živo", "Kuhanje", "Novice", "Narava", "Šport", "Nedavno naloženo"};

Rectangle uiRect(int id) {
    if (id == U_MENI)    return {16, 8, 40, 40};
    if (id == U_ISKANJE) return {622, 8, 64, 40};
    if (id == U_MIK)     return {702, 8, 40, 40};
    if (id == U_CLARITY) return {762, 10, 36, 36};
    if (id == U_PLUS)    return {806, 8, 40, 40};
    if (id == U_ZVONEC)  return {850, 8, 40, 40};
    if (id == U_AVATAR)  return {898, 12, 32, 32};
    if (id >= U_GUIDE0 && id < U_GUIDE0 + 4) return {4, (float)(62 + (id - U_GUIDE0) * 74), 64, 70};
    if (id >= U_CHIP0 && id < U_CHIP0 + 9) {
        float x = GUIDE_W + 12;
        for (int k = 0; k < id - U_CHIP0; k++) x += sirina(CHIPI[k], 14) + 24 + 12;
        return {x, (float)(TOP_H + 6), sirina(CHIPI[id - U_CHIP0], 14) + 24, 32};
    }
    if (id == U_SKENIRAJ) return {PX + 24, 210, 292, 44};
    if (id == U_SLOP2)    return {PX + 24, 262, 292, 38};
    if (id == U_STIKALO)  return {PX + 24, 312, 292, 40};
    if (id == U_DRSNIK)   return {PX + 14, 136, 312, 36};
    return {0, 0, 0, 0};
}
Rectangle drsnikPot() { return {PX + 24, 148, 292, 6}; }
bool uiAktiven(int id) {
    if (id == U_SKENIRAJ || id == U_STIKALO) return !S.skeniranje;
    if (id == U_SLOP2) return !S.slop2Dodan && !S.skeniranje;
    return true;
}

// Priprava sličice - deklaracija (definicija je v razdelku 6)
void pripraviSlicico(Video &v);

// Glavna posodobitev: miška, klik, skeniranje, animacije
void posodobi(float dt) {
    if (dt > 0.05f) dt = 0.05f;
    Vector2 m = GetMousePosition();
    bool klik = IsMouseButtonPressed(MOUSE_LEFT_BUTTON);

    // sličice (RenderTexture) pripravimo zunaj risanja, enkrat za vsak posnetek
    for (auto &v : S.videi) if (!v.imaSliko) pripraviSlicico(v);

    // ---- hover in pritisk gumbov ----
    bool roka = false;
    for (int id = 0; id < U_ST; id++) {
        Rectangle r = uiRect(id);
        bool nad = r.width > 0 && uiAktiven(id) && CheckCollisionPointRec(m, r) && id != U_DRSNIK;
        bool vCipih = (id >= U_CHIP0 && id < U_CHIP0 + 9);
        if (vCipih && (m.y < TOP_H || m.y > GRID_Y0)) nad = false;
        glajenje(uiHover[id], nad ? 1.0f : 0.0f, 18, dt);
        glajenje(uiPress[id], (nad && IsMouseButtonDown(MOUSE_LEFT_BUTTON)) ? 1.0f : 0.0f, 30, dt);
        if (nad) roka = true;
    }

    // ---- drsnik za prag ----
    Rectangle pot = drsnikPot();
    Rectangle zona = uiRect(U_DRSNIK);
    bool nadDrsnik = CheckCollisionPointRec(m, zona);
    if (klik && nadDrsnik) S.vlecem = true;
    if (!IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
        if (S.vlecem && S.prag != S.pragPrejsnji) {
            char b[64]; snprintf(b, sizeof b, "Prag nastavljen na %d", S.prag);
            dnevnik(1, b);
        }
        if (S.vlecem) S.pragPrejsnji = S.prag;
        S.vlecem = false;
    }
    if (S.vlecem) S.prag = (int)Clamp(roundf((m.x - pot.x) / pot.width * 100.0f), 0, 100);
    glajenje(S.drsnikR, (S.vlecem ? 12.0f : (nadDrsnik ? 11.0f : 8.0f)), 22, dt);
    if (nadDrsnik) roka = true;

    // ---- klik na gumbe plošče ----
    if (klik) {
        if (uiAktiven(U_SKENIRAJ) && CheckCollisionPointRec(m, uiRect(U_SKENIRAJ))) {
            skeniraj(false); dnevnik(3, "Skeniranje začeto");
        } else if (uiAktiven(U_SLOP2) && CheckCollisionPointRec(m, uiRect(U_SLOP2))) {
            dodajSlop2(); obvesti("Slop 2.0: dodani 4 novi posnetki");
        } else if (uiAktiven(U_STIKALO) && CheckCollisionPointRec(m, uiRect(U_STIKALO))) {
            S.analiza = !S.analiza;
            dnevnik(3, S.analiza ? "Analiza kanala vklopljena" : "Analiza kanala izklopljena");
        }
        for (int k = 0; k < 9; k++)
            if (m.y >= TOP_H && m.y <= GRID_Y0 && CheckCollisionPointRec(m, uiRect(U_CHIP0 + k))) S.aktivniChip = k;
    }

    // ---- pomikanje feeda (kolesce nastavi cilj, položaj se gladko približuje) ----
    if (m.x < PX && m.x > GUIDE_W && !S.skeniranje) S.scrollCilj -= GetMouseWheelMove() * 90;
    if (!S.skeniranje) S.scrollCilj = Clamp(S.scrollCilj, 0, maxScroll());
    glajenje(S.scroll, S.scrollCilj, 14, dt);
    S.scroll = Clamp(S.scroll, 0, maxScroll());

    // ---- katera kartica je pod miško ----
    S.hoverKartica = -1;
    if (m.x >= GUIDE_W && m.x < PX - 10 && m.y >= GRID_Y0)
        for (int i = 0; i < (int)S.videi.size(); i++)
            if (S.videi[i].pojav > 0.3f && CheckCollisionPointRec(m, karticaRect(i))) S.hoverKartica = i;
    if (S.hoverKartica >= 0) roka = true;

    // klik na kartico = napaka filtra
    if (klik && S.hoverKartica >= 0 && !S.skeniranje && S.videi[S.hoverKartica].pregledan) {
        Video &v = S.videi[S.hoverKartica];
        v.napaka = !v.napaka;
        v.tresenje = 0.5f;
        dnevnik(4, v.napaka ? "Označeno kot napaka: " + v.naslov : "Oznaka napake odstranjena: " + v.naslov);
    }

    // ---- animacija skeniranja ----
    if (S.skeniranje) {
        float hitrost = (vsebinaVisina() + 40) / 1.2f;       // cel feed v ~1,2 s
        S.zarek += hitrost * dt;
        for (int i = 0; i < (int)S.videi.size(); i++) {
            float sredina = GRID_PAD + (i / 3) * PITCH + THUMB_H / 2.0f;
            Video &v = S.videi[i];
            if (!v.pregledan && S.zarek >= sredina) {
                oceniPosnetek(v);                              // <-- logika filtra
                v.sjaj = 0.8f;
                if (v.blokiran) zabeleziBlokado(v); else v.prov = 1.8f;
            }
        }
        S.scrollCilj = Clamp(S.zarek - 300, 0, maxScroll());
        if (S.zarek > vsebinaVisina() + 20) {
            for (auto &v : S.videi) if (!v.pregledan) oceniPosnetek(v);
            S.skeniranje = false;
            zabeleziKonecSkeniranja();
        }
    }

    // ---- animacije kartic ----
    for (int i = 0; i < (int)S.videi.size(); i++) {
        Video &v = S.videi[i];
        glajenje(v.hover, (i == S.hoverKartica) ? 1.0f : 0.0f, 14, dt);
        if (v.pregledan && v.blokiran) { v.blur = min(1.0f, v.blur + dt / 0.4f); v.pop += dt; }
        else { v.blur = 0; v.pop = 0; }
        v.sjaj = max(0.0f, v.sjaj - dt);
        v.prov = max(0.0f, v.prov - dt);
        v.tresenje = max(0.0f, v.tresenje - dt);
        if (v.pojav < 1) v.pojav = min(1.0f, v.pojav + dt);
    }

    // ---- animacije plošče ----
    glajenje(S.analizaAnim, S.analiza ? 1.0f : 0.0f, 14, dt);
    int pr = steviloPregledanih(), bl = steviloBlokiranih();
    glajenje(S.pPr, (float)pr, 9, dt);
    glajenje(S.pBl, (float)bl, 9, dt);
    glajenje(S.pDov, (float)(pr - bl), 9, dt);
    glajenje(S.pNat, natancnost(), 8, dt);
    if (bl != S.znackaSt) { S.znackaSt = bl; S.znackaPop = 0; }
    S.znackaPop = min(1.0f, S.znackaPop + dt / 0.45f);
    for (auto &d : S.dnevnik) d.starost += dt;
    if (S.toastCas >= 0) { S.toastCas += dt; if (S.toastCas > 3.4f) S.toastCas = -1; }

    SetMouseCursor(roka ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
}

// ===================================================== 6. RISANJE: LIKI ======
void trikotnik(Vector2 a, Vector2 b, Vector2 c, Color col) {
    DrawTriangle(a, b, c, col);
    DrawTriangle(a, c, b, col);   // obe smeri, da ni težav z orientacijo
}
// zaobljen pravokotnik s polmerom v pikslih
void rr(float x, float y, float w, float h, float rad, Color c) {
    if (w <= 0 || h <= 0 || c.a == 0) return;
    float m = min(w, h) / 2;
    DrawRectangleRounded({x, y, w, h}, min(1.0f, rad / m), 10, c);
}
// obris zaobljenega pravokotnika (debelina t) - deluje enako v vseh verzijah raylib
void obris(float x, float y, float w, float h, float rad, float t, Color c) {
    if (c.a == 0) return;
    rad = min(rad, min(w, h) / 2);
    DrawRectangleRec({x + rad, y, w - 2 * rad, t}, c);
    DrawRectangleRec({x + rad, y + h - t, w - 2 * rad, t}, c);
    DrawRectangleRec({x, y + rad, t, h - 2 * rad}, c);
    DrawRectangleRec({x + w - t, y + rad, t, h - 2 * rad}, c);
    if (rad > t * 0.5f) {
        DrawRing({x + rad, y + rad}, rad - t, rad, 180, 270, 12, c);
        DrawRing({x + w - rad, y + rad}, rad - t, rad, 270, 360, 12, c);
        DrawRing({x + w - rad, y + h - rad}, rad - t, rad, 0, 90, 12, c);
        DrawRing({x + rad, y + h - rad}, rad - t, rad, 90, 180, 12, c);
    }
}
// zaobli vogale slike (slika je pravokotna, vogale prekrijemo z barvo ozadja)
void maskaKotov(float x, float y, float w, float h, float rad, Color bg) {
    if (rad < 0.5f) return;
    const int N = 8;
    float kot[4][2] = {{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}};
    float sred[4][2] = {{x + rad, y + rad}, {x + w - rad, y + rad}, {x + w - rad, y + h - rad}, {x + rad, y + h - rad}};
    float zac[4] = {180, 270, 0, 90};
    for (int c = 0; c < 4; c++)
        for (int i = 0; i < N; i++) {
            float a1 = (zac[c] + 90.0f * i / N) * DEG2RAD, a2 = (zac[c] + 90.0f * (i + 1) / N) * DEG2RAD;
            Vector2 p1 = {sred[c][0] + rad * cosf(a1), sred[c][1] + rad * sinf(a1)};
            Vector2 p2 = {sred[c][0] + rad * cosf(a2), sred[c][1] + rad * sinf(a2)};
            trikotnik({kot[c][0], kot[c][1]}, p1, p2, bg);
        }
}
// mehek sij (več krogov z majhno prosojnostjo)
void sij(float x, float y, float r, Color c, int koraki = 8) {
    for (int i = 0; i < koraki; i++) {
        float t = (float)(i + 1) / koraki;
        DrawCircleV({x, y}, r * (1.0f - t * 0.85f), Fade(c, c.a / 255.0f * 0.9f / koraki * 1.6f));
    }
}
void elipsa(float x, float y, float rh, float rv, Color c) { DrawEllipse((int)x, (int)y, rh, rv, c); }

// ---- ikone (vse iz primitivov) ----
void ikonaMeni(float cx, float cy, Color c) {
    for (int k = -1; k <= 1; k++) rr(cx - 9, cy + k * 6 - 1, 18, 2, 1, c);
}
void ikonaIskanje(float cx, float cy, Color c) {
    DrawRing({cx - 2, cy - 2}, 5.5f, 7.5f, 0, 360, 24, c);
    DrawLineEx({cx + 3.2f, cy + 3.2f}, {cx + 9, cy + 9}, 2.4f, c);
}
void ikonaMik(float cx, float cy, Color c) {
    rr(cx - 3.5f, cy - 10, 7, 13, 3.5f, c);
    DrawRing({cx, cy - 1}, 6, 7.5f, 0, 180, 14, c);
    DrawRectangleRec({cx - 1, cy + 6, 2, 4}, c);
    DrawRectangleRec({cx - 4, cy + 10, 8, 2}, c);
}
void ikonaPlus(float cx, float cy, Color c) {
    DrawRectangleRec({cx - 10, cy - 1, 20, 2}, c);
    DrawRectangleRec({cx - 1, cy - 10, 2, 20}, c);
}
void ikonaZvonec(float cx, float cy, Color c) {
    DrawCircleV({cx, cy - 3}, 6.5f, c);
    trikotnik({cx - 6.5f, cy - 3}, {cx + 6.5f, cy - 3}, {cx + 9.5f, cy + 6}, c);
    trikotnik({cx - 6.5f, cy - 3}, {cx + 9.5f, cy + 6}, {cx - 9.5f, cy + 6}, c);
    DrawCircleV({cx, cy + 9}, 2.2f, c);
    DrawRectangleRec({cx - 1, cy - 11, 2, 3}, c);
}
void ikonaDomov(float cx, float cy, Color c, Color bg) {
    trikotnik({cx - 12, cy - 1}, {cx, cy - 11}, {cx + 12, cy - 1}, c);
    DrawRectangleRec({cx - 8, cy - 2, 16, 12}, c);
    DrawRectangleRec({cx - 2.5f, cy + 3, 5, 7}, bg);
}
void ikonaShorts(float cx, float cy, Color c, Color bg) {
    rr(cx - 6.5f, cy - 11, 13, 22, 4, c);
    trikotnik({cx - 2, cy - 4}, {cx - 2, cy + 4}, {cx + 4, cy}, bg);
}
void ikonaNarocnine(float cx, float cy, Color c, Color bg) {
    rr(cx - 8, cy - 11, 16, 2, 1, c);
    rr(cx - 10, cy - 7, 20, 2, 1, c);
    rr(cx - 11, cy - 3, 22, 14, 3, c);
    trikotnik({cx - 3, cy}, {cx - 3, cy + 8}, {cx + 4, cy + 4}, bg);
}
void ikonaVi(float cx, float cy, Color c, Color bg) {
    DrawRing({cx, cy}, 9.5f, 11.5f, 0, 360, 28, c);
    DrawCircleV({cx, cy - 3}, 3.6f, c);
    DrawCircleSector({cx, cy + 9.5f}, 7, 180, 360, 12, c);
    DrawRing({cx, cy}, 11.5f, 14, 0, 360, 28, bg);
}
void ikonaPike(float cx, float cy, Color c) { for (int k = -1; k <= 1; k++) DrawCircleV({cx, cy + k * 5.5f}, 1.7f, c); }
void ikonaKljukica(float cx, float cy, float s, Color c, float debelina = 2) {
    DrawLineEx({cx - 3.5f * s, cy}, {cx - 1 * s, cy + 3 * s}, debelina, c);
    DrawLineEx({cx - 1 * s, cy + 3 * s}, {cx + 4 * s, cy - 3.2f * s}, debelina, c);
}
void ikonaBlok(float cx, float cy, float r, float debelina, Color c) {   // prepovedan znak
    DrawRing({cx, cy}, r - debelina, r, 0, 360, 24, c);
    DrawLineEx({cx - r * 0.7f, cy + r * 0.7f}, {cx + r * 0.7f, cy - r * 0.7f}, debelina, c);
}

// Logotip: vodomec (kingfisher) v krogu
void narisiLogo(float cx, float cy, float r) {
    DrawCircleV({cx, cy}, r, TURKIZNA);
    DrawCircleV({cx, cy}, r - max(1.5f, r * 0.1f), NAVY2);
    trikotnik({cx - 0.35f * r, cy + 0.05f * r}, {cx - 0.75f * r, cy + 0.55f * r}, {cx - 0.15f * r, cy + 0.35f * r}, NAVY3);   // rep
    elipsa(cx - 0.05f * r, cy + 0.12f * r, 0.48f * r, 0.33f * r, TURKIZNA);     // telo
    elipsa(cx + 0.12f * r, cy + 0.28f * r, 0.30f * r, 0.15f * r, ORANZNA);      // trebuh
    elipsa(cx - 0.15f * r, cy + 0.05f * r, 0.30f * r, 0.17f * r, NAVY3);        // krilo
    DrawCircleV({cx + 0.28f * r, cy - 0.22f * r}, 0.27f * r, TURKIZNA);         // glava
    trikotnik({cx + 0.45f * r, cy - 0.33f * r}, {cx + 0.45f * r, cy - 0.12f * r}, {cx + 0.98f * r, cy - 0.23f * r}, ORANZNA);   // kljun
    DrawCircleV({cx + 0.36f * r, cy - 0.28f * r}, 0.075f * r, BELA);            // oko
    DrawCircleV({cx + 0.38f * r, cy - 0.28f * r}, 0.035f * r, NAVY);
}

// ---------------------------------------------------- sličice (procedurno) ---
// Vsaka tema je majhna "slika" iz likov. Koordinate so v odstotkih (0-100).
void narisiTemo(const Video &v, float W, float H) {
    auto X = [&](float p) { return p * W / 100.0f; };
    auto Y = [&](float p) { return p * H / 100.0f; };
    auto P = [&](float x, float y) { return Vector2{X(x), Y(y)}; };
    auto C = [](int r, int g, int b) { return Color{(unsigned char)r, (unsigned char)g, (unsigned char)b, 255}; };
    auto G = [&](float y0, float y1, Color a, Color b) {   // navpični prelivi med y0 % in y1 %
        DrawRectangleGradientV(0, (int)Y(y0), (int)W, (int)(Y(y1) - Y(y0)) + 1, a, b);
    };
    switch (v.tema) {
    case T_GORE: {
        G(0, 100, C(28, 52, 110), C(246, 176, 140));
        sij(X(72), Y(34), Y(28), Fade(C(255, 225, 180), 0.8f));
        DrawCircleV(P(72, 34), Y(8), C(255, 240, 215));
        trikotnik(P(-5, 100), P(25, 40), P(58, 100), C(88, 106, 160));
        trikotnik(P(40, 100), P(70, 48), P(105, 100), C(78, 96, 150));
        trikotnik(P(10, 100), P(46, 16), P(90, 100), C(32, 44, 86));
        trikotnik(P(46, 16), P(90, 100), P(53, 100), C(22, 32, 66));       // senca
        Vector2 sn[6] = {P(46, 16), P(35.5f, 41), P(40, 35), P(46, 44), P(51, 36), P(57.5f, 41)};   // snežna kapa
        for (int i = 0; i < 5; i++) trikotnik(sn[0], sn[i + 1], sn[i + 2 > 5 ? 5 : i + 2], C(244, 248, 255));
        trikotnik(P(46, 16), P(57.5f, 41), P(54, 30), C(205, 215, 235));
        trikotnik(P(70, 48), P(63, 66), P(76, 64), C(235, 240, 250));
        for (int i = 0; i < 11; i++) {                                    // smreke
            float x = 3 + i * 9.4f, h = 16 + (i % 3) * 4;
            trikotnik(P(x - 3, 100), P(x, 100 - h), P(x + 3, 100), C(12, 28, 40));
            trikotnik(P(x - 2.2f, 100 - h * 0.45f), P(x, 100 - h * 1.1f), P(x + 2.2f, 100 - h * 0.45f), C(12, 28, 40));
        }
    } break;
    case T_MORJE: {
        float hue = (float)v.barva;
        G(0, 56, C(70, 60, 140), C(255, 160, 100));
        sij(X(50), Y(56), Y(40), Fade(C(255, 200, 120), 0.7f));
        DrawCircleSector(P(50, 56), Y(14), 180, 360, 24, C(255, 236, 190));
        trikotnik(P(-5, 56), P(14, 40), P(34, 56), C(60, 56, 110));
        trikotnik(P(60, 56), P(82, 42), P(105, 56), C(60, 56, 110));
        G(56, 100, ColorFromHSV(hue, 0.65f, 0.60f), ColorFromHSV(hue, 0.85f, 0.22f));
        for (int i = 0; i < 9; i++)                                       // odsev sonca
            elipsa(X(50), Y(60 + i * 4.2f), X(10 - i * 0.9f), Y(0.9f), Fade(C(255, 230, 170), 0.75f - i * 0.07f));
        for (int i = 0; i < 7; i++) elipsa(X(8 + i * 15), Y(66 + (i % 3) * 9), X(4), Y(0.7f), Fade(BELA, 0.25f));
        if (v.varianta == 1) {                                            // otok s cerkvico (Bled)
            elipsa(X(24), Y(70), X(11), Y(4.5f), C(34, 78, 56));
            DrawRectangleRec({X(22.5f), Y(58), X(3), Y(11)}, C(244, 232, 210));
            trikotnik(P(21.5f, 58), P(24, 49), P(26.5f, 58), C(190, 60, 50));
        } else {                                                          // reka Soča: skale
            trikotnik(P(0, 100), P(14, 74), P(36, 100), C(34, 70, 62));
            trikotnik(P(70, 100), P(88, 78), P(104, 100), C(30, 62, 56));
        }
    } break;
    case T_HRANA: {
        G(0, 100, C(255, 170, 70), C(190, 50, 40));
        DrawRectangleRec({0, Y(76), W, Y(24)}, C(112, 66, 42));
        for (int i = 0; i < 5; i++) DrawRectangleRec({0, Y(80 + i * 4.5f), W, 2}, Fade(BLACK, 0.18f));
        elipsa(X(50), Y(76), X(28), Y(4), Fade(BLACK, 0.3f));                // senca
        rr(X(24), Y(40), X(52), Y(36), Y(8), C(48, 48, 56));                  // lonec
        rr(X(26), Y(42), X(5), Y(30), X(2), Fade(BELA, 0.14f));
        DrawCircleV(P(22, 49), Y(4), C(70, 70, 80)); DrawCircleV(P(78, 49), Y(4), C(70, 70, 80));
        elipsa(X(50), Y(40), X(26), Y(6), C(76, 76, 88));
        elipsa(X(50), Y(40.5f), X(23.5f), Y(4.6f), C(196, 66, 28));          // golaž
        for (int i = 0; i < 8; i++) elipsa(X(36 + i * 4), Y(39.5f + (i % 2) * 1.6f), X(2.2f), Y(1.3f), C(240, 140, 40));
        for (int i = 0; i < 6; i++) DrawCircleV(P(39 + i * 4.6f, 41), 4, C(80, 150, 60));
        for (int k = 0; k < 6; k++)                                          // para
            DrawCircleV(P(42 + (k % 3) * 8 + sinf(k * 1.7f) * 2, 31 - k * 4.8f), Y(3.4f + k * 0.7f), Fade(BELA, 0.26f - k * 0.035f));
        DrawLineEx(P(72, 18), P(58, 42), 9, C(196, 134, 74));
        elipsa(X(73), Y(17), X(2.6f), Y(5), C(196, 134, 74));
    } break;
    case T_GLASBA: {
        bool harm = v.varianta == 1;
        G(0, 100, harm ? C(70, 30, 20) : C(40, 22, 96), harm ? C(180, 70, 40) : C(130, 36, 126));
        trikotnik(P(50, -5), P(14, 72), P(86, 72), Fade(BELA, 0.09f));
        int n = 14;
        for (int i = 0; i < n; i++) {                                         // klaviatura
            float kx = i * (100.0f / n);
            DrawRectangleRec({X(kx) + 1, Y(70), X(100.0f / n) - 2, Y(32)}, i == 5 ? C(120, 230, 240) : C(240, 240, 244));
        }
        for (int i = 0; i < n - 1; i++) if (i % 7 != 2 && i % 7 != 6)
            DrawRectangleRec({X((i + 1) * (100.0f / n)) - X(1.6f), Y(70), X(3.2f), Y(19)}, C(24, 20, 34));
        const float nx[5] = {58, 72, 84, 66, 92}, ny[5] = {32, 22, 40, 52, 56};
        for (int i = 0; i < 5; i++) {                                         // note
            float s = 1.0f - (i % 2) * 0.2f;
            Color nc = i % 2 ? C(255, 120, 190) : C(255, 214, 90);
            elipsa(X(nx[i]), Y(ny[i]), X(2.6f * s), Y(3.1f * s), nc);
            DrawRectangleRec({X(nx[i]) + X(2.2f * s), Y(ny[i]) - Y(15 * s), 5, Y(15 * s)}, nc);
            DrawLineEx({X(nx[i]) + X(2.2f * s) + 4, Y(ny[i]) - Y(15 * s)}, {X(nx[i]) + X(5.5f * s), Y(ny[i]) - Y(8 * s)}, 5, nc);
        }
    } break;
    case T_NARAVA: {
        G(0, 100, C(255, 196, 96), C(240, 100, 60));
        sij(X(30), Y(50), Y(46), Fade(C(255, 235, 170), 0.8f));
        DrawCircleV(P(30, 50), Y(20), C(255, 232, 160));
        elipsa(X(22), Y(112), X(70), Y(34), C(96, 70, 40));
        elipsa(X(88), Y(112), X(60), Y(28), C(70, 52, 34));
        DrawRectangleRec({X(69), Y(52), X(1.6f), Y(30)}, C(34, 24, 18));                       // akacija
        DrawLineEx(P(69.8f, 58), P(60, 48), 6, C(34, 24, 18)); DrawLineEx(P(69.8f, 58), P(80, 46), 6, C(34, 24, 18));
        elipsa(X(69), Y(47), X(15), Y(5.5f), C(34, 38, 22)); elipsa(X(61), Y(50), X(8), Y(3.5f), C(34, 38, 22));
        for (int i = 0; i < 4; i++) {                                                           // ptice
            Vector2 p = P(16 + i * 9.0f, 20 + (i % 2) * 7);
            DrawLineEx(p, {p.x + 12, p.y + 7}, 3, C(40, 30, 26)); DrawLineEx({p.x + 12, p.y + 7}, {p.x + 24, p.y}, 3, C(40, 30, 26));
        }
        DrawCircleV(P(18, 80), Y(5), C(40, 30, 24)); DrawCircleV(P(24, 80), Y(5), C(40, 30, 24));  // radovedne oči
        DrawCircleV(P(18, 80), Y(2.8f), BELA); DrawCircleV(P(24, 80), Y(2.8f), BELA);
        DrawCircleV(P(18.6f, 80.5f), Y(1.3f), BLACK); DrawCircleV(P(24.6f, 80.5f), Y(1.3f), BLACK);
    } break;
    case T_MESTO: {
        G(0, 100, C(118, 140, 172), C(216, 224, 234));
        const float bx[8] = {0, 11, 23, 36, 49, 62, 75, 88}, bh[8] = {50, 62, 44, 70, 52, 60, 46, 56};
        for (int i = 0; i < 8; i++) {
            float x = bx[i], w = 11.5f, top = 100 - bh[i];
            DrawRectangleRec({X(x), Y(top), X(w), Y(100 - top)}, C(64 + (i % 3) * 8, 74 + (i % 3) * 8, 100 + (i % 3) * 8));
            for (int r = 0; r < 6; r++) for (int c = 0; c < 3; c++)
                if (((r * 3 + c + i) % 3) != 0)
                    DrawRectangleRec({X(x + 1.4f + c * 3.4f), Y(top + 4 + r * 7), X(2), Y(3.6f)}, C(255, 214, 130));
        }
        DrawRectangleGradientV(0, (int)Y(34), (int)W, (int)Y(48), Fade(BELA, 0.0f), Fade(BELA, 0.60f));     // megla
        DrawRectangleGradientV(0, (int)Y(60), (int)W, (int)Y(40), Fade(C(220, 228, 238), 0.0f), Fade(C(220, 228, 238), 0.8f));
        for (int k = 0; k < 6; k++) {                                                                       // tržni šotori
            Color sc = k % 2 ? C(236, 236, 240) : C(210, 50, 50);
            trikotnik(P(k * 17 - 1, 82), P(k * 17 + 8.5f, 72), P(k * 17 + 18, 82), sc);
        }
        DrawRectangleRec({0, Y(88), W, Y(12)}, C(86, 86, 98));
    } break;
    case T_SPORT: {
        G(0, 100, C(216, 112, 40), C(146, 66, 28));
        for (int i = 0; i < 8; i++) DrawRectangleRec({X(i * 12.5f), 0, X(6.25f), H}, Fade(BELA, 0.04f));
        DrawRing(P(46, 100), Y(34), Y(36), 180, 360, 48, Fade(BELA, 0.8f));
        DrawRectangleRec({0, Y(97), W, 3}, Fade(BELA, 0.8f));
        DrawRectangleRec({X(60), Y(10), X(26), Y(26)}, Fade(BELA, 0.92f));                // obroč
        DrawRectangleRec({X(66), Y(20), X(14), Y(13)}, Fade(C(255, 110, 40), 0.9f));
        DrawRectangleRec({X(68), Y(22), X(10), Y(9)}, Fade(BELA, 0.95f));
        elipsa(X(73), Y(41), X(7.5f), Y(2.6f), C(255, 92, 30));
        elipsa(X(73), Y(41), X(5.6f), Y(1.6f), C(146, 66, 28));
        for (int i = 0; i < 6; i++) DrawLineEx(P(66 + i * 2.8f, 42), P(68.5f + i * 1.5f, 56), 2, Fade(BELA, 0.8f));
        float cx = X(28), cy = Y(66), r = Y(20);                                          // žoga
        DrawCircleV({cx, cy}, r, C(238, 118, 30));
        DrawLineEx({cx - r, cy}, {cx + r, cy}, 4, C(60, 28, 12)); DrawLineEx({cx, cy - r}, {cx, cy + r}, 4, C(60, 28, 12));
        DrawRing({cx - r * 1.05f, cy}, r * 0.78f, r * 0.78f + 4, -50, 50, 20, C(60, 28, 12));
        DrawRing({cx + r * 1.05f, cy}, r * 0.78f, r * 0.78f + 4, 130, 230, 20, C(60, 28, 12));
        DrawRing({cx, cy}, r - 3, r, 0, 360, 32, C(60, 28, 12));
    } break;
    case T_VRT: {
        G(0, 78, C(140, 208, 240), C(214, 242, 206));
        sij(X(88), Y(14), Y(22), Fade(C(255, 240, 160), 0.9f));
        DrawCircleV(P(88, 14), Y(7), C(255, 238, 140));
        DrawRectangleRec({0, Y(76), W, Y(24)}, C(104, 70, 42));
        DrawRectangleRec({0, Y(74), W, Y(5)}, C(76, 160, 62));
        for (int i = 0; i < 6; i++) {
            float x = 10 + i * 16.5f, h = 28 + (i % 3) * 7;
            DrawRectangleRec({X(x) - 3, Y(76 - h), 6, Y(h)}, C(50, 130, 50));
            elipsa(X(x) + X(3.5f), Y(76 - h * 0.45f), X(3.6f), Y(2.2f), C(70, 160, 60));
            elipsa(X(x) - X(3.5f), Y(76 - h * 0.30f), X(3.6f), Y(2.2f), C(70, 160, 60));
            Color pc[3] = {C(255, 120, 170), C(255, 210, 60), C(240, 80, 70)};
            for (int p = 0; p < 7; p++) {
                float a = p * 2 * PI / 7;
                DrawCircleV({X(x) + cosf(a) * Y(5.2f), Y(76 - h) + sinf(a) * Y(5.2f)}, Y(3.6f), pc[i % 3]);
            }
            DrawCircleV({X(x), Y(76 - h)}, Y(3.2f), C(120, 70, 30));
        }
        for (int i = 0; i < 8; i++) DrawRectangleRec({X(2 + i * 13), Y(86), X(6), Y(2.4f)}, Fade(BLACK, 0.18f));
    } break;
    case T_RETRO: {
        float hue = v.varianta ? 190.f : 0.f; (void)hue;
        G(0, 62, C(24, 8, 64), C(252, 70, 140));
        for (int i = 0; i < 24; i++) DrawCircleV(P((float)((i * 37) % 100), (float)((i * 23) % 40)), 1.6f, Fade(BELA, 0.6f));
        sij(X(50), Y(46), Y(38), Fade(C(255, 90, 160), 0.7f));
        DrawCircleV(P(50, 46), Y(22), C(255, 204, 60));
        for (int i = 0; i < 6; i++) DrawRectangleRec({X(26), Y(46 + 3 + i * 3.6f), X(48), Y(0.8f + i * 0.5f)}, C(240 - i * 4, 70, 130));
        trikotnik(P(-5, 62), P(14, 48), P(32, 62), C(40, 12, 80)); trikotnik(P(66, 62), P(84, 50), P(105, 62), C(40, 12, 80));
        G(62, 100, C(34, 8, 76), C(8, 0, 28));
        for (int i = 0; i < 7; i++) DrawRectangleRec({0, Y(62 + (i * i) * 0.8f + i * 0.6f), W, 2}, Fade(C(0, 220, 240), 0.75f));
        for (int i = -8; i <= 8; i++) DrawLineEx(P(50, 62), P(50 + i * 13.0f, 100), 2, Fade(C(0, 220, 240), 0.6f));
    } break;
    case T_ZDRAVJE: {
        DrawRectangle(0, 0, (int)W + 1, (int)H + 1, C(190, 14, 38));
        for (int i = 0; i < 16; i++) {                                                    // žarki
            float a1 = i * 2 * PI / 16, a2 = a1 + PI / 16;
            trikotnik(P(50, 50), {X(50) + cosf(a1) * W, Y(50) + sinf(a1) * W}, {X(50) + cosf(a2) * W, Y(50) + sinf(a2) * W}, C(255, 70, 60));
        }
        sij(X(50), Y(50), Y(60), Fade(C(255, 220, 80), 0.7f));
        DrawCircleV(P(64, 54), Y(27), C(250, 250, 250));
        rr(X(64) - Y(6), Y(54) - Y(19), Y(12), Y(38), 8, C(214, 24, 44));
        rr(X(64) - Y(19), Y(54) - Y(6), Y(38), Y(12), 8, C(214, 24, 44));
        trikotnik(P(88, 18), P(96, 30), P(80, 30), C(255, 230, 40));                      // opozorilni trikotnik
        DrawRectangleRec({X(87.2f), Y(21), X(1.6f), Y(5)}, C(60, 20, 20));
        DrawCircleV(P(88, 28), 3.5f, C(60, 20, 20));
    } break;
    case T_KOLO: {
        G(0, 100, C(62, 72, 94), C(30, 34, 48));
        for (int i = 0; i < 5; i++) DrawRectangleRec({0, Y(14 + i * 15), W, 2}, Fade(BELA, 0.05f));
        DrawRectangleRec({0, Y(84), W, Y(16)}, C(36, 38, 50));
        float R = Y(21), ry = Y(66), rx = X(30), fx = X(72);
        DrawRing({rx, ry}, R - 5, R, 0, 360, 48, C(235, 235, 240)); DrawRing({fx, ry}, R - 5, R, 0, 360, 48, C(235, 235, 240));
        for (int k = 0; k < 8; k++) {
            float a = k * PI / 4;
            DrawLineEx({rx, ry}, {rx + cosf(a) * R, ry + sinf(a) * R}, 1.5f, Fade(BELA, 0.5f));
            DrawLineEx({fx, ry}, {fx + cosf(a) * R, ry + sinf(a) * R}, 1.5f, Fade(BELA, 0.5f));
        }
        Vector2 B = {X(47), ry}, S1 = {X(41), Y(40)}, H1 = {X(65), Y(40)};
        Color fr = ORANZNA;
        DrawLineEx({rx, ry}, B, 8, fr); DrawLineEx(B, S1, 8, fr); DrawLineEx(S1, {rx, ry}, 8, fr);
        DrawLineEx(S1, H1, 8, fr); DrawLineEx(H1, B, 8, fr); DrawLineEx(H1, {fx, ry}, 8, fr);
        DrawLineEx(H1, {X(68), Y(31)}, 7, C(220, 220, 228)); DrawLineEx({X(68), Y(31)}, {X(73), Y(32)}, 7, C(220, 220, 228));
        DrawLineEx({X(38), Y(37)}, {X(45), Y(37)}, 9, C(30, 30, 38));
        DrawCircleV({rx, ry}, 6, C(200, 200, 210)); DrawCircleV({fx, ry}, 6, C(200, 200, 210));
        DrawLineEx(P(84, 36), P(94, 12), 11, C(190, 194, 206));                           // ključ
        DrawRing(P(95, 9), Y(5), Y(8.5f), 0, 360, 24, C(190, 194, 206));
    } break;
    case T_GRAD: {
        G(0, 100, C(40, 30, 84), C(214, 122, 110));
        for (int i = 0; i < 20; i++) DrawCircleV(P((float)((i * 53) % 100), (float)((i * 17) % 45)), 1.6f, Fade(BELA, 0.7f));
        sij(X(84), Y(22), Y(24), Fade(C(255, 240, 200), 0.6f));
        DrawCircleV(P(84, 22), Y(8), C(255, 244, 214));
        elipsa(X(50), Y(118), X(78), Y(38), C(30, 62, 52));
        Color zid = C(74, 64, 98), sen = C(54, 46, 78);
        DrawRectangleRec({X(36), Y(46), X(28), Y(40)}, zid);
        DrawRectangleRec({X(24), Y(34), X(11), Y(52)}, sen); DrawRectangleRec({X(65), Y(34), X(11), Y(52)}, sen);
        trikotnik(P(22.5f, 34), P(29.5f, 14), P(36.5f, 34), C(176, 54, 74)); trikotnik(P(63.5f, 34), P(70.5f, 14), P(77.5f, 34), C(176, 54, 74));
        for (int i = 0; i < 5; i++) DrawRectangleRec({X(36 + i * 5.8f), Y(42), X(3.4f), Y(4.6f)}, zid);
        for (int i = 0; i < 2; i++) DrawRectangleRec({X(24 + i * 41) + X(1), Y(30), X(9), Y(4)}, sen);
        DrawRectangleRec({X(46), Y(66), X(8), Y(20)}, C(26, 20, 30)); DrawCircleSector(P(50, 66), X(4), 180, 360, 14, C(26, 20, 30));
        for (int i = 0; i < 3; i++) { DrawRectangleRec({X(28.5f) + i * 0, Y(44 + i * 12), X(3), Y(5.5f)}, C(255, 210, 100)); DrawRectangleRec({X(68.5f), Y(44 + i * 12), X(3), Y(5.5f)}, C(255, 210, 100)); }
        DrawRectangleRec({X(48.6f), Y(52), X(2.8f), Y(6)}, C(255, 210, 100));
    } break;
    case T_FITNES: {
        G(0, 100, C(0, 178, 196), C(8, 80, 124));
        for (int i = 0; i < 10; i++) {
            float a1 = i * 2 * PI / 10, a2 = a1 + PI / 10;
            trikotnik(P(50, 62), {X(50) + cosf(a1) * W, Y(62) + sinf(a1) * W}, {X(50) + cosf(a2) * W, Y(62) + sinf(a2) * W}, Fade(BELA, 0.07f));
        }
        DrawRectangleRec({X(16), Y(58), X(68), Y(7)}, C(214, 220, 232));
        for (int i = 0; i < 12; i++) DrawRectangleRec({X(36 + i * 2.4f), Y(58), 2, Y(7)}, Fade(BLACK, 0.12f));
        rr(X(14), Y(34), X(8), Y(56), 10, C(247, 148, 29)); rr(X(22.5f), Y(42), X(5.5f), Y(40), 8, C(220, 120, 14));
        rr(X(78), Y(34), X(8), Y(56), 10, C(247, 148, 29)); rr(X(72), Y(42), X(5.5f), Y(40), 8, C(220, 120, 14));
        for (int i = 0; i < 3; i++) { DrawCircleV(P(18 + i * 22.0f, 20 + (i % 2) * 6), Y(2.2f), Fade(BELA, 0.8f)); trikotnik(P(18 + i * 22.0f - 1.6f, 20 + (i % 2) * 6), P(18 + i * 22.0f, 14 + (i % 2) * 6), P(18 + i * 22.0f + 1.6f, 20 + (i % 2) * 6), Fade(BELA, 0.8f)); }
    } break;
    }
    // zatemnitev zgoraj (za berljiv napis) in napis kot na pravih YouTube sličicah
    DrawRectangleGradientV(0, 0, (int)W + 1, (int)(H * 0.42f), Fade(BLACK, 0.55f), Fade(BLACK, 0.0f));
    if (!v.napis.empty()) {
        float sz = 64;
        while (sirina(v.napis, sz, true) > W * 0.62f && sz > 30) sz -= 2;
        Color nc = (v.tema == T_ZDRAVJE) ? C(255, 230, 40) : BELA;
        tekst(v.napis, W * 0.05f + 4, H * 0.05f + 4, sz, Fade(BLACK, 0.55f), true);
        tekst(v.napis, W * 0.05f, H * 0.05f, sz, nc, true);
    }
}

// Sličico narišemo ENKRAT v RenderTexture, zamegljeno različico pa dobimo z
// zaporednim pomanjševanjem (bilinearno) - tako je zamegljevanje hitro tudi v brskalniku.
void pripraviSlicico(Video &v) {
    v.slika = LoadRenderTexture(TEXW, TEXH);
    SetTextureFilter(v.slika.texture, TEXTURE_FILTER_BILINEAR);
    BeginTextureMode(v.slika);
    ClearBackground(BLACK);
    narisiTemo(v, (float)TEXW, (float)TEXH);
    BeginBlendMode(BLEND_ADDITIVE);                 // poskrbi, da je slika popolnoma neprosojna
    DrawRectangle(0, 0, TEXW, TEXH, BLACK);
    EndBlendMode();
    EndTextureMode();
    // zamegljena različica: 524x294 -> 262x147 -> 131x74 -> 65x37 -> 33x19
    RenderTexture2D prej = v.slika;
    int sirine[4] = {KW, KW / 2, KW / 4, KW / 8}, visine[4] = {THUMB_H, THUMB_H / 2, THUMB_H / 4, THUMB_H / 8};
    RenderTexture2D vmes[3];
    for (int i = 0; i < 4; i++) {
        RenderTexture2D cilj = LoadRenderTexture(sirine[i], visine[i]);
        SetTextureFilter(cilj.texture, TEXTURE_FILTER_BILINEAR);
        BeginTextureMode(cilj);
        DrawTexturePro(prej.texture, {0, 0, (float)prej.texture.width, -(float)prej.texture.height},
                       {0, 0, (float)sirine[i], (float)visine[i]}, {0, 0}, 0, WHITE);
        EndTextureMode();
        if (i < 3) vmes[i] = cilj; else v.zamegl = cilj;
        prej = cilj;
    }
    for (int i = 0; i < 3; i++) UnloadRenderTexture(vmes[i]);
    v.imaSliko = true;
}

// ==================================================== 7. RISANJE YOUTUBA =====
// majhen krožec z začetnico kanala
void avatar(const string &ime, float cx, float cy, float r, Color tint) {
    unsigned h = 7;
    for (unsigned char c : ime) h = h * 31 + c;
    Color c = ColorFromHSV((float)(h % 360), 0.55f, 0.62f);
    c.a = tint.a;
    DrawCircleV({cx, cy}, r, c);
    size_t len = 1;                                   // prva črka (UTF-8)
    unsigned char b = (unsigned char)ime[0];
    if (b >= 0xF0) len = 4; else if (b >= 0xE0) len = 3; else if (b >= 0xC0) len = 2;
    tekstC(ime.substr(0, len), cx, cy, r * 0.95f, Fade(BELA, tint.a / 255.0f), true);
}

void narisiKartico(int i) {
    Video &v = S.videi[i];
    float e = easeOutCubic(v.pojav / 0.5f);
    if (e <= 0.002f || !v.imaSliko) return;
    Rectangle k = karticaRect(i);
    float tr = 0;
    if (v.tresenje > 0) tr = sinf(v.tresenje * 70) * 5.0f * (v.tresenje / 0.5f);   // tresenje ob oznaki napake
    float x = k.x + tr, y = k.y + (1 - e) * 28;
    if (y > OKNO_H || y + KH < GRID_Y0) return;
    float a = e;                                                    // splošna prosojnost
    float hv = v.hover;
    // --- sličica (ob hoverju se malo poveča in vogali se zmanjšajo) ---
    float rad = Lerp(12, 3, hv), sc = 1 + 0.03f * hv;
    float tw = KW * sc, th = THUMB_H * sc, tx = x - (tw - KW) / 2, ty = y - (th - THUMB_H) / 2;
    Rectangle dst = {tx, ty, tw, th};
    DrawTexturePro(v.slika.texture, {0, 0, (float)v.slika.texture.width, -(float)v.slika.texture.height}, dst, {0, 0}, 0, Fade(BELA, a));
    if (v.blur > 0.001f) {
        DrawTexturePro(v.zamegl.texture, {0, 0, (float)v.zamegl.texture.width, -(float)v.zamegl.texture.height}, dst, {0, 0}, 0, Fade(BELA, a * v.blur));
        DrawRectangleRec(dst, Fade(Color{6, 14, 28, 255}, 0.5f * v.blur * a));
    }
    // rdeča črta "že ogledano"
    if (v.ogledano > 0 && !v.blokiran) {
        DrawRectangleRec({tx, ty + th - 4, tw, 4}, Fade(Color{80, 80, 80, 255}, 0.7f * a));
        DrawRectangleRec({tx, ty + th - 4, tw * v.ogledano, 4}, Fade(YT_RDECA, a));
    }
    maskaKotov(tx, ty, tw, th, rad, YT_BG);

    // --- učinki ob skeniranju ---
    if (v.sjaj > 0) {                                                // turkizen utrip, ko žarek doseže kartico
        float s = clamp01(v.sjaj / 0.8f);
        obris(tx - 3, ty - 3, tw + 6, th + 6, rad + 3, 6, Fade(TURKIZNA, 0.25f * s));
        obris(tx, ty, tw, th, rad, 2, Fade(TURKIZNA, s));
    }
    if (v.blur > 0.001f) obris(tx, ty, tw, th, rad, 2, Fade(TURKIZNA, v.blur * a));
    if (v.napaka) obris(tx, ty, tw, th, rad, 3, Fade(ORANZNA, a));
    if (v.tresenje > 0) obris(tx - 2, ty - 2, tw + 4, th + 4, rad + 2, 4, Fade(ORANZNA, 0.6f * v.tresenje / 0.5f));

    // --- trajanje (ostane tudi na blokiranem) ---
    char buf[48];
    if (v.trajanje >= 3600) snprintf(buf, sizeof buf, "%d:%02d:%02d", v.trajanje / 3600, (v.trajanje / 60) % 60, v.trajanje % 60);
    else snprintf(buf, sizeof buf, "%d:%02d", v.trajanje / 60, v.trajanje % 60);
    float bw = sirina(buf, 12, true) + 10;
    rr(tx + tw - bw - 6, ty + th - 24 - (v.ogledano > 0 ? 3 : 0), bw, 18, 4, Fade(BLACK, 0.8f * a));
    tekst(buf, tx + tw - bw - 1, ty + th - 22 - (v.ogledano > 0 ? 3 : 0), 12, Fade(BELA, a), true);

    // --- slop ocena (zgoraj desno) ---
    if (v.pregledan) {
        if (S.analiza) snprintf(buf, sizeof buf, "Slop %d · kanal +%d", v.ocena, v.ocenaKanala);
        else snprintf(buf, sizeof buf, "Slop %d", v.ocena);
        float pw = sirina(buf, 12, true) + 16;
        Color bg = v.blokiran ? ORANZNA : Color{6, 22, 44, 255};
        rr(tx + tw - pw - 8, ty + 8, pw, 20, 10, Fade(bg, 0.92f * a));
        tekst(buf, tx + tw - pw, ty + 11, 12, Fade(v.blokiran ? NAVY : TURKIZNA, a), true);
    }
    // --- NOVO (zgoraj desno, pod oceno) ---
    if (v.novo) {
        float nw = sirina("NOVO", 11, true) + 14;
        float ny = ty + 8 + (v.pregledan ? 25 : 0);
        rr(tx + tw - nw - 8, ny, nw, 18, 9, Fade(TURKIZNA, a));
        tekst("NOVO", tx + tw - nw - 1, ny + 3, 11, Fade(NAVY, a), true);
    }
    // --- blokirano: oranžna oznaka (pop animacija) + razlog ---
    if (v.blur > 0.01f && v.pregledan && v.blokiran) {
        float s = easeOutBack((v.pop - 0.12f) / 0.4f);
        if (s > 0.01f) {
            float cx = tx + tw / 2, cy = ty + th / 2 - 8;
            string oz = "Blokirano – AI vsebina";
            float pw = (sirina(oz, 14, true) + 50) * s, ph = 34 * s;
            rr(cx - pw / 2 + 1, cy - ph / 2 + 3, pw, ph, ph / 2, Fade(BLACK, 0.35f * clamp01(s)));
            rr(cx - pw / 2, cy - ph / 2, pw, ph, ph / 2, ORANZNA);
            ikonaBlok(cx - pw / 2 + 19 * s, cy, 8 * s, 2.2f * s, NAVY);
            tekst(oz, cx - pw / 2 + 33 * s, cy - 0.60f * 14 * s, 14 * s, NAVY, true);
            string rz = skrajsaj("Razlog: " + v.razlog, 13, true, KW - 20);
            float ra = clamp01((v.pop - 0.3f) / 0.3f);
            tekst(rz, cx - sirina(rz, 13, true) / 2 + 1, cy + 28 + 1, 13, Fade(BLACK, 0.6f * ra), true);
            tekst(rz, cx - sirina(rz, 13, true) / 2, cy + 28, 13, Fade(BELA, ra), true);
        }
    }
    // --- spodaj levo: oznaka napake ali "Preverjeno" ---
    if (v.napaka) {
        string t = "Označeno kot napaka";
        float pw = sirina(t, 12, true) + 30;
        float sp = (v.tresenje > 0) ? 1 + 0.12f * sinf(v.tresenje * 30) : 1;
        rr(tx + 8, ty + th - 30 - (v.ogledano > 0 ? 3 : 0), pw * sp, 22, 11, ORANZNA);
        ikonaBlok(tx + 20, ty + th - 19 - (v.ogledano > 0 ? 3 : 0), 5.5f, 1.6f, NAVY);
        tekst(t, tx + 30, ty + th - 27 - (v.ogledano > 0 ? 3 : 0), 12, NAVY, true);
    } else if (v.prov > 0 && !v.blokiran) {
        float al = clamp01(v.prov / 0.6f) * clamp01((1.8f - v.prov) / 0.15f);
        string t = "Preverjeno";
        float pw = sirina(t, 12, true) + 30;
        rr(tx + 8, ty + th - 30 - (v.ogledano > 0 ? 3 : 0), pw, 22, 11, Fade(Color{0, 120, 140, 255}, 0.95f * al * a));
        DrawCircleV({tx + 20, ty + th - 19 - (v.ogledano > 0 ? 3 : 0)}, 6.5f, Fade(BELA, al * a));
        ikonaKljukica(tx + 20, ty + th - 19.5f - (v.ogledano > 0 ? 3 : 0), 1.3f, Fade(Color{0, 120, 140, 255}, al * a), 1.8f);
        tekst(t, tx + 31, ty + th - 27 - (v.ogledano > 0 ? 3 : 0), 12, Fade(BELA, al * a), true);
    }

    // --- besedilo pod sličico (zatemni se, ko je blokirano) ---
    float d = a * (1 - 0.45f * v.blur);
    float ty0 = y + THUMB_H + 12;
    avatar(v.kanal, x + 18, ty0 + 18, 18, Fade(BELA, d));
    float bx = x + 48, bmax = KW - 48 - 22;
    if (v.naslovVrste.empty()) v.naslovVrste = prelomi(v.naslov, 14, true, bmax, 2);
    float yy = ty0 - 1;
    for (auto &l : v.naslovVrste) { tekst(l, bx, yy, 14, Fade(YT_TEKST, d), true); yy += 19; }
    yy += 1;
    tekst(skrajsaj(v.kanal, 13, false, bmax - 20), bx, yy, 13, Fade(YT_SEK, d));
    if (v.overjen) {
        float kx = bx + min(sirina(v.kanal, 13), bmax - 20) + 9;
        DrawCircleV({kx, yy + 8.5f}, 5.5f, Fade(YT_SEK, d));
        ikonaKljukica(kx, yy + 8.2f, 1.05f, Fade(YT_BG, d), 1.6f);
    }
    yy += 17;
    tekst(v.ogledi + " · " + v.cas, bx, yy, 13, Fade(YT_SEK, d));
    yy += 19;
    // znaki sloparije (Clarity jih pokaže pod posnetkom)
    string znaki;
    auto dodaj = [&](bool ali, const char *t) { if (ali) znaki += (znaki.empty() ? "" : " · ") + string(t); };
    dodaj(v.roke, "Čudne roke"); dodaj(v.glas, "Robotski glas"); dodaj(v.kadri, "Ponavljajoči kadri");
    dodaj(v.novKanal, "Nov kanal"); dodaj(v.veliko, "Veliko objav na dan");
    if (znaki.empty()) tekst("Brez očitnih znakov sloparije", bx, yy, 12, Fade(TURKIZNA, d * 0.85f));
    else tekst(skrajsaj(znaki, 12, false, bmax + 14), bx, yy, 12, Fade(ORANZNA, d * 0.95f));
    yy += 16;
    if (S.analiza) {
        char kb[96];
        snprintf(kb, sizeof kb, "Kanal: %d objav/dan · star %d dni · glas na %d %s", v.objavDan, v.starostDni, v.glasKanali, v.glasKanali == 1 ? "kanalu" : "kanalih");
        tekst(skrajsaj(kb, 12, false, bmax + 14), bx, yy, 12, Fade(SVETLO, d * 0.9f));
    }
    // tri pike (meni) - pokažejo se ob hoverju
    if (hv > 0.02f) for (int q = -1; q <= 1; q++) DrawCircleV({x + KW - 8, ty0 + 9 + q * 5.0f}, 1.7f, Fade(YT_TEKST, hv * d));
}

void narisiMrezo() {
    BeginScissorMode(GUIDE_W, GRID_Y0, PX - GUIDE_W, OKNO_H - GRID_Y0);
    for (int i = 0; i < (int)S.videi.size(); i++) narisiKartico(i);
    // turkizni žarek skeniranja: svetel trak z "repom" navzgor
    if (S.skeniranje) {
        int w = PX - GUIDE_W;
        int by = (int)(GRID_Y0 + S.zarek - S.scroll);
        DrawRectangleGradientV(GUIDE_W, by - 110, w, 110, Fade(TURKIZNA, 0.0f), Fade(TURKIZNA, 0.30f));
        DrawRectangleGradientV(GUIDE_W, by, w, 22, Fade(TURKIZNA, 0.22f), Fade(TURKIZNA, 0.0f));
        DrawRectangle(GUIDE_W, by - 2, w, 4, TURKIZNA);
        DrawRectangle(GUIDE_W, by - 1, w, 2, Fade(BELA, 0.85f));
    }
    // tanka drsna vrstica
    float ms = maxScroll();
    if (ms > 0) {
        float h = OKNO_H - GRID_Y0 - 8, th = max(40.0f, h * (OKNO_H - GRID_Y0) / vsebinaVisina());
        float ty = GRID_Y0 + 4 + (h - th) * (S.scroll / ms);
        rr(PX - 8, ty, 4, th, 2, Fade(BELA, 0.22f));
    }
    EndScissorMode();
}

void narisiZgoraj() {
    DrawRectangle(0, 0, PX, TOP_H, YT_BG);
    Rectangle r;
    // hamburger
    r = uiRect(U_MENI);
    DrawCircleV({r.x + 20, r.y + 20}, 20, Fade(YT_HOVER, uiHover[U_MENI]));
    ikonaMeni(r.x + 20, r.y + 20, YT_TEKST);
    // logotip YouTube
    rr(68, 17, 30, 22, 6, YT_RDECA);
    trikotnik({79, 22}, {79, 34}, {89, 28}, BELA);
    tekst("YouTube", 103, 14, 20, YT_TEKST, true);
    tekst("SI", 103 + sirina("YouTube", 20, true) + 2, 12, 11, YT_SEK);
    // iskalnik
    rr(250, 8, 436, 40, 20, Color{48, 48, 48, 255});
    rr(251, 9, 434, 38, 19, Color{18, 18, 18, 255});
    float hs = uiHover[U_ISKANJE];
    rr(622, 9, 63, 38, 19, mix(Color{34, 34, 34, 255}, Color{52, 52, 52, 255}, hs));
    DrawRectangleRec({622, 9, 20, 38}, mix(Color{34, 34, 34, 255}, Color{52, 52, 52, 255}, hs));
    DrawRectangleRec({622, 9, 1, 38}, Color{48, 48, 48, 255});
    ikonaIskanje(654, 28, YT_TEKST);
    tekst("Iskanje", 272, 17, 16, YT_SEK);
    // mikrofon
    r = uiRect(U_MIK);
    DrawCircleV({r.x + 20, r.y + 20}, 20, mix(YT_SIV, YT_HOVER, uiHover[U_MIK]));
    ikonaMik(r.x + 20, r.y + 20, YT_TEKST);
    // Clarity (pripeta razširitev) z oranžno značko
    r = uiRect(U_CLARITY);
    float ch = uiHover[U_CLARITY];
    DrawCircleV({r.x + 18, r.y + 18}, 19, Fade(YT_HOVER, ch));
    if (S.skeniranje) DrawRing({r.x + 18, r.y + 18}, 17, 19.5f, 0, 360, 28, Fade(TURKIZNA, 0.5f + 0.5f * sinf((float)GetTime() * 10)));
    narisiLogo(r.x + 18, r.y + 18, 14);
    if (S.znackaSt > 0) {
        float s = easeOutBack(S.znackaPop);
        char b[8]; snprintf(b, sizeof b, "%d", S.znackaSt);
        float bw = max(16.0f, sirina(b, 11, true) + 10) * s;
        rr(r.x + 36 - bw / 2 - 2, r.y - 1, bw, 16 * s, 8 * s, ORANZNA);
        if (s > 0.5f) tekstC(b, r.x + 36 - 2, r.y + 7, 11 * s, NAVY, true);
    }
    // ustvari, zvonec, avatar
    r = uiRect(U_PLUS);
    DrawCircleV({r.x + 20, r.y + 20}, 20, Fade(YT_HOVER, uiHover[U_PLUS]));
    ikonaPlus(r.x + 20, r.y + 20, YT_TEKST);
    r = uiRect(U_ZVONEC);
    DrawCircleV({r.x + 20, r.y + 20}, 20, Fade(YT_HOVER, uiHover[U_ZVONEC]));
    ikonaZvonec(r.x + 20, r.y + 20, YT_TEKST);
    rr(r.x + 21, r.y + 4, 20, 15, 7.5f, YT_RDECA);
    tekstC("9+", r.x + 31, r.y + 11.5f, 11, BELA, true);
    r = uiRect(U_AVATAR);
    DrawCircleV({r.x + 16, r.y + 16}, 16, Color{142, 36, 170, 255});
    tekstC("F", r.x + 16, r.y + 16, 16, BELA, true);
    if (uiHover[U_AVATAR] > 0.01f) DrawRing({r.x + 16, r.y + 16}, 14.5f, 16.5f, 0, 360, 24, Fade(BELA, 0.5f * uiHover[U_AVATAR]));
}

void narisiGuide() {
    DrawRectangle(0, TOP_H, GUIDE_W, OKNO_H - TOP_H, YT_BG);
    const char *imena[4] = {"Domov", "Shorts", "Naročnine", "Vi"};
    for (int k = 0; k < 4; k++) {
        Rectangle r = uiRect(U_GUIDE0 + k);
        float h = uiHover[U_GUIDE0 + k];
        Color bg = mix(k == 0 ? YT_SIV : YT_BG, YT_SIV, h);
        rr(r.x, r.y, r.width, r.height, 10, bg);
        float cx = r.x + r.width / 2, cy = r.y + 26;
        if (k == 0) ikonaDomov(cx, cy, YT_TEKST, bg);
        if (k == 1) ikonaShorts(cx, cy, YT_TEKST, bg);
        if (k == 2) ikonaNarocnine(cx, cy, YT_TEKST, bg);
        if (k == 3) ikonaVi(cx, cy, YT_TEKST, bg);
        tekstC(imena[k], cx, r.y + 54, 11, YT_TEKST);
    }
}

void narisiCipe() {
    DrawRectangle(GUIDE_W, TOP_H, PX - GUIDE_W, CHIP_H, YT_BG);
    for (int k = 0; k < 9; k++) {
        Rectangle r = uiRect(U_CHIP0 + k);
        float h = uiHover[U_CHIP0 + k];
        bool akt = (k == S.aktivniChip);
        Color bg = akt ? YT_TEKST : mix(YT_SIV, YT_HOVER, h);
        float sc = 1 - 0.03f * uiPress[U_CHIP0 + k];
        rr(r.x + r.width * (1 - sc) / 2, r.y + r.height * (1 - sc) / 2, r.width * sc, r.height * sc, 8, bg);
        tekstC(CHIPI[k], r.x + r.width / 2, r.y + r.height / 2, 14, akt ? YT_BG : YT_TEKST, akt);
    }
}

void narisiToast() {
    if (S.toastCas < 0) return;
    float t = S.toastCas;
    float vstop = easeOutCubic(t / 0.35f), izstop = clamp01((3.4f - t) / 0.4f);
    float al = min(vstop, izstop);
    float w = sirina(S.toast, 14, true) + 70, h = 44;
    float cx = (GUIDE_W + PX) / 2.0f, x = cx - w / 2, y = OKNO_H - 64 + (1 - vstop) * 24;
    rr(x + 1, y + 4, w, h, 10, Fade(BLACK, 0.4f * al));
    rr(x, y, w, h, 10, Fade(Color{241, 241, 241, 255}, al));
    narisiLogo(x + 24, y + h / 2, 12);
    tekst(S.toast, x + 46, y + h / 2 - 0.60f * 14, 14, Fade(Color{15, 15, 15, 255}, al), true);
}

// ======================================================= 8. PLOŠČA CLARITY ===
// gumb s hover in pritisk animacijo
void narisiGumb(int id, const string &t, Color bg, Color fg) {
    Rectangle r = uiRect(id);
    bool akt = uiAktiven(id);
    float h = uiHover[id], p = uiPress[id], sc = 1 - 0.03f * p;
    float w = r.width * sc, hh = r.height * sc, x = r.x + (r.width - w) / 2, y = r.y + (r.height - hh) / 2;
    Color c = akt ? mix(bg, BELA, 0.16f * h) : NAVY3;
    if (akt && h > 0.01f) rr(x - 3, y - 2, w + 6, hh + 6, 13, Fade(bg, 0.22f * h));
    rr(x, y, w, hh, 10, c);
    tekstC(t, x + w / 2, y + hh / 2, 16 * sc, akt ? fg : SVETLO, true);
}

void ikonaDogodka(int vrsta, float cx, float cy) {
    if (vrsta == 0) ikonaBlok(cx, cy, 6.5f, 1.8f, ORANZNA);
    else if (vrsta == 1) { DrawRectangleRec({cx - 6, cy - 0.8f, 12, 1.8f}, TURKIZNA); DrawCircleV({cx + 2, cy}, 3.2f, TURKIZNA); }
    else if (vrsta == 2) { DrawCircleV({cx, cy}, 6.5f, ORANZNA); DrawRectangleRec({cx - 3.5f, cy - 0.8f, 7, 1.8f}, NAVY); DrawRectangleRec({cx - 0.8f, cy - 3.5f, 1.8f, 7}, NAVY); }
    else if (vrsta == 3) { DrawRing({cx - 1, cy - 1}, 3.2f, 5, 0, 360, 16, TURKIZNA); DrawLineEx({cx + 2.6f, cy + 2.6f}, {cx + 6, cy + 6}, 1.8f, TURKIZNA); }
    else if (vrsta == 4) { DrawCircleV({cx, cy}, 6.5f, ORANZNA); DrawRectangleRec({cx - 0.9f, cy - 3.8f, 1.8f, 4.8f}, NAVY); DrawCircleV({cx, cy + 3.2f}, 1.1f, NAVY); }
    else { DrawCircleV({cx, cy}, 6.5f, TURKIZNA); ikonaKljukica(cx, cy - 0.3f, 1.2f, NAVY, 1.8f); }
}

void narisiPlosco() {
    DrawRectangleGradientV(PX, 0, OKNO_W - PX, OKNO_H, NAVY, Color{8, 21, 40, 255});
    DrawRectangle(PX, 0, 2, OKNO_H, TURKIZNA);
    DrawRectangleGradientH(PX - 10, 0, 10, OKNO_H, Fade(BLACK, 0.0f), Fade(BLACK, 0.35f));
    int L = PX + 24;                                         // levi rob vsebine
    char buf[64];
    // --- glava ---
    narisiLogo(PX + 46, 40, 24);
    tekst("Clarity", PX + 80, 18, 22, BELA, true);
    tekst("· by Halcyon", PX + 80 + sirina("Clarity", 22, true) + 6, 25, 13, TURKIZNA);
    float puls = 0.55f + 0.45f * sinf((float)GetTime() * 3);
    DrawCircleV({PX + 86.0f, 59}, 6, Fade(ZELENA, 0.25f * puls));
    DrawCircleV({PX + 86.0f, 59}, 3.2f, ZELENA);
    tekst("Aktiven na youtube.com", PX + 98, 52, 13, SVETLO);
    DrawRectangleRec({(float)L, 82, 292, 1}, NAVY3);

    // --- prag ---
    tekst("Prag slop ocene", L, 98, 16, BELA, true);
    snprintf(buf, sizeof buf, "%d", S.prag);
    tekst(buf, L + 292 - sirina(buf, 34, true), 90, 34, TURKIZNA, true);
    Rectangle pot = drsnikPot();
    rr(pot.x, pot.y, pot.width, pot.height, 3, NAVY3);
    rr(pot.x, pot.y, pot.width * S.prag / 100.0f, pot.height, 3, TURKIZNA);
    float kx = pot.x + pot.width * S.prag / 100.0f, ky = pot.y + 3;
    float hv = (S.drsnikR - 8) / 4.0f;
    DrawCircleV({kx, ky}, S.drsnikR + 7, Fade(TURKIZNA, 0.18f * hv));
    DrawCircleV({kx + 0, ky + 1.5f}, S.drsnikR + 1, Fade(BLACK, 0.3f));
    DrawCircleV({kx, ky}, S.drsnikR, BELA);
    DrawCircleV({kx, ky}, S.drsnikR * 0.58f, ORANZNA);
    tekst("0", pot.x, 162, 12, SVETLO);
    tekst("100", pot.x + pot.width - sirina("100", 12), 162, 12, SVETLO);
    tekst("Posnetki z oceno ≥ prag se blokirajo.", L, 180, 12, SVETLO);

    // --- gumbi ---
    narisiGumb(U_SKENIRAJ, S.skeniranje ? "Skeniranje …" : "Skeniraj", TURKIZNA, NAVY);
    narisiGumb(U_SLOP2, S.slop2Dodan ? "Slop 2.0 dodan" : "Slop 2.0", ORANZNA, NAVY);

    // --- stikalo "Analiza kanala" ---
    Rectangle vr = uiRect(U_STIKALO);
    float ta = S.analizaAnim, hh = uiHover[U_STIKALO];
    rr(vr.x, vr.y, vr.width, vr.height, 10, mix(NAVY2, Color{20, 52, 92, 255}, hh));
    obris(vr.x, vr.y, vr.width, vr.height, 10, 1.2f, mix(NAVY3, TURKIZNA, ta));
    tekst("Analiza kanala", vr.x + 14, vr.y + 11, 16, BELA, true);
    Rectangle sw = {vr.x + vr.width - 58, vr.y + 9, 44, 22};
    rr(sw.x, sw.y, sw.width, sw.height, 11, mix(NAVY3, TURKIZNA, ta));
    float kn = sw.x + 11 + ta * (sw.width - 22);
    DrawCircleV({kn, sw.y + 12.5f}, 9.5f, Fade(BLACK, 0.25f));
    DrawCircleV({kn, sw.y + 11}, 9, BELA);
    tekst(S.analiza ? "VKL" : "IZK", sw.x - 34, vr.y + 14, 12, mix(SVETLO, TURKIZNA, ta), true);
    tekst("Oceni se prišteje ocena kanala. Nato znova skeniraj.", L, 356, 12, SVETLO);

    // --- statistika ---
    tekst("Statistika", L, 380, 16, BELA, true);
    const char *oznake[3] = {"Pregledani", "Blokirani", "Dovoljeni"};
    float vred[3] = {S.pPr, S.pBl, S.pDov};
    Color barve[3] = {BELA, ORANZNA, TURKIZNA};
    for (int k = 0; k < 3; k++) {
        float tx = L + k * 100.0f;
        rr(tx, 402, 92, 62, 10, NAVY2);
        obris(tx, 402, 92, 62, 10, 1, NAVY3);
        rr(tx + 30, 459, 32, 3, 1.5f, Fade(barve[k], 0.8f));
        snprintf(buf, sizeof buf, "%d", (int)roundf(vred[k]));
        tekstC(buf, tx + 46, 420, 34, barve[k], true);
        tekstC(oznake[k], tx + 46, 450, 12, SVETLO);
    }
    // natančnost filtra (v2) z animirano črto
    int pr = steviloPregledanih();
    rr(L, 474, 292, 56, 10, NAVY2);
    obris(L, 474, 292, 56, 10, 1, NAVY3);
    tekst("Natančnost filtra", L + 14, 481, 14, BELA, true);
    if (pr) snprintf(buf, sizeof buf, "%.1f %%", S.pNat); else snprintf(buf, sizeof buf, "–");
    tekst(buf, L + 278 - sirina(buf, 22, true), 477, 22, TURKIZNA, true);
    rr(L + 14, 505, 264, 6, 3, NAVY3);
    if (pr) rr(L + 14, 505, 264 * S.pNat / 100.0f, 6, 3, TURKIZNA);
    snprintf(buf, sizeof buf, "označene napake: %d od %d", steviloNapak(), pr);
    tekst(buf, L + 14, 513, 12, SVETLO);

    // --- dnevnik ---
    tekst("Dnevnik", L, 542, 16, BELA, true);
    int n = (int)S.dnevnik.size();
    if (n == 0) tekst("Ni dogodkov. Pritisni Skeniraj.", L, 570, 12, SVETLO);
    for (int k = 0; k < 5 && k < n; k++) {
        const Dogodek &d = S.dnevnik[n - 1 - k];
        float vs = easeOutCubic(d.starost / 0.35f);
        float y = 568 + k * 22 + (1 - vs) * -10;
        float al = vs * (1.0f - 0.16f * k);
        DrawRectangleRec({(float)L, y - 3, 292, 20}, Fade(NAVY2, 0.0f));
        Dogodek dd = d; (void)dd;
        ikonaDogodka(d.vrsta, L + 8, y + 7);
        tekst(skrajsaj(d.besedilo, 12, false, 262), L + 24, y, 12, Fade(d.vrsta == 0 ? Color{255, 214, 160, 255} : SVETLO, al));
    }
    tekst("Klik na kartico = označi napako filtra", L, 700, 12, SVETLO);
    tekst("Kolesce miške = pomikanje feeda", L, 718, 12, SVETLO);
}

void narisiVse() {
    ClearBackground(YT_BG);
    narisiMrezo();
    narisiGuide();
    narisiCipe();
    narisiZgoraj();
    narisiToast();
    narisiPlosco();
}

void UpdateDrawFrame() {
    posodobi(GetFrameTime());
    BeginDrawing();
    narisiVse();
    EndDrawing();
}

// ================================================================ 9. TESTI ===
// Test brez okna: izpiše rezultate scenarijev v slovenščini.
int stNapacnih = 0;
void izpisiStanje() {
    for (auto &v : S.videi)
        printf("   %-48s ocena %3d  %-9s %s  (skrito: %s)\n", v.naslov.c_str(), v.ocena,
               v.blokiran ? "BLOKIRANO" : "dovoljeno", v.blokiran ? ("razlog: " + v.razlog).c_str() : "", v.isAI ? "AI" : "pravi");
}
void preveri(const char *id, const char *opis, int pricakovano, int dejansko) {
    bool ok = pricakovano == dejansko;
    if (!ok) stNapacnih++;
    printf("%s | %s | pričakovano: %d | dejansko: %d | %s\n", id, opis, pricakovano, dejansko, ok ? "USPEŠNO" : "NEUSPEŠNO");
}
int aiBlokiranih() { int n = 0; for (auto &v : S.videi) if (v.pregledan && v.blokiran && v.isAI) n++; return n; }
int slop2Blokiranih() { int n = 0; for (size_t i = 12; i < S.videi.size(); i++) if (S.videi[i].blokiran) n++; return n; }

int zagnaniTest() {
    printf("=== Clarity v3 - testi ===\n\n");
    // T1
    ustvariFeed(); S.prag = 50; S.analiza = false; skeniraj(true);
    printf("T1: prag 50, skeniranje (12 posnetkov, brez analize kanala)\n"); izpisiStanje();
    printf("   pregledani %d, blokirani %d, dovoljeni %d, natančnost (po skritem isAI) %.1f %%\n",
           steviloPregledanih(), steviloBlokiranih(), steviloPregledanih() - steviloBlokiranih(), pravaNatancnost());
    preveri("T1", "blokirani posnetki pri pragu 50", 5, steviloBlokiranih());
    // T2
    dodajSlop2(); S.analiza = false; skeniraj(true);
    printf("\nT2: Slop 2.0 + skeniranje BREZ analize kanala\n"); izpisiStanje();
    printf("   pregledani %d, blokirani %d, dovoljeni %d, natančnost (po skritem isAI) %.1f %%\n",
           steviloPregledanih(), steviloBlokiranih(), steviloPregledanih() - steviloBlokiranih(), pravaNatancnost());
    preveri("T2", "blokirani Slop 2.0 posnetki (ni jih ujel)", 0, slop2Blokiranih());
    // T3
    S.analiza = true; skeniraj(true);
    printf("\nT3: Slop 2.0 + skeniranje Z analizo kanala\n"); izpisiStanje();
    printf("   pregledani %d, blokirani %d, dovoljeni %d, natančnost (po skritem isAI) %.1f %%\n",
           steviloPregledanih(), steviloBlokiranih(), steviloPregledanih() - steviloBlokiranih(), pravaNatancnost());
    preveri("T3", "blokirani Slop 2.0 posnetki (vsi 4 ujeti)", 4, slop2Blokiranih());
    preveri("T3b", "vsi blokirani posnetki so res AI", steviloBlokiranih(), aiBlokiranih());
    // T4: robni primer
    S.analiza = false; S.prag = 100; skeniraj(true);
    printf("\nT4: prag 100 (robni primer), brez analize kanala -> blokirani %d\n", steviloBlokiranih());
    preveri("T4", "blokirani pri pragu 100", 0, steviloBlokiranih());
    // T5: natančnost glede na označene napake
    S.prag = 50; S.analiza = true; skeniraj(true);
    S.videi[0].napaka = true; S.videi[3].napaka = true;       // uporabnik označi 2 napaki
    printf("\nT5: 16 pregledanih, uporabnik označi 2 napaki -> natančnost %.1f %%\n", natancnost());
    preveri("T5", "natančnost v celih % (14/16 = 87,5 %, zaokroženo navzdol)", 87, (int)natancnost());
    // T6: prag 0 (robni primer na drugi strani)
    S.prag = 0; skeniraj(true);
    printf("\nT6: prag 0 -> blokirani %d od %d\n", steviloBlokiranih(), steviloPregledanih());
    preveri("T6", "blokirani pri pragu 0 (vsi)", 16, steviloBlokiranih());

    printf("\nSkupaj neuspešnih testov: %d\n", stNapacnih);
    return stNapacnih;
}

// ================================================================== main =====
int main(int argc, char **argv) {
    const char *slika = nullptr;
    bool test = false;
    float scrollArg = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--screenshot") && i + 1 < argc) slika = argv[++i];
        else if (!strcmp(argv[i], "--test")) test = true;
        else if (!strcmp(argv[i], "--prag") && i + 1 < argc) S.prag = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--scroll") && i + 1 < argc) scrollArg = (float)atof(argv[++i]);
        else if (!strcmp(argv[i], "--slop2")) { ustvariFeed(); dodajSlop2(); }
        else if (!strcmp(argv[i], "--channel")) S.analiza = true;
    }
    if (test) { return zagnaniTest(); }
    if (S.videi.empty()) ustvariFeed();
    S.pragPrejsnji = S.prag;
    S.analizaAnim = S.analiza ? 1.0f : 0.0f;

    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(OKNO_W, OKNO_H, "Clarity by Halcyon - demo");
    SetTargetFPS(60);
    naloziFonte();

    if (slika) {                       // način za posnetek zaslona (prikaže končno stanje animacij)
        skeniraj(true);
        for (auto &v : S.videi) if (v.blokiran) zabeleziBlokado(v);
        zabeleziKonecSkeniranja();
        S.scrollCilj = Clamp(scrollArg, 0, maxScroll());
        for (int k = 0; k < 90; k++) posodobi(0.02f);      // ~1,8 s animacij
        for (int k = 0; k < 3; k++) { BeginDrawing(); narisiVse(); EndDrawing(); }
        Image img = LoadImageFromScreen();
        ExportImage(img, slika);
        UnloadImage(img);
        CloseWindow();
        return 0;
    }

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(UpdateDrawFrame, 0, 1);
#else
    while (!WindowShouldClose()) UpdateDrawFrame();
#endif
    CloseWindow();
    return 0;
}
