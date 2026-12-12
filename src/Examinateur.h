#pragma once

#include "Entite.h"
#include "Joueur.h"
#include "Niveau.h"
#include "Projectile.h"
#include <string>
#include <vector>

using namespace std;

class Examinateur : public Entite {
public:
    Examinateur(const char *nomBoss, Rectangle zoneInitiale, int vieInitiale, Texture2D spriteBoss);
    virtual ~Examinateur() = default;

    static Examinateur *creer(int module, Texture2D spriteBoss);

    void mettreAJour(float dt) override;
    void dessiner() const override = 0;

    virtual void mettreAJourIA(float centreJoueur, float dt) = 0;
    virtual bool estVulnerable() const = 0;
    virtual bool declencherAttaque(Niveau &niveau, vector<Projectile> &projectiles,
                                   const Joueur &joueur) = 0;
    virtual bool estEnCharge() const { return false; }
    virtual void interrompreCharge() {}

    void marquerTouche();
    bool estEnColere() const;

    string nom;

protected:
    void dessinerSpriteAvecEffets(float echelle, bool couperEnDeux) const;

    Texture2D sprite{};
    int direction;
    int dirPatrouille;
    float delaiAttaque;
    float tempsFlash;
    float tempsTouche;
    bool attaquePrete;
};

class BossPile : public Examinateur {
public:
    void mettreAJourIA(float centreJoueur, float dt) override;
    bool estVulnerable() const override;
    bool declencherAttaque(Niveau &niveau, vector<Projectile> &projectiles,
                           const Joueur &joueur) override;
    bool estEnCharge() const override;
    void interrompreCharge() override;
    void dessiner() const override;

private:
    friend class Examinateur;
    explicit BossPile(Texture2D spriteBoss);

    enum EtatCharge { Attente, Charge, Etourdi };
    EtatCharge etat;
};

class BossDiagramme : public Examinateur {
public:
    void mettreAJourIA(float centreJoueur, float dt) override;
    bool estVulnerable() const override;
    bool declencherAttaque(Niveau &niveau, vector<Projectile> &projectiles,
                           const Joueur &joueur) override;
    void dessiner() const override;

private:
    friend class Examinateur;
    explicit BossDiagramme(Texture2D spriteBoss);

    int nbAttaques;
};

class BossNavigateur : public Examinateur {
public:
    void mettreAJourIA(float centreJoueur, float dt) override;
    bool estVulnerable() const override;
    bool declencherAttaque(Niveau &niveau, vector<Projectile> &projectiles,
                           const Joueur &joueur) override;
    void dessiner() const override;

private:
    friend class Examinateur;
    explicit BossNavigateur(Texture2D spriteBoss);

    int etapeRafale;
    bool tirHaut;
};

class BossCompilateur : public Examinateur {
public:
    void mettreAJourIA(float centreJoueur, float dt) override;
    bool estVulnerable() const override;
    bool declencherAttaque(Niveau &niveau, vector<Projectile> &projectiles,
                           const Joueur &joueur) override;
    void dessiner() const override;

private:
    friend class Examinateur;
    explicit BossCompilateur(Texture2D spriteBoss);

    int nbAttaques;
};
