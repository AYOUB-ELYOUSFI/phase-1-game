#include "Projectile.h"
#include <algorithm>
#include <cmath>

using namespace std;

Projectile::Projectile(Rectangle zoneInitiale, Vector2 vitesseInitiale, bool vientDuJoueur,
                       bool faisceau, bool allerRetour, float xRetour, bool obstacleRoutePile)
    : Entite(zoneInitiale, 1),
      vitesse(vitesseInitiale),
      duJoueur(vientDuJoueur),
      estFaisceau(faisceau),
      revient(allerRetour),
      paree(false),
      estObstaclePile(obstacleRoutePile),
      limiteRetourX(xRetour),
      age(0.0f) {}

void Projectile::mettreAJour(float dt) {
    if (!estVivant()) return;

    age += dt;
    if (duJoueur && age > 1.72f) {
        desactiver();
        return;
    }

    zone.x += vitesse.x * dt;
    zone.y += vitesse.y * dt;

    if (zone.x + zone.width < -20.0f || zone.x > 2120.0f) {
        desactiver();
    }
}

bool Projectile::verifierDemiTour() {
    if (!estVivant() || !revient) return false;

    const bool depasseGauche = vitesse.x < 0.0f && zone.x <= limiteRetourX;
    const bool depasseDroite = vitesse.x > 0.0f && zone.x >= limiteRetourX;
    if (!depasseGauche && !depasseDroite) return false;

    zone.x = limiteRetourX;
    vitesse.x = -vitesse.x;
    revient = false;
    paree = false;
    return true;
}

bool Projectile::verifierCollisionMurs(const Rectangle *solides, int nbSolides) {
    if (!estVivant()) return false;
    for (int i = 0; i < nbSolides; ++i) {
        if (CheckCollisionRecs(zone, solides[i])) {
            desactiver();
            return true;
        }
    }
    return false;
}

void Projectile::marquerParee(bool renvoyer, Rectangle cibleBoss, bool versBoss) {
    paree = true;
    if (!renvoyer || estFaisceau) {
        if (!estFaisceau) desactiver();
        return;
    }

    duJoueur = true;
    vitesse.x = -vitesse.x * 1.65f;
    age = 0.0f;
    if (versBoss && fabs(vitesse.x) > 1.0f) {
        const float centreBossX = cibleBoss.x + cibleBoss.width * 0.5f;
        const float centreBossY = cibleBoss.y + cibleBoss.height * 0.5f;
        const float dureeTrajet = max(0.12f, fabs(centreBossX - zone.x) / fabs(vitesse.x));
        vitesse.y = (centreBossY - zone.y) / dureeTrajet;
    }
}

void Projectile::desactiver() {
    vie = 0;
}

bool Projectile::estActif() const { return estVivant(); }
bool Projectile::estDuJoueur() const { return duJoueur; }
bool Projectile::estUnFaisceau() const { return estFaisceau; }
bool Projectile::estParee() const { return paree; }

void Projectile::dessiner() const {
    if (!estVivant()) return;

    if (estObstaclePile && texPile.id != 0) {
        DrawTexturePro(texPile, {0.0f, 0.0f, float(texPile.width), float(texPile.height)},
                       zone, {}, 0.0f, WHITE);
        return;
    }

    if (estFaisceau) {
        const int x = int(zone.x);
        const int y = int(zone.y);
        const int w = int(zone.width);
        const int h = int(zone.height);
        DrawRectangle(x - 2, y, w + 4, h, {175, 76, 247, 150});
        DrawRectangleRec(zone, {217, 119, 255, 255});
        DrawRectangle(x + 2, y, 3, h, RAYWHITE);
        DrawRectangle(x - 3, y - 3, w + 6, 4, DARKPURPLE);
        DrawRectangle(x - 3, y + h - 2, w + 6, 4, DARKPURPLE);
        if (texCompilateur.id != 0) {
            const float demi = float(texCompilateur.width) / 2.0f;
            for (int bout = 0; bout < 2; ++bout) {
                DrawTexturePro(texCompilateur, {float(bout) * demi, 0.0f, demi, float(texCompilateur.height)},
                               {zone.x - 4.0f, zone.y - 6.0f + float(bout) * zone.height, 15.0f, 10.0f},
                               {}, 0.0f, WHITE);
            }
        }
        return;
    }

    if (texObjets.id != 0) {
        const int idx = (duJoueur && !paree) ? 3 : 1;
        if (paree) {
            const int cx = int(zone.x + zone.width * 0.5f);
            const int cy = int(zone.y + zone.height * 0.5f);
            const int sens = vitesse.x > 0.0f ? -1 : 1;
            DrawLine(cx + sens * 7, cy, cx + sens * 18, cy + 1, {64, 214, 178, 255});
            DrawLine(cx + sens * 9, cy + 3, cx + sens * 14, cy + 4, {249, 232, 192, 255});
        }
        const float cell = float(texObjets.width) / 4.0f;
        const float w = duJoueur ? 20.0f : 17.0f;
        const float h = duJoueur ? 14.0f : 21.0f;
        const float top = duJoueur ? zone.y + (zone.height - h) * 0.5f : zone.y + zone.height - h;
        const bool retourne = duJoueur && vitesse.x < 0.0f;
        DrawTexturePro(texObjets, {float(idx) * cell, 0.0f, retourne ? -cell : cell, float(texObjets.height)},
                       {zone.x + (zone.width - w) * 0.5f, top, w, h}, {}, 0.0f, WHITE);
        return;
    }

    DrawRectangleRec(zone, duJoueur ? RAYWHITE : RED);
}
