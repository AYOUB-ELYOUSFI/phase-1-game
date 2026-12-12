#pragma once

#include "raylib.h"
#include <vector>

using namespace std;

struct BlocChute {
    float x;
    float solY;
    float minuteur;
    bool fixe;
};

struct Drapeau {
    Vector2 position;
    bool leve = false;
};

struct FicheBonus {
    Rectangle zone;
    bool disponible = true;
};

class Niveau {
public:
    static constexpr int LARGEUR = 2100;
    static constexpr int PORTE_X = 2032;
    static constexpr int SOL_Y = 224;

    Niveau();

    void chargerModule(int module);
    void entrerSalleExamen();
    void deposerBlocsExamen(float centre, int nombre, int direction, bool desDeuxCotes = false);

    bool mettreAJour(float xJoueur, bool enSalle, float dt);
    Vector2 pointDeRetour(float xJoueur) const;

    bool touchePointes(Rectangle zoneJoueur) const;
    int blocEnChuteDans(Rectangle zone) const;
    Rectangle zoneBloc(int index) const;
    void casserBloc(int index);

    bool verifierDrapeau(Rectangle corpsJoueur);
    int compterDrapeauxLeves() const;
    bool verifierFicheBonus(Rectangle corpsJoueur);

    void dessinerFond(int cameraX, bool enSalle, float temps) const;
    void dessiner(bool enSalle) const;

    Texture2D texCorridor{};
    Texture2D texSalle{};
    Texture2D texTuiles{};
    Texture2D texPieges{};
    vector<Rectangle> solides;

private:
    void ajouterSolide(float x, float y, float largeur, float hauteur);
    void ajouterBloc(float x, float solY);
    void dessinerPlateforme(Rectangle solide) const;
    void dessinerBloc(const BlocChute &bloc) const;
    void dessinerDrapeaux() const;
    void dessinerFiches() const;
    void dessinerPorteExamen() const;

    int module;
    bool enInterieur;
    vector<Rectangle> pieges;
    vector<BlocChute> blocs;
    vector<Drapeau> drapeaux;
    vector<FicheBonus> fiches;
};
