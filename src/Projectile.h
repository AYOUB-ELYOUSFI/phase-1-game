#pragma once

#include "Entite.h"

class Projectile : public Entite {
public:
    Projectile(Rectangle zoneInitiale, Vector2 vitesseInitiale, bool vientDuJoueur,
               bool faisceau = false, bool allerRetour = false, float xRetour = 0.0f,
               bool obstacleRoutePile = false);

    void mettreAJour(float dt) override;
    void dessiner() const override;

    void desactiver();
    void marquerParee(bool renvoyer, Rectangle cibleBoss, bool versBoss);
    bool verifierDemiTour();
    bool verifierCollisionMurs(const Rectangle *solides, int nbSolides);

    bool estActif() const;
    bool estDuJoueur() const;
    bool estUnFaisceau() const;
    bool estParee() const;

    Texture2D texObjets{};
    Texture2D texPile{};
    Texture2D texCompilateur{};

private:
    Vector2 vitesse;
    bool duJoueur;
    bool estFaisceau;
    bool revient;
    bool paree;
    bool estObstaclePile;
    float limiteRetourX;
    float age;
};
