#include "Niveau.h"
#include <algorithm>
#include <cmath>

namespace {
    constexpr float TEMPS_ALERTE = 0.84f;
    constexpr float VITESSE_CHUTE = 229.0f;
    constexpr float HAUTEUR_BLOC = 21.0f;

    const Color CONTOUR_SOL = {22, 42, 62, 255};
    const Color ANCRE_SOL = {66, 80, 94, 255};

    Rectangle calculerZoneBloc(const BlocChute &bloc) {
        return {bloc.x, 49.0f + (bloc.minuteur - TEMPS_ALERTE) * VITESSE_CHUTE, 23.0f, HAUTEUR_BLOC};
    }
}

Niveau::Niveau() : module(0), enInterieur(false) {
    chargerModule(0);
}

void Niveau::ajouterSolide(float x, float y, float largeur, float hauteur) {
    solides.push_back({x, y, largeur, hauteur});
}

void Niveau::ajouterBloc(float x, float solY) {
    blocs.push_back({x, solY, -1.0f, true});
}

void Niveau::chargerModule(int nouveauModule) {
    module = nouveauModule;
    enInterieur = false;
    solides.clear();
    pieges.clear();
    blocs.clear();
    drapeaux.clear();
    fiches.clear();

    if (module == 0) {
        ajouterSolide(0, 224, 282, 46);
        ajouterSolide(337, 224, 236, 46);
        ajouterSolide(632, 224, 728, 46);
        ajouterSolide(156, 179, 52, 13);
        ajouterSolide(217, 165, 90, 11);
        ajouterSolide(371, 176, 84, 11);
        ajouterSolide(496, 159, 54, 11);
        ajouterSolide(702, 179, 80, 13);
        pieges.push_back({506, 216, 32, 8});
        pieges.push_back({794, 216, 38, 8});
        ajouterBloc(680, 224);
    } else if (module == 1) {
        ajouterSolide(0, 224, 284, 46);
        ajouterSolide(340, 224, 74, 46);
        ajouterSolide(414, 123, 71, 147);
        ajouterSolide(485, 224, 176, 46);
        ajouterSolide(746, 224, 614, 46);
        ajouterSolide(166, 179, 88, 13);
        ajouterSolide(561, 171, 65, 13);
        ajouterSolide(796, 157, 65, 11);
        pieges.push_back({533, 216, 32, 8});
        pieges.push_back({854, 216, 39, 8});
        ajouterBloc(219, 179);
        ajouterBloc(621, 171);
    } else {
        const float decal = module == 2 ? 0.0f : 35.0f;
        ajouterSolide(0, 224, 295.0f + decal, 46);
        ajouterSolide(351.0f + decal, 224, 252, 46);
        ajouterSolide(680, 224, 680, 46);
        ajouterSolide(175, 179, 68, 13);
        ajouterSolide(289.0f + decal, 157, 45, 13);
        ajouterSolide(484, 178, 78, 13);
        ajouterSolide(610, 162, 60, 13);
        ajouterSolide(780, 181, 62, 13);
        pieges.push_back({459, 216, 30, 8});
        pieges.push_back({875, 216, 37, 8});
        ajouterBloc(437.0f + decal, 224);
        ajouterBloc(713, 224);
    }

    const float pont = 1404.0f + 7.0f * float(module);
    ajouterSolide(pont, 224, 248, 46);
    ajouterSolide(1716, 224, float(LARGEUR - 1716), 46);
    ajouterSolide(1050.0f + float(module) * 24.0f, 179, 72, 13);
    ajouterSolide(1239, 174, 64, 13);
    ajouterSolide(1621, 181, 57, 13);
    pieges.push_back({1127.0f + float(module) * 24.0f, 216, 31, 8});
    pieges.push_back({1840, 216, 43, 8});

    if (module == 1) {
        ajouterBloc(1543, 224);
        ajouterBloc(1978, 224);
    }
    if (module >= 2) ajouterBloc(1510, 224);
    if (module != 1) ajouterBloc(1946, 224);

    ajouterSolide(-20, 0, 20, 270);
    ajouterSolide(float(LARGEUR), 0, 20, 270);

    const Vector2 premier[] = {{406, 176}, {451, 123}, {310, 157}, {345, 157}};
    const Vector2 deuxieme[] = {{753, 179}, {829, 157}, {642, 162}, {642, 162}};
    drapeaux.push_back({premier[module], false});
    drapeaux.push_back({deuxieme[module], false});
    drapeaux.push_back({{1651, 181}, false});

    const Rectangle fiche0[] = {{178, 151, 16, 20}, {202, 151, 16, 20},
                                {197, 151, 16, 20}, {197, 151, 16, 20}};
    fiches.push_back({fiche0[module], true});
    fiches.push_back({{1259, 146, 16, 20}, true});
}

