#pragma once

#include "raylib.h"

class Entite {
public:
    Entite(Rectangle zoneInitiale, int vieInitiale);
    virtual ~Entite() = default;

    virtual void mettreAJour(float dt) = 0;
    virtual void dessiner() const = 0;

    virtual void subirDegats(int degats = 1);

    bool estVivant() const;

    Rectangle zone;
    int vie;
    int vieMax;
};
