#pragma once

#include "Examinateur.h"
#include "raylib.h"
#include "Joueur.h"
#include "Niveau.h"
#include "Projectile.h"
#include <array>
#include <vector>

using namespace std;

struct Particule {
    Vector2 position;
    Vector2 vitesse;
    float dureeVie;
    Color couleur;
};

class Jeu {
public:
    static constexpr int LARGEUR_UI = 960;
    static constexpr int HAUTEUR_UI = 540;
    static constexpr int LARGEUR_MONDE = 480;
    static constexpr int HAUTEUR_MONDE = 270;

    Jeu();
    ~Jeu();

    void chargerRessources();
    void dechargerRessources();

    void mettreAJour(const Commandes &cmd, bool hautMenu, bool basMenu,
                     bool gaucheMenu, bool droiteMenu,
                     bool confirmer, bool retour, float dt);
    void dessiner() const;

    bool doitQuitter() const;

private:
    enum class Etat { Menu, EnCours, Pause, ModuleReussi, PartiePerdue, BulletinFinal };

    void demarrerModule(int index);
    void entrerSalleExamen();
    void mettreAJourJeu(Commandes cmd, float dt);
    void mettreAJourProjectiles(float dt);
    void mettreAJourParticules(float dt);
    void declencherEntrainement(float xJoueur);
    void infligerDegatJoueur(bool chute = false, int degats = 1);
    void reapparaitreApresChute();
    bool tenterParade(Rectangle menace);
    void terminerExamen();
    void creerParticules(Vector2 centre, Color couleur, int nombre);
    void ajouterProjectile(Rectangle zoneProj, Vector2 vitesseProj, bool vientDuJoueur,
                           bool faisceau = false, bool allerRetour = false, float xRetour = 0.0f,
                           bool obstacleRoutePile = false);

    int compterFichesEnVol() const;
    int objectifParades() const;
    int tempsLimite() const;
    int objectifsManques() const;
    int sommeNotes() const;

    Rectangle calculerVue() const;

    void dessinerMenu() const;
    void dessinerHUD() const;
    void dessinerOverlay() const;
    void dessinerBouton(Rectangle rect, const char *texte, Color fond, Color ombre,
                        Color texteCol, bool survol) const;
    void dessinerRuban(float cx, float y, float largeur, float hauteur,
                       const char *texte, Color fond, Color ombre) const;
    void texteContour(const char *texte, int x, int y, int taille, Color couleur, Color contour) const;
    void texteGauche(const char *texte, int x, int y, int taille, Color couleur) const;
    void texteCentre(const char *texte, int y, int taille, Color couleur) const;

    Music musiqueFond{};
    Font police{};
    Niveau niveau;
    Joueur joueur;
    Examinateur *boss = nullptr;

    vector<Projectile> projectiles;
    vector<Particule> particules;
    array<int, 4> notes{};
    array<bool, 4> sansFaute{};

    Texture2D texJoueur{};
    Texture2D texCourse{};
    array<Texture2D, 4> texDecors{};
    array<Texture2D, 4> texBoss{};
    Texture2D texLabo{};
    Texture2D texAmphi{};
    Texture2D texTuiles{};
    Texture2D texPieges{};
    Texture2D texMenuBg{};

    Etat etat = Etat::Menu;
    int optionMenu = 0;
    int optionPause = 0;
    int optionFin = 0;
    bool quitter = false;

    int module = 0;
    int modulesReussis = 0;
    int cameraX = 0;
    int parades = 0;
    int fichesBonus = 0;
    int fichesUtilisees = 0;
    int vagueEntrainement = 0;
    int dernierDegat = 1;

    bool enSalle = false;
    bool parcoursSansFaute = true;
    bool touchePiege = false;
    bool colereAnnoncee = false;
    bool echecNote = false;

    float maxX = 45.0f;
    float tempsNiveau = 0.0f;
    float tempsModule = 0.0f;
    float tempsTotal = 0.0f;
    float fonduSalle = 0.0f;
    float delaiTir = 0.0f;
    float tempsGarde = 0.0f;
    float rechargeGarde = 0.0f;
    float flashParade = 0.0f;
    float avisBonus = 0.0f;
    float avisDegat = 0.0f;
    float tempsDefaite = 0.0f;
    float tempsEcranFin = 0.0f;
};
