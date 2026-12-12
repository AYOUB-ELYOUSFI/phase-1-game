#include "Joueur.h"
#include <algorithm>
#include <cmath>

namespace {
    constexpr float VITESSE_COURSE = 146.0f;
    constexpr float GRAVITE = 870.0f;
    constexpr float VITESSE_SAUT = 358.0f;
    constexpr float DELAI_LANCER = 0.15f;

    enum FrameAnim {
        Repos, MarcheContact, MarchePassage, CourseFoulee, CoursePassage,
        Decollage, EnAir, Chute, Reception, TirPret, TirAvant, TirFin,
        Blesse, AGenoux, Defaite, Victoire
    };
}

Joueur::Joueur() : Entite({0.0f, 0.0f, 22.0f, float(HAUTEUR_DEBOUT)}, NOTE_MAX) {
    reinitialiser({}, false);
}

void Joueur::reinitialiser(Vector2 depart, bool autoriserDoubleSaut) {
    vie = NOTE_MAX;
    vieMax = NOTE_MAX;
    doubleSaut = autoriserDoubleSaut;
    immunite = 0.0f;
    etatVictoire = false;
    dureeDefaite = 0.0f;
    placerA(depart);
}

void Joueur::placerA(Vector2 position) {
    zone.x = position.x;
    zone.y = position.y;
    vitesseX = vitesseY = tempsMaintien = 0.0f;
    tempsCourse = tempsTir = tempsAtterrissage = 0.0f;
    tamponSaut = tempsGrace = distancePas = tempsInactif = 0.0f;
    tempsBouclier = 0.0f;
    sautsRestants = 0;
    orientation = 1;
    auSol = tirEnAttente = saute = atterri = pas = false;
}

void Joueur::mettreAJour(float dt) {
    immunite = max(0.0f, immunite - dt);
    tempsTir = max(0.0f, tempsTir - dt);
    tempsAtterrissage = max(0.0f, tempsAtterrissage - dt);
    tempsBouclier = max(0.0f, tempsBouclier - dt);
    tempsInactif += dt;
}