void Niveau::entrerSalleExamen() {
    enInterieur = true;
    solides.clear();
    pieges.clear();
    blocs.clear();
    ajouterSolide(0, 224, 480, 46);
    ajouterSolide(-20, 0, 20, 270);
    ajouterSolide(480, 0, 20, 270);
}

void Niveau::deposerBlocsExamen(float centre, int nombre, int direction, bool desDeuxCotes) {
    blocs.erase(remove_if(blocs.begin(), blocs.end(),
                               [](const BlocChute &b) { return !b.fixe; }),
                blocs.end());

    for (int i = 0; i < nombre; ++i) {
        const int decal = (desDeuxCotes && i == 2) ? -1 : i;
        const float x = clamp(centre + float(direction * 36 * decal) - 11.0f, 16.0f, 440.0f);
        blocs.push_back({x, float(SOL_Y), -0.24f * float(i), false});
    }
}

Vector2 Niveau::pointDeRetour(float xJoueur) const {
    const float points[] = {45.0f,
                            module == 1 ? 489.0f : (module == 3 ? 397.0f : 353.0f),
                            920.0f, 1440.0f, 1750.0f};
    float sur = points[0];
    for (float x : points) {
        if (xJoueur >= x + 22.0f) sur = x;
    }
    return {sur, float(SOL_Y)};
}

bool Niveau::mettreAJour(float xJoueur, bool enSalle, float dt) {
    bool alerte = false;
    for (BlocChute &bloc : blocs) {
        if (bloc.minuteur < 0.0f && !enSalle && bloc.fixe) {
            if (xJoueur > bloc.x - 70.0f && xJoueur < bloc.x + 23.0f) {
                bloc.minuteur = 0.0f;
                alerte = true;
            }
        } else {
            bloc.minuteur += dt;
        }
    }
    return alerte;
}

bool Niveau::touchePointes(Rectangle zoneJoueur) const {
    for (const Rectangle &p : pieges) {
        if (CheckCollisionRecs(zoneJoueur, p)) return true;
    }
    return false;
}

int Niveau::blocEnChuteDans(Rectangle zone) const {
    for (int i = 0; i < int(blocs.size()); ++i) {
        const BlocChute &b = blocs[i];
        const Rectangle corps = calculerZoneBloc(b);
        if (b.minuteur >= TEMPS_ALERTE && corps.y + corps.height <= b.solY &&
            CheckCollisionRecs(zone, corps)) {
            return i;
        }
    }
    return -1;
}

Rectangle Niveau::zoneBloc(int index) const {
    return calculerZoneBloc(blocs[index]);
}

void Niveau::casserBloc(int index) {
    if (index >= 0 && index < int(blocs.size())) {
        blocs[index].minuteur = 4.0f;
    }
}

bool Niveau::verifierDrapeau(Rectangle corpsJoueur) {
    bool nouveau = false;
    for (Drapeau &d : drapeaux) {
        if (!d.leve && fabs(corpsJoueur.y + corpsJoueur.height - d.position.y) < 1.5f &&
            fabs(corpsJoueur.x + corpsJoueur.width * 0.5f - d.position.x) <= 18.0f) {
            d.leve = true;
            nouveau = true;
        }
    }
    return nouveau;
}

