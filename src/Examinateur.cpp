#include "Examinateur.h"
#include <algorithm>

Examinateur::Examinateur(const char *nomBoss, Rectangle zoneInitiale, int vieInitiale, Texture2D spriteBoss)
    : Entite(zoneInitiale, vieInitiale),
      nom(nomBoss),
      sprite(spriteBoss),
      direction(-1),
      dirPatrouille(-1),
      delaiAttaque(1.45f),
      tempsFlash(0.0f),
      tempsTouche(0.0f),
      attaquePrete(false) {}

void Examinateur::mettreAJour(float dt) {
    tempsFlash = max(0.0f, tempsFlash - dt);
    tempsTouche = max(0.0f, tempsTouche - dt);
    delaiAttaque -= dt;
}

void Examinateur::marquerTouche() {
    tempsTouche = 0.25f;
}

bool Examinateur::estEnColere() const {
    return vie > 0 && vie * 2 <= vieMax;
}

void Examinateur::dessinerSpriteAvecEffets(float echelle, bool couperEnDeux) const {
    if (sprite.id == 0) {
        DrawRectangleRec(zone, PURPLE);
        return;
    }

    const int x = int(zone.x);
    const int y = int(zone.y);
    const bool enPreparation = delaiAttaque > 0.0f && delaiAttaque < 0.38f && !estEnCharge();
    const float etirement = enPreparation ? 1.10f : (tempsFlash > 0.0f ? 0.94f : 1.0f);
    const float largeur = float(sprite.width) * echelle * etirement;
    const float hauteur = float(sprite.height) * echelle / etirement;

    Color teinte = WHITE;
    if (tempsFlash > 0.0f) teinte = {255, 218, 169, 255};
    if (tempsTouche > 0.0f && int(tempsTouche * 18) % 2 == 0) teinte = {255, 164, 153, 255};

    if (estEnColere()) {
        const int couronne = y - 9 - (int(max(0.0f, delaiAttaque) * 7.0f) % 3);
        for (int signe = -1; signe <= 1; signe += 2) {
            const int cote = x + int(zone.width * 0.5f) + signe * 17;
            DrawLine(cote, couronne + 5, cote + signe * 5, couronne, {250, 117, 83, 245});
            DrawLine(cote + signe * 5, couronne + 4, cote + signe * 9, couronne + 2, {255, 211, 135, 230});
        }
    }

    if (couperEnDeux) {
        const float demi = largeur * 0.5f;
        const float gauche = float(x) + (zone.width - largeur) * 0.5f;
        const float haut = float(y) + zone.height - hauteur;
        for (int cote = 0; cote < 2; ++cote) {
            DrawTexturePro(sprite,
                           {float(cote) * float(sprite.width) * 0.5f, 0.0f,
                            float(sprite.width) * 0.5f, float(sprite.height)},
                           {gauche + float(cote) * demi + (cote == 0 ? -8.0f : 8.0f), haut, demi, hauteur},
                           {}, 0.0f, teinte);
        }
        DrawCircle(int(zone.x + zone.width * 0.5f), int(haut + hauteur * 0.5f), 4, VIOLET);
        return;
    }

    DrawTexturePro(sprite, {0.0f, 0.0f, float(sprite.width), float(sprite.height)},
                   {float(x) + (zone.width - largeur) * 0.5f,
                    float(y) + zone.height - hauteur,
                    largeur, hauteur},
                   {}, 0.0f, teinte);
}

BossPile::BossPile(Texture2D spriteBoss)
    : Examinateur("Structures de données", {337.0f, 183.0f, 52.0f, 41.0f}, 5, spriteBoss),
      etat(Attente) {}

void BossPile::mettreAJourIA(float centreJoueur, float dt) {
    Examinateur::mettreAJour(dt);
    if (etat == Attente && delaiAttaque < 0.6f && delaiAttaque + dt >= 0.6f) {
        attaquePrete = true;
    }
    if (etat == Charge) {
        zone.x += float(direction) * (estEnColere() ? 275.0f : 220.0f) * dt;
        if (zone.x <= 8.0f || zone.x >= 420.0f) {
            zone.x = clamp(zone.x, 8.0f, 420.0f);
            etat = Etourdi;
            delaiAttaque = estEnColere() ? 1.12f : 1.55f;
        }
    } else if (delaiAttaque <= 0.0f) {
        if (etat == Etourdi) {
            etat = Attente;
            delaiAttaque = estEnColere() ? 0.72f : 0.95f;
        } else {
            direction = centreJoueur < zone.x + zone.width * 0.5f ? -1 : 1;
            etat = Charge;
        }
    }
}