void Joueur::appliquerCommandes(const Commandes &cmd, const vector<Rectangle> &solides, float dt) {
    saute = atterri = pas = false;
    immunite -= dt;
    tempsTir -= dt;
    tempsAtterrissage -= dt;
    tempsBouclier = max(0.0f, tempsBouclier - dt);

    tamponSaut = cmd.saut ? 0.10f : tamponSaut - dt;
    tempsGrace = auSol ? 0.065f : tempsGrace - dt;
    if (!auSol && tempsGrace <= 0.0f && sautsRestants == (doubleSaut ? 2 : 1)) {
        --sautsRestants;
    }
    if (cmd.direction != 0) orientation = cmd.direction;

    const float cibleX = cmd.direction * VITESSE_COURSE;
    const float accel = (auSol ? 1150.0f : 720.0f) * dt;
    vitesseX += clamp(cibleX - vitesseX, -accel, accel);

    const Rectangle avant = zone;
    const float piedAvant = avant.x + avant.width * 0.5f;
    const float horizontal = vitesseX;
    zone.x += horizontal * dt;

    for (const Rectangle &solide : solides) {
        if (!CheckCollisionRecs(zone, solide)) continue;
        const bool sousRebord = !auSol && avant.y + avant.height > solide.y + 2.0f;
        if (horizontal > 0.0f && (avant.x + avant.width <= solide.x + 0.01f ||
            (sousRebord && piedAvant < solide.x && zone.x + zone.width * 0.5f >= solide.x))) {
            zone.x = solide.x - zone.width;
            vitesseX = 0.0f;
        } else if (horizontal < 0.0f && (avant.x >= solide.x + solide.width - 0.01f ||
                   (sousRebord && piedAvant >= solide.x + solide.width && zone.x + zone.width * 0.5f < solide.x + solide.width))) {
            zone.x = solide.x + solide.width;
            vitesseX = 0.0f;
        }
    }

    if (tamponSaut > 0.0f && sautsRestants > 0) {
        vitesseY = -VITESSE_SAUT;
        tempsMaintien = 0.065f;
        --sautsRestants;
        auSol = false;
        saute = true;
        tempsGrace = tamponSaut = 0.0f;
    }

    tempsMaintien -= dt;
    if (!cmd.sautMaintenu && tempsMaintien <= 0.0f && vitesseY < -185.0f) {
        vitesseY = -185.0f;
    }

    const bool etaitAuSol = auSol;
    auSol = false;
    vitesseY += GRAVITE * dt;
    zone.y += vitesseY * dt;

    const float pied = zone.x + zone.width * 0.5f;
    for (const Rectangle &solide : solides) {
        const bool rebordFranchi = piedAvant < solide.x || piedAvant >= solide.x + solide.width;
        const float tolerance = rebordFranchi ? 2.0f : 0.02f;
        if (vitesseY > 0.0f && pied >= solide.x && pied < solide.x + solide.width &&
            avant.y + avant.height <= solide.y + tolerance && zone.y + zone.height >= solide.y) {
            atterri = !etaitAuSol && vitesseY > 155.0f;
            if (atterri) tempsAtterrissage = 0.095f;
            zone.y = solide.y - zone.height;
            vitesseY = 0.0f;
            auSol = true;
            sautsRestants = doubleSaut ? 2 : 1;
        } else if (vitesseY < 0.0f && zone.x < solide.x + solide.width && zone.x + zone.width > solide.x &&
                   avant.y >= solide.y + solide.height - 0.02f && zone.y <= solide.y + solide.height) {
            zone.y = solide.y + solide.height;
            vitesseY = 0.0f;
        }
    }

    const float deplacement = fabs(zone.x - avant.x);
    if (auSol && deplacement > 0.05f) {
        tempsCourse += dt;
        const int pasPrecedent = int(distancePas / 25.0f);
        distancePas += deplacement;
        pas = int(distancePas / 25.0f) != pasPrecedent;
        tempsInactif = 0.0f;
    } else {
        tempsCourse = 0.0f;
        tempsInactif += dt;
    }
}

bool Joueur::blesser(bool chute, int degats) {
    if ((!chute && immunite > 0.0f) || !estVivant()) return false;
    subirDegats(degats);
    immunite = 0.95f;
    return true;
}

void Joueur::lancerAnimationTir() {
    tempsTir = 0.24f;
    tirEnAttente = true;
}

bool Joueur::consommerTir() {
    if (!tirEnAttente || tempsTir > DELAI_LANCER) return false;
    tirEnAttente = false;
    return true;
}

void Joueur::activerParadeVisuelle(float duree) {
    tempsBouclier = duree;
}

bool Joueur::estAuSol() const { return auSol; }
bool Joueur::aSaute() const { return saute; }
bool Joueur::aAtterri() const { return atterri; }
bool Joueur::aFaitUnPas() const { return pas; }

int Joueur::calculerFrameAnimation() const {
    if (!estVivant()) return dureeDefaite < 0.32f ? AGenoux : Defaite;
    if (etatVictoire) return Victoire;
    if (immunite > 0.78f) return Blesse;
    if (tempsTir > DELAI_LANCER) return TirPret;
    if (tempsTir > 0.075f) return TirAvant;
    if (tempsTir > 0.0f) return TirFin;
    if (!auSol && vitesseY < -225.0f) return Decollage;
    if (!auSol && vitesseY < 65.0f) return EnAir;
    if (!auSol) return Chute;
    if (tempsAtterrissage > 0.0f) return Reception;
    if (tempsCourse == 0.0f) return Repos;
    const int cycle[] = {MarcheContact, MarchePassage, CourseFoulee, CoursePassage};
    return cycle[int(distancePas / 6.25f) % 4];
}