int Niveau::compterDrapeauxLeves() const {
    int total = 0;
    for (const Drapeau &d : drapeaux) {
        if (d.leve) ++total;
    }
    return total;
}

bool Niveau::verifierFicheBonus(Rectangle corpsJoueur) {
    for (FicheBonus &f : fiches) {
        if (f.disponible && CheckCollisionRecs(corpsJoueur, f.zone)) {
            f.disponible = false;
            return true;
        }
    }
    return false;
}

void Niveau::dessinerFond(int cameraX, bool enSalle, float temps) const {
    if (enSalle) {
        if (texSalle.id != 0) {
            DrawTexturePro(texSalle, {0.0f, 0.0f, float(texSalle.width), float(texSalle.height)},
                           {0.0f, 0.0f, 480.0f, float(SOL_Y + 2)}, {}, 0.0f, {214, 218, 224, 255});
        } else {
            DrawRectangleGradientV(0, 0, 480, SOL_Y, {34, 44, 62, 255}, {22, 30, 44, 255});
        }
        DrawRectangleGradientV(0, 108, 480, 117, Fade(CONTOUR_SOL, 0.0f), Fade(CONTOUR_SOL, 0.42f));
        DrawRectangleGradientV(0, SOL_Y, 480, 46, {24, 38, 54, 255}, {12, 20, 34, 255});
        return;
    }

    const int top = 0;
    const int hauteur = SOL_Y - top + 8;
    DrawRectangleGradientV(0, top, 480, hauteur, {58, 80, 102, 255}, {54, 79, 89, 255});
    if (texCorridor.id != 0) {
        const float echelle = max(600.0f / float(texCorridor.width), float(hauteur) / float(texCorridor.height));
        const float largeur = echelle * float(texCorridor.width);
        const float h = echelle * float(texCorridor.height);
        const float pan = (largeur - 480.0f) * float(cameraX) / float(LARGEUR - 480);
        DrawTexturePro(texCorridor, {0.0f, 0.0f, float(texCorridor.width), float(texCorridor.height)},
                       {-pan, float(top) - (h - float(hauteur)) * 0.45f, largeur, h}, {}, 0.0f, WHITE);
        const Color air = module == 2 ? Color{52, 69, 99, 27} : Color{65, 84, 101, 56};
        DrawRectangle(0, top, 480, hauteur, air);
        DrawRectangleGradientV(0, 112, 480, 114, Fade(CONTOUR_SOL, 0.0f), Fade(CONTOUR_SOL, 0.50f));
    }
    DrawRectangleGradientV(0, SOL_Y, 480, 46, {27, 45, 61, 255}, {10, 20, 37, 255});

    if (module == 2 || module == 3) {
        const bool tempete = (module == 3);
        const int nbGouttes = tempete ? 38 : 18;
        for (int i = 0; i < nbGouttes; ++i) {
            const int gx = 480 - (i * 67 + int(temps * (tempete ? 125 : 75)) + cameraX / 4) % 492;
            const int gy = (i * 73 + int(temps * (tempete ? 155 : 124))) % SOL_Y;
            DrawLine(gx, gy, gx - (tempete ? 7 : 2), gy + 6, {197, 219, 231, (unsigned char)(tempete ? 115 : 90)});
        }
    }
}