bool BossPile::estVulnerable() const { return etat == Etourdi; }
bool BossPile::estEnCharge() const { return etat == Charge; }

void BossPile::interrompreCharge() {
    etat = Etourdi;
    delaiAttaque = 1.35f;
    tempsFlash = 0.22f;
}

bool BossPile::declencherAttaque(Niveau &, vector<Projectile> &, const Joueur &) {
    if (!attaquePrete) return false;
    attaquePrete = false;
    return true;
}

void BossPile::dessiner() const {
    const int x = int(zone.x);
    const int y = int(zone.y);
    if (etat == Etourdi) DrawText("* *", x + 12, y - 18, 13, GOLD);
    else if (etat == Attente) DrawText("!", x + 21, y - 20, 15, ORANGE);
    dessinerSpriteAvecEffets(1.0f, false);
}

BossDiagramme::BossDiagramme(Texture2D spriteBoss)
    : Examinateur("Modélisation UML", {337.0f, 183.0f, 52.0f, 41.0f}, 6, spriteBoss),
      nbAttaques(0) {}

void BossDiagramme::mettreAJourIA(float centreJoueur, float dt) {
    Examinateur::mettreAJour(dt);
    zone.x += float(dirPatrouille) * 21.0f * dt;
    if (zone.x < 255.0f || zone.x > 370.0f) {
        zone.x = clamp(zone.x, 255.0f, 370.0f);
        dirPatrouille = -dirPatrouille;
    }
    direction = centreJoueur < zone.x + zone.width * 0.5f ? -1 : 1;
    if (delaiAttaque <= 0.0f) {
        attaquePrete = true;
        tempsFlash = 0.14f;
        ++nbAttaques;
        delaiAttaque = estEnColere() ? 2.04f : 2.40f;
    }
}

bool BossDiagramme::estVulnerable() const {
    return nbAttaques > 0 && delaiAttaque > 0.30f && delaiAttaque < 1.72f;
}

bool BossDiagramme::declencherAttaque(Niveau &niveau, vector<Projectile> &, const Joueur &joueur) {
    if (!attaquePrete) return false;
    attaquePrete = false;
    const Rectangle zj = joueur.zone;
    const float centre = zj.x + zj.width * 0.5f;
    const bool colere = estEnColere();
    niveau.deposerBlocsExamen(centre, colere ? 3 : 2, zj.x < 240.0f ? 1 : -1, colere);
    return true;
}

void BossDiagramme::dessiner() const {
    if (!estVulnerable()) {
        DrawRectangleLinesEx({zone.x - 3.0f, zone.y - 3.0f, zone.width + 6.0f, zone.height + 3.0f},
                             1.0f, {243, 189, 97, 220});
    }
    if (delaiAttaque > 0.0f && delaiAttaque < 0.5f) {
        DrawCircleLines(int(zone.x) + (direction < 0 ? 0 : int(zone.width)),
                        int(zone.y + zone.height) - 12,
                        4.0f + delaiAttaque * 12.0f, GOLD);
    }
    dessinerSpriteAvecEffets(1.0f, false);
}

BossNavigateur::BossNavigateur(Texture2D spriteBoss)
    : Examinateur("Développement Web", {337.0f, 183.0f, 52.0f, 41.0f}, 8, spriteBoss),
      etapeRafale(0),
      tirHaut(false) {}

