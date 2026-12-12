#pragma once

#include "Entite.h"
#include <vector>

using namespace std;

struct Commandes {
    int direction = 0;
    bool saut = false;
    bool tir = false;
    bool sautMaintenu = false;
    bool parade = false;
};

class Joueur : public Entite {
public:
    static constexpr int NOTE_MAX = 20;
    static constexpr int HAUTEUR_DEBOUT = 50;

    Joueur();

    void reinitialiser(Vector2 depart, bool autoriserDoubleSaut);
    void placerA(Vector2 position);

    void mettreAJour(float dt) override;
    void dessiner() const override;

    void appliquerCommandes(const Commandes &cmd, const vector<Rectangle> &solides, float dt);

    bool blesser(bool chute = false, int degats = 1);
    void lancerAnimationTir();
    bool consommerTir();
    void activerParadeVisuelle(float duree);

    bool estAuSol() const;
    bool aSaute() const;
    bool aAtterri() const;
    bool aFaitUnPas() const;

    Texture2D texActions{};
    Texture2D texCourse{};
    int orientation;
    bool etatVictoire;
    float dureeDefaite;

private:
    int calculerFrameAnimation() const;

    float vitesseX, vitesseY;
    float tempsMaintien, immunite, tempsCourse, tempsTir, tempsAtterrissage;
    float tamponSaut, tempsGrace, distancePas, tempsInactif;
    float tempsBouclier;
    int sautsRestants;
    bool auSol, doubleSaut, tirEnAttente, saute, atterri, pas;
};