void Niveau::dessinerPlateforme(Rectangle solide) const {
    const int x = int(solide.x);
    const int y = int(solide.y);
    const int w = int(solide.width);
    const int h = int(solide.height);

    if (h < 20) {
        DrawRectangle(x - 1, y - 1, w + 2, h + 2, CONTOUR_SOL);
        DrawRectangle(x, y, w, 2, {252, 232, 182, 255});
        DrawRectangle(x, y + 2, w, 2, {206, 168, 108, 255});
        DrawRectangle(x, y + 4, w, 1, CONTOUR_SOL);
        for (int joint = x + 18; joint < x + w - 4; joint += 18) {
            DrawRectangle(joint, y, 1, 4, {154, 118, 68, 255});
        }

        const int beamY = y + 5;
        const int beamH = max(4, h - 5);
        DrawRectangle(x, beamY, w, beamH, {28, 48, 70, 255});
        DrawRectangle(x, beamY, w, 1, {62, 98, 130, 255});
        DrawRectangle(x, y + h - 2, w, 2, {18, 32, 48, 255});

        for (int tx = x + 6; tx < x + w - 10; tx += 14) {
            DrawLine(tx, beamY + 1, tx + 6, y + h - 2, {52, 86, 118, 255});
            DrawLine(tx + 6, y + h - 2, tx + 12, beamY + 1, {42, 72, 102, 255});
        }

        DrawRectangle(x, beamY, 4, beamH, {44, 74, 102, 255});
        DrawRectangle(x + w - 4, beamY, 4, beamH, {44, 74, 102, 255});
        DrawRectangle(x + 1, beamY + 2, 2, 2, {244, 194, 78, 255});
        DrawRectangle(x + w - 3, beamY + 2, 2, 2, {244, 194, 78, 255});

        if (w >= 26) {
            DrawRectangle(x + 3, y + h, 5, 3, CONTOUR_SOL);
            DrawRectangle(x + w - 8, y + h, 5, 3, CONTOUR_SOL);
            DrawRectangle(x + 4, y + h, 3, 2, {118, 148, 168, 255});
            DrawRectangle(x + w - 7, y + h, 3, 2, {118, 148, 168, 255});
        }
        return;
    }

    DrawRectangleRec(solide, CONTOUR_SOL);
    if (texTuiles.id != 0) {
        const int idx = (module == 0 && h <= 46) ? 0 : 1;
        const float cell = float(texTuiles.width) / 4.0f;
        constexpr int rep = 36;
        for (int row = 0; row < h; row += rep) {
            for (int col = 0; col < w; col += rep) {
                const int cw = min(rep, w - col);
                const int ch = min(rep, h - row);
                DrawTexturePro(texTuiles,
                               {float(idx) * cell, 0.0f, cell * float(cw) / float(rep), cell * float(ch) / float(rep)},
                               {float(x + col), float(y + row), float(cw), float(ch)}, {}, 0.0f, WHITE);
            }
        }
    }

    DrawRectangle(x, y, w, 2, {255, 226, 162, 255});
    DrawRectangle(x, y + 2, w, 2, {190, 155, 99, 255});
    DrawRectangle(x, y + 4, w, 2, CONTOUR_SOL);
    for (int joint = x + 24; joint < x + w; joint += 32) {
        DrawRectangle(joint, y + 1, 1, 3, ANCRE_SOL);
    }
}

void Niveau::dessinerBloc(const BlocChute &bloc) const {
    if (bloc.minuteur < 0.0f) return;

    const int x = int(bloc.x);
    if (bloc.minuteur < TEMPS_ALERTE) {
        DrawRectangle(x, 68, 23, 2, {239, 106, 102, 255});
        for (int m = 85; m < int(bloc.solY) - 8; m += 14) {
            DrawRectangle(x + 11, m, 1, 4, {255, 154, 114, 130});
        }
        DrawText("!", x + 8, 52, 15, {254, 215, 112, 255});
        DrawRectangle(x, int(bloc.solY) - 2, 23, 2, {247, 123, 111, 255});
        DrawRectangle(x + 4, int(bloc.solY) - 4, 15, 2, {119, 66, 77, 190});
        return;
    }

    const Rectangle corps = calculerZoneBloc(bloc);
    if (corps.y + corps.height >= bloc.solY) return;

    if (texPieges.id != 0) {
        const float sw = float(texPieges.width) / 4.0f;
        for (int i = 0; i < 3; ++i) {
            DrawRectangle(x + 4 + 7 * i, int(corps.y) - 13 - i * 3, 1, 8 + i * 3, Fade(RAYWHITE, 0.55f));
        }
        DrawTexturePro(texPieges, {0.0f, 0.0f, sw, float(texPieges.height)}, corps, {}, 0.0f, WHITE);
        return;
    }

    DrawRectangleRec(corps, {95, 35, 52, 255});
    DrawRectangle(x + 2, int(corps.y) + 2, 19, 16, {190, 63, 79, 255});
    DrawText("NV", x + 4, int(corps.y) + 5, 10, RAYWHITE);
}