void BossNavigateur::mettreAJourIA(float centreJoueur, float dt) {
    Examinateur::mettreAJour(dt);
    zone.x += float(dirPatrouille) * 21.0f * dt;
    if (zone.x < 255.0f || zone.x > 370.0f) {
        zone.x = clamp(zone.x, 255.0f, 370.0f);
        dirPatrouille = -dirPatrouille;
    }
    direction = centreJoueur < zone.x + zone.width * 0.5f ? -1 : 1;
    if (delaiAttaque <= 0.0f) {
        attaquePrete = true;
        tempsFlash = 0.14f;
        tirHaut = (etapeRafale == 1);
        ++etapeRafale;
        if (etapeRafale >= (estEnColere() ? 3 : 2)) etapeRafale = 0;
        delaiAttaque = etapeRafale == 0 ? 1.55f : 0.73f;
    }
}

bool BossNavigateur::estVulnerable() const { return true; }

bool BossNavigateur::declencherAttaque(Niveau &, vector<Projectile> &projectiles, const Joueur &) {
    if (!attaquePrete) return false;
    attaquePrete = false;
    const float departX = direction < 0 ? zone.x - 13.0f : zone.x + zone.width;
    const float departY = tirHaut ? 148.0f : 211.0f;
    const float vitesse = estEnColere() ? 165.0f : 143.0f;
    projectiles.emplace_back(Rectangle{departX, departY, 14.0f, 12.0f},
                             Vector2{vitesse * float(direction), 0.0f}, false);
    return true;
}

void BossNavigateur::dessiner() const {
    if (delaiAttaque > 0.0f && delaiAttaque < 0.5f) {
        const int cy = (etapeRafale == 1) ? 154 : int(zone.y + zone.height) - 12;
        DrawCircleLines(int(zone.x) + (direction < 0 ? 0 : int(zone.width)), cy,
                        4.0f + delaiAttaque * 12.0f, GOLD);
    }
    dessinerSpriteAvecEffets(1.0f, false);
}

BossCompilateur::BossCompilateur(Texture2D spriteBoss)
    : Examinateur("POO en C++", {337.0f, 160.0f, 74.0f, 64.0f}, 10, spriteBoss),
      nbAttaques(0) {
    delaiAttaque = 1.95f;
}

void BossCompilateur::mettreAJourIA(float centreJoueur, float dt) {
    Examinateur::mettreAJour(dt);
    zone.x += float(dirPatrouille) * 31.0f * dt;
    if (zone.x < 255.0f || zone.x > 370.0f) {
        zone.x = clamp(zone.x, 255.0f, 370.0f);
        dirPatrouille = -dirPatrouille;
    }
    direction = centreJoueur < zone.x + zone.width * 0.5f ? -1 : 1;
    if (delaiAttaque <= 0.0f) {
        attaquePrete = true;
        tempsFlash = 0.14f;
        ++nbAttaques;
        delaiAttaque = estEnColere() ? 3.22f : 3.72f;
    }
}

bool BossCompilateur::estVulnerable() const {
    return nbAttaques > 0 && delaiAttaque > 1.05f;
}

bool BossCompilateur::declencherAttaque(Niveau &, vector<Projectile> &projectiles, const Joueur &joueur) {
    if (!attaquePrete) return false;
    attaquePrete = false;
    const bool gauche = joueur.zone.x < zone.x;
    const float departX = gauche ? zone.x : zone.x + zone.width;
    const float vx = gauche ? -183.0f : 183.0f;
    const float limiteX = gauche ? 8.0f : 464.0f;
    projectiles.emplace_back(Rectangle{departX, 193.0f, 8.0f, 31.0f},
                             Vector2{vx, 0.0f}, false, true, estEnColere(), limiteX, false);
    return true;
}

void BossCompilateur::dessiner() const {
    if (delaiAttaque > 0.0f && delaiAttaque < 0.5f) {
        DrawCircleLines(int(zone.x) + (direction < 0 ? 0 : int(zone.width)),
                        int(zone.y + zone.height) - 12,
                        4.0f + delaiAttaque * 12.0f, VIOLET);
    }
    dessinerSpriteAvecEffets(1.4f, estVulnerable());
}

Examinateur *Examinateur::creer(int module, Texture2D spriteBoss) {
    switch (module) {
    case 0: return new BossPile(spriteBoss);
    case 1: return new BossDiagramme(spriteBoss);
    case 2: return new BossNavigateur(spriteBoss);
    default: return new BossCompilateur(spriteBoss);
    }
}