void Joueur::dessiner() const {
    const int frame = calculerFrameAnimation();
    const float pieds = round(zone.y + zone.height);
    const float centre = round(zone.x + zone.width * 0.5f);
    const Color teinte = (immunite > 0.0f && int(immunite * 14) % 2 == 0)
                             ? Color{255, 188, 161, 255}
                             : WHITE;

    if (texCourse.id != 0 && frame >= MarcheContact && frame <= CoursePassage) {
        const float cell = float(texCourse.width) / 8.0f;
        const int phase = int(distancePas * 8.0f / 50.0f) % 8;
        DrawTexturePro(texCourse,
                       {float(phase) * cell, 0.0f, float(orientation) * cell, float(texCourse.height)},
                       {centre - 32.0f, pieds - 64.0f, 64.0f, 64.0f}, {}, 0.0f, teinte);
    } else if (texActions.id != 0) {
        const float cell = float(texActions.width) / 4.0f;
        const float haut = float(texActions.height) / 4.0f;
        const float respire = (frame == Repos && fmod(tempsInactif, 1.8f) > 1.04f) ? 1.0f : 0.0f;
        DrawTexturePro(texActions,
                       {float(frame % 4) * cell, float(frame / 4) * haut, float(orientation) * cell, haut},
                       {centre - 32.0f, pieds - 64.0f + respire, 64.0f, 64.0f - respire}, {}, 0.0f, teinte);
    } else {
        DrawRectangleRec(zone, RAYWHITE);
    }

    if (tempsBouclier > 0.0f) {
        const int dir = orientation;
        const int scale = 2;
        const int w = 11 * scale;
        const int bx = int(centre) + (dir > 0 ? 9 : -9 - w);
        const int by = int(pieds) - 44;
        const float pulse = min(1.0f, tempsBouclier * 5.0f);
        const unsigned char alpha = (unsigned char)(245.0f * pulse);
        const unsigned char auraAlpha = (unsigned char)(95.0f * pulse);

        const int arcX = dir > 0 ? bx + w - 2 : bx - 4;
        DrawRectangle(arcX, by + 3, 6, 22, {112, 244, 198, auraAlpha});
        DrawRectangle(dir > 0 ? arcX + 3 : arcX, by + 6, 3, 16, {248, 242, 224, (unsigned char)(auraAlpha * 0.8f)});

        static const char *const SPRITE_BOUCLIER[14] = {
            ".OOOOOOOOO.",
            "OSSSSSSSSMO",
            "OSBNNNNNBDO",
            "OSBNNGNNBDO",
            "OSBNGEGNBDO",
            "OSBNNGNNBDO",
            "OSBNNNNNBDO",
            ".OSBNNNBDO.",
            ".OSBNNNBDO.",
            "..OSBNBDO..",
            "..OSBNBDO..",
            "...OSBDO...",
            "....OMO....",
            ".....O....."
        };

        for (int row = 0; row < 14; ++row) {
            for (int col = 0; col < 11; ++col) {
                const char c = SPRITE_BOUCLIER[row][dir > 0 ? col : (10 - col)];
                if (c == '.') continue;
                Color colPx = {0, 0, 0, alpha};
                switch (c) {
                    case 'O': colPx = {14, 22, 38, alpha}; break;
                    case 'S': colPx = {224, 232, 244, alpha}; break;
                    case 'M': colPx = {146, 162, 184, alpha}; break;
                    case 'D': colPx = {86, 100, 124, alpha}; break;
                    case 'B': colPx = {40, 92, 152, alpha}; break;
                    case 'N': colPx = {24, 56, 102, alpha}; break;
                    case 'G': colPx = {250, 206, 92, alpha}; break;
                    case 'E': colPx = {46, 212, 154, alpha}; break;
                    default: break;
                }
                DrawRectangle(bx + col * scale, by + row * scale, scale, scale, colPx);
            }
        }
    }
}