void Niveau::dessinerDrapeaux() const {
    static constexpr const char *GLYPH_A[7] = {
        "01110", "10001", "10001", "11111", "10001", "10001", "10001"
    };
    static constexpr const char *GLYPH_P[7] = {
        "11110", "10001", "10001", "11110", "10000", "10000", "10000"
    };

    for (const Drapeau &d : drapeaux) {
        const int x = int(d.position.x);
        const int y = int(d.position.y);
        const int haut = y - (d.leve ? 41 : 25);
        const Color contour = {18, 28, 44, 255};

        DrawRectangle(x - 6, y - 3, 13, 3, contour);
        DrawRectangle(x - 5, y - 2, 11, 1, {94, 120, 142, 255});
        DrawRectangle(x - 3, y - 5, 7, 2, contour);
        DrawRectangle(x - 2, y - 4, 5, 1, {158, 184, 204, 255});
        DrawRectangle(x - 1, y - 44, 3, 40, contour);
        DrawRectangle(x, y - 43, 1, 38, {236, 198, 116, 255});
        DrawRectangle(x - 2, y - 47, 5, 4, contour);
        DrawRectangle(x - 1, y - 46, 3, 2, {248, 214, 124, 255});

        const Color fond = d.leve ? Color{44, 194, 142, 255} : Color{216, 76, 66, 255};
        const Color clair = d.leve ? Color{112, 236, 190, 255} : Color{244, 128, 114, 255};
        const Color ombre = d.leve ? Color{24, 138, 96, 255} : Color{156, 44, 42, 255};
        const int fh = 15;

        DrawRectangle(x + 2, haut - 1, 20, fh + 2, contour);
        DrawRectangle(x + 3, haut, 18, fh, fond);
        DrawRectangle(x + 3, haut, 18, 2, clair);
        DrawRectangle(x + 3, haut + fh - 2, 18, 2, ombre);
        DrawRectangle(x + 1, haut + 2, 2, 2, {244, 194, 78, 255});
        DrawRectangle(x + 1, haut + fh - 4, 2, 2, {244, 194, 78, 255});

        const char *const *glyphe = d.leve ? GLYPH_P : GLYPH_A;
        const int gx = x + 9;
        const int gy = haut + 4;
        for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 5; ++col) {
                if (glyphe[row][col] == '1') {
                    DrawRectangle(gx + col + 1, gy + row + 1, 1, 1, contour);
                    DrawRectangle(gx + col, gy + row, 1, 1, {252, 246, 228, 255});
                }
            }
        }
    }
}

void Niveau::dessinerFiches() const {
    for (const FicheBonus &f : fiches) {
        if (!f.disponible) continue;
        const int x = int(f.zone.x);
        const int y = int(f.zone.y);
        DrawRectangle(x + 3, y + 3, 14, 18, {23, 29, 53, 255});
        DrawRectangle(x, y, 15, 19, {23, 29, 53, 255});
        DrawRectangle(x + 1, y + 1, 13, 17, {255, 242, 202, 255});
        DrawRectangle(x + 2, y + 2, 2, 15, {205, 135, 71, 255});
        for (int line = 0; line < 3; ++line) {
            DrawRectangle(x + 6, y + 4 + line * 3, 6 - line, 1, {36, 46, 73, 255});
        }
        DrawCircle(x + 11, y + 14, 5, {20, 94, 78, 255});
        DrawLine(x + 8, y + 14, x + 10, y + 16, WHITE);
        DrawLine(x + 10, y + 16, x + 14, y + 11, WHITE);
    }
}

void Niveau::dessinerPorteExamen() const {
    const int x = PORTE_X - 20;
    const int y = SOL_Y;
    const Color contour = CONTOUR_SOL;

    for (int row = 0; row < 10; ++row) {
        const int rw = 30 + row * 2;
        const int rx = x + 23 - rw / 2;
        const int ry = y - 74 + row;
        DrawRectangle(rx - 1, ry, rw + 2, 1, contour);
        const Color tuile = (row % 3 == 0) ? Color{68, 146, 108, 255}
                                           : ((row % 3 == 1) ? Color{44, 108, 78, 255} : Color{30, 78, 56, 255});
        DrawRectangle(rx, ry, rw, 1, tuile);
    }
    for (int tx = x + 6; tx <= x + 40; tx += 4) {
        DrawRectangle(tx, y - 69, 1, 5, {88, 172, 130, 255});
    }

    DrawRectangle(x - 2, y - 64, 50, 9, contour);
    DrawRectangle(x - 1, y - 63, 48, 4, {236, 224, 198, 255});
    DrawRectangle(x - 1, y - 59, 48, 3, {182, 86, 66, 255});

    DrawRectangle(x, y - 55, 46, 55, contour);
    DrawRectangle(x + 1, y - 54, 7, 52, {226, 212, 184, 255});
    DrawRectangle(x + 2, y - 52, 2, 48, {182, 86, 66, 255});
    DrawRectangle(x + 38, y - 54, 7, 52, {210, 196, 168, 255});
    DrawRectangle(x + 42, y - 52, 2, 48, {162, 72, 54, 255});

    DrawRectangle(x + 8, y - 54, 30, 52, contour);
    DrawRectangle(x + 9, y - 53, 13, 50, {46, 86, 104, 255});
    DrawRectangle(x + 24, y - 53, 13, 50, {38, 74, 92, 255});
    DrawRectangle(x + 22, y - 53, 2, 50, contour);

    DrawRectangle(x + 11, y - 49, 9, 22, {132, 194, 204, 255});
    DrawRectangle(x + 26, y - 49, 9, 22, {118, 180, 192, 255});
    DrawLine(x + 12, y - 34, x + 18, y - 47, {224, 246, 246, 255});
    DrawLine(x + 27, y - 34, x + 33, y - 47, {224, 246, 246, 255});

    DrawRectangle(x + 11, y - 22, 9, 17, {86, 142, 158, 255});
    DrawRectangle(x + 26, y - 22, 9, 17, {76, 128, 144, 255});

    DrawRectangle(x + 19, y - 26, 2, 8, {244, 194, 78, 255});
    DrawRectangle(x + 25, y - 26, 2, 8, {244, 194, 78, 255});

    DrawRectangle(x - 3, y - 4, 52, 2, {222, 208, 180, 255});
    DrawRectangle(x - 5, y - 2, 56, 2, {196, 182, 154, 255});
}

void Niveau::dessiner(bool enSalle) const {
    const size_t nbVisibles = solides.size() >= 2 ? solides.size() - 2 : solides.size();
    for (size_t i = 0; i < nbVisibles; ++i) {
        dessinerPlateforme(solides[i]);
    }

    for (const Rectangle &p : pieges) {
        if (texPieges.id != 0) {
            const float cell = float(texPieges.width) / 4.0f;
            const float demi = p.width * 0.5f;
            for (int j = 0; j < 2; ++j) {
                DrawTexturePro(texPieges, {2.0f * cell, 0.0f, cell, float(texPieges.height)},
                               {p.x + float(j) * demi, p.y, demi, p.height}, {}, 0.0f, WHITE);
            }
        } else {
            DrawRectangleRec(p, {147, 64, 82, 255});
        }
    }

    if (!enSalle) {
        dessinerPorteExamen();
        dessinerDrapeaux();
        dessinerFiches();
    }

    for (const BlocChute &b : blocs) {
        dessinerBloc(b);
    }
}
