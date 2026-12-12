#include "Jeu.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace {
    const char *NOMS_MODULES[] = {
        "Structures de données",
        "Modélisation UML",
        "Développement Web",
        "POO en C++"
    };

    const Color BLEU_NUIT = {18, 28, 46, 255};
    const Color BLEU_DOUX = {32, 48, 74, 255};
    const Color BLEU_CARTE = {36, 126, 184, 255};
    const Color BLEU_CARTE_SOMBRE = {21, 78, 122, 255};
    const Color CREME = {248, 242, 224, 255};
    const Color OR_DOUX = {244, 194, 78, 255};
    const Color OR_OMBRE = {186, 128, 30, 255};
    const Color VERT_FSTM = {46, 204, 148, 255};
    const Color VERT_OMBRE = {24, 142, 98, 255};
    const Color ROUGE_CORAIL = {224, 86, 82, 255};
    const Color ROUGE_OMBRE = {158, 44, 42, 255};
    const Color PAPIER = {244, 234, 206, 255};
    const Color ENCRE = {24, 42, 54, 255};

    void triangleSur(Vector2 a, Vector2 b, Vector2 c, Color couleur) {
        const float det = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
        if (det > 0.0f) DrawTriangle(a, c, b, couleur);
        else DrawTriangle(a, b, c, couleur);
    }

    void dessinerEtoile(float cx, float cy, float rayonExt, float rayonInt, bool allumee) {
        const Color contour = {20, 30, 48, 255};
        const Color fond = allumee ? Color{255, 206, 56, 255} : Color{54, 78, 108, 255};
        const Color reflet = allumee ? Color{255, 238, 140, 255} : Color{76, 104, 138, 255};

        Vector2 pts[10];
        Vector2 ptsCont[10];
        for (int i = 0; i < 10; ++i) {
            const float angle = -PI * 0.5f + float(i) * PI / 5.0f;
            const float r = (i % 2 == 0) ? rayonExt : rayonInt;
            const float rc = r + 4.0f;
            pts[i] = {cx + cos(angle) * r, cy + sin(angle) * r};
            ptsCont[i] = {cx + cos(angle) * rc, cy + sin(angle) * rc};
        }

        const Vector2 centre = {cx, cy};
        const Vector2 ombreCentre = {cx, cy + 4.0f};
        for (int i = 0; i < 10; ++i) {
            const int suiv = (i + 1) % 10;
            triangleSur(ombreCentre, {ptsCont[i].x, ptsCont[i].y + 3.0f},
                        {ptsCont[suiv].x, ptsCont[suiv].y + 3.0f}, {16, 24, 38, 150});
        }
        for (int i = 0; i < 10; ++i) {
            const int suiv = (i + 1) % 10;
            triangleSur(centre, ptsCont[i], ptsCont[suiv], contour);
        }
        for (int i = 0; i < 10; ++i) {
            const int suiv = (i + 1) % 10;
            triangleSur(centre, pts[i], pts[suiv], (i < 4) ? reflet : fond);
        }
    }

    Texture2D chargerTexturePixel(const char *nom) {
        const char *chemin = TextFormat("%sassets/%s", GetApplicationDirectory(), nom);
        if (!FileExists(chemin)) return {};
        Texture2D tex = LoadTexture(chemin);
        if (tex.id != 0) SetTextureFilter(tex, TEXTURE_FILTER_POINT);
        return tex;
    }

    void libererTexture(Texture2D &tex) {
        if (tex.id != 0) {
            UnloadTexture(tex);
            tex = {};
        }
    }

    const char *formaterMoyenne(int somme) {
        const int centiemes = (somme % 4) * 25;
        if (centiemes == 0) return TextFormat("%d / 20", somme / 4);
        return TextFormat("%d,%02d / 20", somme / 4, centiemes);
    }

    const char *mentionUniversitaire(int somme) {
        const float moy = float(somme) / 4.0f;
        if (moy >= 16.0f) return "Mention : Très Bien";
        if (moy >= 14.0f) return "Mention : Bien";
        if (moy >= 12.0f) return "Mention : Assez Bien";
        if (moy >= 10.0f) return "Mention : Passable";
        return "Rattrapage requis";
    }

    void dessinerPanneauFSTM(Rectangle r, Color fond, Color bordure, Color coin) {
        DrawRectangle(int(r.x) + 4, int(r.y) + 6, int(r.width), int(r.height), {10, 16, 26, 175});
        DrawRectangle(int(r.x) - 2, int(r.y) - 2, int(r.width) + 4, int(r.height) + 4, BLEU_NUIT);
        DrawRectangleRec(r, fond);
        DrawRectangleLinesEx(r, 2.0f, bordure);
        DrawRectangleLinesEx({r.x + 5.0f, r.y + 5.0f, r.width - 10.0f, r.height - 10.0f},
                             1.0f, Fade(bordure, 0.35f));

        const int x1 = int(r.x), y1 = int(r.y);
        const int x2 = int(r.x + r.width), y2 = int(r.y + r.height);
        DrawRectangle(x1, y1, 10, 3, coin);
        DrawRectangle(x1, y1, 3, 10, coin);
        DrawRectangle(x2 - 10, y1, 10, 3, coin);
        DrawRectangle(x2 - 3, y1, 3, 10, coin);
        DrawRectangle(x1, y2 - 3, 10, 3, coin);
        DrawRectangle(x1, y2 - 10, 3, 10, coin);
        DrawRectangle(x2 - 10, y2 - 3, 10, 3, coin);
        DrawRectangle(x2 - 3, y2 - 10, 3, 10, coin);
    }
}

Jeu::Jeu() {
    demarrerModule(0);
    etat = Etat::Menu;
}

void Jeu::chargerRessources() {
    dechargerRessources();
    if (IsAudioDeviceReady()) {
        const char *cheminMusique = TextFormat("%sassets/bgm.mp3", GetApplicationDirectory());
        if (FileExists(cheminMusique)) {
            musiqueFond = LoadMusicStream(cheminMusique);
            if (IsMusicValid(musiqueFond)) {
                musiqueFond.looping = true;
                SetMusicVolume(musiqueFond, 0.72f);
                PlayMusicStream(musiqueFond);
            }
        }
    }

    int caracteres[224];
    for (int i = 0; i < 224; ++i) caracteres[i] = i + 32;
    const char *cheminPolice = TextFormat("%sassets/Barlow-SemiBold.ttf", GetApplicationDirectory());
    if (FileExists(cheminPolice)) {
        police = LoadFontEx(cheminPolice, 48, caracteres, 224);
    }
    if (!police.texture.id) police = GetFontDefault();
    SetTextureFilter(police.texture, TEXTURE_FILTER_BILINEAR);

    texJoueur = chargerTexturePixel("achraf_sheet.png");
    texCourse = chargerTexturePixel("achraf_run.png");
    joueur.texActions = texJoueur;
    joueur.texCourse = texCourse;

    const char *fonds[] = {"sun.png", "clouds.png", "storm.png", "hall_fstm.png"};
    const char *spritesBoss[] = {"boss_ds.png", "boss_uml.png", "boss_web.png", "boss_cpp.png"};
    for (int i = 0; i < 4; ++i) {
        texDecors[i] = chargerTexturePixel(fonds[i]);
        texBoss[i] = chargerTexturePixel(spritesBoss[i]);
    }
    texLabo = chargerTexturePixel("computer_lab.png");
    texAmphi = chargerTexturePixel("amphitheatre.png");
    texTuiles = chargerTexturePixel("tiles_fstm.png");
    texPieges = chargerTexturePixel("hazards_fstm.png");
    texMenuBg = chargerTexturePixel("menu_bg.png");
    if (texMenuBg.id != 0) SetTextureFilter(texMenuBg, TEXTURE_FILTER_BILINEAR);

    demarrerModule(0);
    etat = Etat::Menu;
}

Jeu::~Jeu() {
    delete boss;
    boss = nullptr;
}

void Jeu::dechargerRessources() {
    delete boss;
    boss = nullptr;
    if (IsMusicValid(musiqueFond)) UnloadMusicStream(musiqueFond);
    musiqueFond = {};
    if (police.texture.id && police.texture.id != GetFontDefault().texture.id) {
        UnloadFont(police);
    }
    police = {};
    libererTexture(texJoueur);
    libererTexture(texCourse);
    for (int i = 0; i < 4; ++i) {
        libererTexture(texDecors[i]);
        libererTexture(texBoss[i]);
    }
    libererTexture(texLabo);
    libererTexture(texAmphi);
    libererTexture(texTuiles);
    libererTexture(texPieges);
    libererTexture(texMenuBg);
}

void Jeu::texteGauche(const char *texte, int x, int y, int taille, Color couleur) const {
    DrawTextEx(police, texte, {float(x), float(y)}, float(taille), 0.5f, couleur);
}

void Jeu::texteContour(const char *texte, int x, int y, int taille, Color couleur, Color contour) const {
    const int ep = taille >= 40 ? 3 : 2;
    for (int dx = -ep; dx <= ep; ++dx) {
        for (int dy = -ep; dy <= ep; ++dy) {
            if (dx == 0 && dy == 0) continue;
            texteGauche(texte, x + dx, y + dy, taille, contour);
        }
    }
    texteGauche(texte, x, y, taille, couleur);
}

void Jeu::texteCentre(const char *texte, int y, int taille, Color couleur) const {
    const float w = MeasureTextEx(police, texte, float(taille), 0.5f).x;
    texteGauche(texte, int((LARGEUR_UI - w) * 0.5f), y, taille, couleur);
}

Rectangle Jeu::calculerVue() const {
    const float echelle = min(float(GetScreenWidth()) / LARGEUR_UI,
                                   float(GetScreenHeight()) / HAUTEUR_UI);
    const float w = LARGEUR_UI * echelle;
    const float h = HAUTEUR_UI * echelle;
    return {(GetScreenWidth() - w) * 0.5f, (GetScreenHeight() - h) * 0.5f, w, h};
}

bool Jeu::doitQuitter() const { return quitter; }

void Jeu::ajouterProjectile(Rectangle zoneProj, Vector2 vitesseProj, bool vientDuJoueur,
                            bool faisceau, bool allerRetour, float xRetour, bool obstacleRoutePile) {
    Projectile p(zoneProj, vitesseProj, vientDuJoueur, faisceau, allerRetour, xRetour, obstacleRoutePile);
    p.texObjets = texPieges;
    p.texPile = texBoss[0];
    p.texCompilateur = texBoss[3];
    projectiles.push_back(p);
}

void Jeu::demarrerModule(int index) {
    module = index;
    enSalle = false;
    const Texture2D salleTex = (module == 1 || module == 3) ? texAmphi : texLabo;
    niveau.texCorridor = texDecors[module];
    niveau.texSalle = salleTex;
    niveau.texTuiles = texTuiles;
    niveau.texPieges = texPieges;
    niveau.chargerModule(module);
    delete boss;
    boss = Examinateur::creer(module, texBoss[module]);
    joueur.reinitialiser({45.0f, float(Niveau::SOL_Y - Joueur::HAUTEUR_DEBOUT)}, module > 0);

    projectiles.clear();
    particules.clear();

    tempsNiveau = fonduSalle = delaiTir = tempsDefaite = avisBonus = avisDegat = 0.0f;
    tempsModule = tempsGarde = rechargeGarde = flashParade = tempsEcranFin = 0.0f;
    maxX = 45.0f;
    cameraX = parades = fichesBonus = fichesUtilisees = vagueEntrainement = 0;
    dernierDegat = 1;
    parcoursSansFaute = true;
    touchePiege = colereAnnoncee = echecNote = false;
    etat = Etat::EnCours;
}

void Jeu::entrerSalleExamen() {
    sansFaute[module] = parcoursSansFaute;
    enSalle = true;
    niveau.entrerSalleExamen();
    joueur.placerA({45.0f, float(Niveau::SOL_Y - Joueur::HAUTEUR_DEBOUT)});
    cameraX = 0;
    fonduSalle = 0.35f;
    touchePiege = false;
    projectiles.clear();
    particules.clear();
    tempsGarde = rechargeGarde = 0.0f;
}

void Jeu::mettreAJour(const Commandes &cmd, bool hautMenu, bool basMenu,
                      bool gaucheMenu, bool droiteMenu,
                      bool confirmer, bool retour, float dt) {
    if (IsMusicValid(musiqueFond)) UpdateMusicStream(musiqueFond);

    if (etat == Etat::Menu) {
        if (hautMenu || basMenu) optionMenu = (optionMenu + 1) % 2;
        if (gaucheMenu) optionMenu = 0;
        if (droiteMenu) optionMenu = 1;
        if (retour) quitter = true;
        if (!confirmer) return;

        if (optionMenu == 0) {
            modulesReussis = 0;
            tempsTotal = 0.0f;
            notes.fill(0);
            sansFaute.fill(false);
            demarrerModule(0);
        } else {
            quitter = true;
        }
        return;
    }

    if (etat == Etat::EnCours) {
        if (retour) {
            optionPause = 0;
            etat = Etat::Pause;
            return;
        }
        tempsModule += dt;
        tempsTotal += dt;

        Commandes pasCmd = cmd;
        float restant = min(dt, 0.20f);
        while (restant > 0.00001f && etat == Etat::EnCours) {
            const float pas = min(restant, 1.0f / 60.0f);
            mettreAJourJeu(pasCmd, pas);
            pasCmd.saut = pasCmd.parade = false;
            restant -= pas;
        }
        return;
    }

    if (etat == Etat::Pause) {
        if (hautMenu || basMenu) optionPause = (optionPause + 1) % 2;
        if (retour) {
            etat = Etat::EnCours;
            return;
        }
        if (!confirmer) return;
        if (optionPause == 0) etat = Etat::EnCours;
        else etat = Etat::Menu;
        return;
    }

    if (etat == Etat::PartiePerdue) tempsDefaite += dt;
    if (etat == Etat::ModuleReussi || etat == Etat::BulletinFinal) tempsEcranFin += dt;

    if (gaucheMenu) optionFin = 1;
    if (droiteMenu) optionFin = 0;

    bool validerGauche = false;
    bool validerDroite = false;
    if (confirmer) {
        if (optionFin == 1) validerGauche = true;
        else validerDroite = true;
    }
    if (!validerGauche && !validerDroite) return;

    if (validerGauche) {
        etat = Etat::Menu;
        return;
    }

    if (etat == Etat::ModuleReussi) {
        if (modulesReussis < 4) demarrerModule(modulesReussis);
        else {
            etat = Etat::BulletinFinal;
            tempsEcranFin = 0.0f;
            optionFin = 0;
        }
    } else {
        modulesReussis = 0;
        tempsTotal = 0.0f;
        notes.fill(0);
        sansFaute.fill(false);
        demarrerModule(0);
    }
}

void Jeu::mettreAJourJeu(Commandes cmd, float dt) {
    tempsGarde = max(0.0f, tempsGarde - dt);
    rechargeGarde = max(0.0f, rechargeGarde - dt);
    flashParade = max(0.0f, flashParade - dt);
    avisBonus = max(0.0f, avisBonus - dt);
    avisDegat = max(0.0f, avisDegat - dt);
    fonduSalle = max(0.0f, fonduSalle - dt);

    if (cmd.parade && rechargeGarde <= 0.0f) {
        tempsGarde = 0.24f;
        rechargeGarde = 0.68f;
        joueur.activerParadeVisuelle(0.24f);
    }

    mettreAJourParticules(dt);

    tempsNiveau += dt;

    joueur.appliquerCommandes(cmd, niveau.solides, dt);

    const Rectangle corps = joueur.zone;
    if (corps.y > float(HAUTEUR_MONDE) + 8.0f) {
        infligerDegatJoueur(true);
        if (etat == Etat::EnCours) reapparaitreApresChute();
        return;
    }

    if (!enSalle) {
        maxX = max(maxX, corps.x);
        cameraX = clamp(int(corps.x) - 168, 0, Niveau::LARGEUR - LARGEUR_MONDE);
        if (corps.x >= float(Niveau::PORTE_X) && joueur.estAuSol()) {
            entrerSalleExamen();
            return;
        }
        if (joueur.estAuSol() && niveau.verifierDrapeau(corps)) {
            creerParticules({corps.x + corps.width * 0.5f, corps.y}, OR_DOUX, 8);
        }
        declencherEntrainement(corps.x);
    }

    if (niveau.mettreAJour(corps.x, enSalle, dt)) {
    }

    const Rectangle porteeParade = {corps.x - 8.0f, corps.y - 6.0f, corps.width + 16.0f, corps.height + 11.0f};
    const int blocProche = niveau.blocEnChuteDans(porteeParade);
    if (tempsGarde > 0.0f && blocProche >= 0 && tenterParade(niveau.zoneBloc(blocProche))) {
        niveau.casserBloc(blocProche);
    }

    const bool surPiege = niveau.touchePointes(corps) || niveau.blocEnChuteDans(corps) >= 0;
    if (surPiege && !touchePiege) infligerDegatJoueur(false);
    touchePiege = surPiege;
    if (etat != Etat::EnCours) return;

    if (enSalle && boss) {
        boss->mettreAJourIA(corps.x + corps.width * 0.5f, dt);
        const size_t avant = projectiles.size();
        if (boss->declencherAttaque(niveau, projectiles, joueur)) {
            for (size_t k = avant; k < projectiles.size(); ++k) {
                projectiles[k].texObjets = texPieges;
                projectiles[k].texPile = texBoss[0];
                projectiles[k].texCompilateur = texBoss[3];
            }
        }

        if (boss->estEnCharge() && tenterParade(boss->zone)) {
            boss->interrompreCharge();
        } else if (CheckCollisionRecs(corps, boss->zone) && (module != 0 || !boss->estVulnerable())) {
            infligerDegatJoueur(false, module + 1);
        }
    }
    if (etat != Etat::EnCours) return;

    delaiTir = max(0.0f, delaiTir - dt);
    if (cmd.tir && tempsGarde <= 0.0f && delaiTir <= 0.0f && compterFichesEnVol() < 3) {
        joueur.lancerAnimationTir();
        delaiTir = 0.32f;
    }
    if (joueur.consommerTir()) {
        const int dir = joueur.orientation;
        const float px = dir > 0 ? corps.x + corps.width + 2.0f : corps.x - 13.0f;
        ajouterProjectile({px, corps.y + 21.0f, 11.0f, 7.0f}, {252.0f * float(dir), 0.0f}, true);
    }

    mettreAJourProjectiles(dt);
    if (etat != Etat::EnCours) return;

    if (!enSalle && niveau.verifierFicheBonus(corps)) {
        ++fichesBonus;
        avisBonus = 2.0f;
    }

    if (enSalle && boss && boss->estEnColere() && !colereAnnoncee) {
        colereAnnoncee = true;
        const Rectangle zb = boss->zone;
        creerParticules({zb.x + zb.width * 0.5f, zb.y + 10.0f}, ROUGE_CORAIL, 12);
    }

    if (enSalle && boss && !boss->estVivant()) {
        terminerExamen();
    }
}

void Jeu::mettreAJourProjectiles(float dt) {
    const auto &solides = niveau.solides;
    for (Projectile &p : projectiles) {
        if (!p.estActif()) continue;
        p.mettreAJour(dt);
        if (!p.estActif()) continue;

        if (p.verifierDemiTour()) {
        }
        if (p.verifierCollisionMurs(solides.data(), int(solides.size()))) continue;

        if (p.estDuJoueur() && enSalle && boss && boss->estVivant() &&
            CheckCollisionRecs(p.zone, boss->zone)) {
            if (boss->estVulnerable() || p.estParee()) {
                boss->subirDegats(1);
                boss->marquerTouche();
                const Rectangle zp = p.zone;
                creerParticules({zp.x + 5.0f, zp.y + 4.0f}, OR_DOUX, 6);
            }
            p.desactiver();
        } else if (!p.estDuJoueur() && !p.estParee() && tenterParade(p.zone)) {
            const Rectangle cible = boss ? boss->zone : Rectangle{};
            p.marquerParee(module == 2, cible, enSalle);
        } else if (!p.estDuJoueur() && !p.estParee() && CheckCollisionRecs(p.zone, joueur.zone)) {
            infligerDegatJoueur(false, enSalle ? module + 1 : 1);
            if (etat == Etat::PartiePerdue) return;
            if (!p.estUnFaisceau()) p.desactiver();
        }
    }

    projectiles.erase(remove_if(projectiles.begin(), projectiles.end(),
                                     [](const Projectile &p) { return !p.estActif(); }),
                      projectiles.end());
}

int Jeu::compterFichesEnVol() const {
    int total = 0;
    for (const Projectile &p : projectiles) {
        if (p.estActif() && p.estDuJoueur()) ++total;
    }
    return total;
}

void Jeu::declencherEntrainement(float xJoueur) {
    const float bornes[] = {740.0f, 1180.0f, 1730.0f};
    if (vagueEntrainement >= (module == 0 ? 2 : 3) || xJoueur < bornes[vagueEntrainement]) return;

    const float depart = bornes[vagueEntrainement] + 115.0f;
    if (module == 0) {
        ajouterProjectile({depart, 203.0f, 22.0f, 21.0f}, {-78.0f, 0.0f}, false, false, false, 0.0f, true);
    } else if (module == 1) {
        niveau.deposerBlocsExamen(xJoueur + 45.0f, vagueEntrainement == 0 ? 2 : 3, 1);
    } else if (module == 2) {
        ajouterProjectile({depart, 211.0f, 14.0f, 12.0f}, {-104.0f, 0.0f}, false);
        if (vagueEntrainement > 0) {
            ajouterProjectile({depart + 98.0f, 148.0f, 14.0f, 12.0f}, {-104.0f, 0.0f}, false);
        }
    } else {
        ajouterProjectile({depart, 197.0f, 8.0f, 26.0f}, {-108.0f, 0.0f},
                          false, true, vagueEntrainement > 0, bornes[vagueEntrainement] - 25.0f);
    }
    ++vagueEntrainement;
}

void Jeu::infligerDegatJoueur(bool chute, int degats) {
    if (etat != Etat::EnCours || !joueur.blesser(chute, degats)) return;
    dernierDegat = degats;
    avisDegat = 0.85f;
    const Rectangle z = joueur.zone;
    creerParticules({z.x + z.width * 0.5f, z.y + 20.0f}, ROUGE_CORAIL, 8);
    if (!enSalle) parcoursSansFaute = false;
    if (!joueur.estVivant()) {
        etat = Etat::PartiePerdue;
        tempsDefaite = 0.0f;
        optionFin = 0;
        joueur.etatVictoire = false;
        joueur.dureeDefaite = 0.0f;
    } else {
    }
}

void Jeu::reapparaitreApresChute() {
    const Vector2 retour = niveau.pointDeRetour(maxX);
    joueur.placerA({retour.x, retour.y - float(Joueur::HAUTEUR_DEBOUT)});
    tempsGarde = 0.0f;
    cameraX = clamp(int(retour.x) - 168, 0, Niveau::LARGEUR - LARGEUR_MONDE);
    touchePiege = false;
    projectiles.clear();
}

bool Jeu::tenterParade(Rectangle menace) {
    if (tempsGarde <= 0.0f) return false;
    const Rectangle z = joueur.zone;
    const Rectangle portee = {z.x - 9.0f, z.y - 6.0f, z.width + 18.0f, z.height + 11.0f};
    if (!CheckCollisionRecs(portee, menace)) return false;

    tempsGarde = 0.0f;
    flashParade = 0.55f;
    if (enSalle && parades < objectifParades()) ++parades;
    creerParticules({z.x + z.width * 0.5f, z.y + z.height * 0.5f}, VERT_FSTM, 12);
    return true;
}

int Jeu::objectifParades() const {
    const int cibles[] = {1, 2, 2, 3};
    return cibles[module];
}

int Jeu::tempsLimite() const {
    const int limites[] = {35, 35, 35, 40};
    return limites[module];
}

int Jeu::objectifsManques() const {
    int manques = 0;
    if (niveau.compterDrapeauxLeves() < 3) ++manques;
    if (parades < objectifParades()) ++manques;
    if (tempsModule > float(tempsLimite())) ++manques;
    return manques;
}

int Jeu::sommeNotes() const {
    int s = 0;
    for (int n : notes) s += n;
    return s;
}

void Jeu::terminerExamen() {
    fichesUtilisees = min(fichesBonus, Joueur::NOTE_MAX - joueur.vie);
    const int malus = 2 * objectifsManques();
    notes[module] = max(0, joueur.vie + fichesUtilisees - malus);
    tempsEcranFin = 0.0f;
    optionFin = 0;
    joueur.etatVictoire = true;
    joueur.dureeDefaite = 0.0f;

    if (notes[module] == 0) {
        echecNote = true;
        etat = Etat::PartiePerdue;
        return;
    }
    ++modulesReussis;
    etat = Etat::ModuleReussi;
}

void Jeu::creerParticules(Vector2 centre, Color couleur, int nombre) {
    for (int i = 0; i < nombre; ++i) {
        const float angle = (float(i) + 0.5f) * 2.0f * PI / float(nombre);
        const float vitesse = 28.0f + float((i % 4) * 9);
        particules.push_back({centre, {cos(angle) * vitesse, sin(angle) * vitesse - 22.0f},
                              0.22f + float(i % 3) * 0.05f, couleur});
    }
}

void Jeu::mettreAJourParticules(float dt) {
    for (Particule &p : particules) {
        p.dureeVie -= dt;
        p.vitesse.y += 125.0f * dt;
        p.position.x += p.vitesse.x * dt;
        p.position.y += p.vitesse.y * dt;
    }
    particules.erase(remove_if(particules.begin(), particules.end(),
                                    [](const Particule &p) { return p.dureeVie <= 0.0f; }),
                     particules.end());
}

void Jeu::dessinerBouton(Rectangle rect, const char *texte, Color fond, Color ombre,
                        Color texteCol, bool survol) const {
    const float decal = survol ? -2.0f : 0.0f;
    const Rectangle rCorps = {rect.x, rect.y + decal, rect.width, rect.height};

    DrawRectangle(int(rect.x) + 3, int(rect.y) + 5, int(rect.width), int(rect.height), {10, 16, 28, 200});
    DrawRectangle(int(rCorps.x) - 2, int(rCorps.y) - 2, int(rCorps.width) + 4, int(rCorps.height) + 4, BLEU_NUIT);
    DrawRectangleRec(rCorps, ombre);
    DrawRectangle(int(rCorps.x), int(rCorps.y), int(rCorps.width), int(rCorps.height) - 4, fond);
    DrawRectangle(int(rCorps.x) + 3, int(rCorps.y) + 2, int(rCorps.width) - 6, 2,
                  Fade(WHITE, survol ? 0.34f : 0.16f));
    if (survol) {
        DrawRectangleLinesEx(rCorps, 2.0f, CREME);
    }

    const float w = MeasureTextEx(police, texte, 20.0f, 0.5f).x;
    const int tx = int(rCorps.x + (rCorps.width - w) * 0.5f);
    const int ty = int(rCorps.y + (rCorps.height - 24.0f) * 0.5f);
    if (survol) {
        DrawRectangle(int(rCorps.x) + 12, ty + 7, 4, 3, texteCol);
        DrawRectangle(int(rCorps.x) + 15, ty + 10, 4, 3, texteCol);
        DrawRectangle(int(rCorps.x) + 12, ty + 13, 4, 3, texteCol);
    }
    texteGauche(texte, tx + 1, ty + 2, 20, {12, 20, 34, 130});
    texteGauche(texte, tx, ty, 20, texteCol);
}

void Jeu::dessinerRuban(float cx, float y, float largeur, float hauteur,
                        const char *texte, Color fond, Color ombre) const {
    const float x = cx - largeur * 0.5f;
    DrawRectangle(int(x - 26.0f), int(y + 10.0f), 34, int(hauteur - 6.0f), BLEU_NUIT);
    DrawRectangle(int(x - 24.0f), int(y + 12.0f), 30, int(hauteur - 10.0f), ombre);
    triangleSur({x - 26.0f, y + 10.0f}, {x - 14.0f, y + 10.0f + (hauteur - 6.0f) * 0.5f},
                {x - 26.0f, y + 4.0f + hauteur}, BLEU_NUIT);

    DrawRectangle(int(x + largeur - 8.0f), int(y + 10.0f), 34, int(hauteur - 6.0f), BLEU_NUIT);
    DrawRectangle(int(x + largeur - 6.0f), int(y + 12.0f), 30, int(hauteur - 10.0f), ombre);
    triangleSur({x + largeur + 26.0f, y + 10.0f}, {x + largeur + 26.0f, y + 4.0f + hauteur},
                {x + largeur + 14.0f, y + 10.0f + (hauteur - 6.0f) * 0.5f}, BLEU_NUIT);

    DrawRectangle(int(x - 3.0f), int(y - 3.0f), int(largeur + 6.0f), int(hauteur + 8.0f), BLEU_NUIT);
    DrawRectangle(int(x), int(y + 4.0f), int(largeur), int(hauteur), ombre);
    DrawRectangle(int(x), int(y), int(largeur), int(hauteur - 3.0f), fond);
    DrawRectangle(int(x + 8.0f), int(y + 3.0f), int(largeur - 16.0f), 3, Fade(WHITE, 0.28f));

    const float w = MeasureTextEx(police, texte, 25.0f, 0.5f).x;
    texteContour(texte, int(cx - w * 0.5f), int(y + (hauteur - 27.0f) * 0.5f), 25, CREME, BLEU_NUIT);
}

void Jeu::dessinerMenu() const {
    ClearBackground({20, 27, 46, 255});
    if (texMenuBg.id != 0) {
        DrawTexturePro(texMenuBg, {0.0f, 0.0f, float(texMenuBg.width), float(texMenuBg.height)},
                       {0.0f, 0.0f, float(LARGEUR_UI), float(HAUTEUR_UI)}, {}, 0.0f, WHITE);
    }

    const char *libelles[2] = {"JOUER", "QUITTER"};
    const Rectangle rects[2] = {
        {64.0f, 386.0f, 154.0f, 48.0f},
        {245.0f, 386.0f, 154.0f, 48.0f}
    };
    for (int i = 0; i < 2; ++i) {
        const bool actif = (optionMenu == i);
        const Color fondBtn = actif ? (i == 0 ? VERT_FSTM : OR_DOUX) : BLEU_DOUX;
        const Color ombreBtn = actif ? (i == 0 ? VERT_OMBRE : OR_OMBRE) : Color{20, 32, 50, 255};
        const Color txtCol = actif ? BLEU_NUIT : CREME;
        dessinerBouton(rects[i], libelles[i], fondBtn, ombreBtn, txtCol, actif);
    }
}

void Jeu::dessinerHUD() const {
    const bool touche = (etat == Etat::EnCours && avisDegat > 0.0f);
    const int vie = joueur.vie;

    static constexpr const char *COEUR[8] = {
        "011000110",
        "122101111",
        "121111111",
        "111111111",
        "011111110",
        "001111100",
        "000111000",
        "000010000"
    };
    const int hx = 16, hy = 15, ps = 3;
    const Color cCoeur = touche ? ROUGE_CORAIL : Color{226, 68, 72, 255};
    const Color cReflet = {255, 168, 162, 255};
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 9; ++c) {
            if (COEUR[r][c] == '0') continue;
            DrawRectangle(hx + c * ps - 2, hy + r * ps - 2, ps + 4, ps + 4, BLEU_NUIT);
        }
    }
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 9; ++c) {
            if (COEUR[r][c] == '0') continue;
            DrawRectangle(hx + c * ps, hy + r * ps, ps, ps, COEUR[r][c] == '2' ? cReflet : cCoeur);
        }
    }

    const int bx = 50, by = 18, bw = 160, bh = 16;
    DrawRectangle(bx - 2, by - 2, bw + 4, bh + 4, BLEU_NUIT);
    DrawRectangle(bx, by, bw, bh, {24, 34, 52, 230});
    const int fillW = bw * clamp(vie, 0, Joueur::NOTE_MAX) / Joueur::NOTE_MAX;
    const Color colVie = touche ? ROUGE_CORAIL
                                : (vie >= 14 ? VERT_FSTM : (vie >= 8 ? OR_DOUX : ROUGE_CORAIL));
    const Color colVieClair = touche ? Color{255, 164, 156, 255}
                                     : (vie >= 14 ? Color{112, 238, 192, 255}
                                                  : (vie >= 8 ? Color{252, 224, 134, 255} : Color{250, 146, 138, 255}));
    if (fillW > 0) {
        DrawRectangle(bx, by, fillW, bh, colVie);
        DrawRectangle(bx, by, fillW, 3, colVieClair);
        DrawRectangle(bx, by + bh - 3, fillW, 3, {16, 26, 40, 80});
    }
    for (int seg = 1; seg < 10; ++seg) {
        DrawRectangle(bx + seg * (bw / 10), by, 2, bh, BLEU_NUIT);
    }

    const char *noteStr = touche ? TextFormat(dernierDegat > 1 ? "-%d pts" : "-%d pt", dernierDegat) : TextFormat("%d/20", vie);
    texteContour(noteStr, bx + bw + 10, by - 4, 21, touche ? ROUGE_CORAIL : CREME, BLEU_NUIT);

    const int fx = 20, fy = 47;
    DrawRectangle(fx - 2, fy - 2, 15, 18, BLEU_NUIT);
    DrawRectangle(fx, fy, 11, 14, CREME);
    DrawRectangle(fx + 2, fy + 2, 2, 10, {182, 86, 66, 255});
    DrawRectangle(fx + 5, fy + 4, 4, 2, BLEU_NUIT);
    DrawRectangle(fx + 5, fy + 8, 4, 2, BLEU_NUIT);
    texteContour(TextFormat("%d/2", fichesBonus), fx + 18, fy - 2, 16,
                 fichesBonus == 2 ? VERT_FSTM : CREME, BLEU_NUIT);

    const int nbDrap = niveau.compterDrapeauxLeves();
    const int dx = 696, dy = 18;
    DrawRectangle(dx - 2, dy - 2, 4, 22, BLEU_NUIT);
    DrawRectangle(dx - 1, dy - 1, 2, 20, OR_DOUX);
    DrawRectangle(dx + 1, dy - 1, 12, 10, BLEU_NUIT);
    DrawRectangle(dx + 2, dy, 10, 8, nbDrap == 3 ? VERT_FSTM : ROUGE_CORAIL);
    texteContour(TextFormat("%d/3", nbDrap), dx + 18, dy - 1, 18,
                 nbDrap == 3 ? VERT_FSTM : CREME, BLEU_NUIT);

    const int nbParades = min(parades, objectifParades());
    const int px = 772;
    texteContour(TextFormat("{ } %d/%d", nbParades, objectifParades()), px, dy - 1, 18,
                 nbParades >= objectifParades() ? VERT_FSTM : CREME, BLEU_NUIT);

    const int sec = int(tempsModule);
    texteContour(TextFormat("%d:%02d / 0:%02d", sec / 60, sec % 60, tempsLimite()),
                 854, dy - 1, 18, tempsModule <= float(tempsLimite()) ? CREME : ROUGE_CORAIL, BLEU_NUIT);

    if (enSalle && boss && boss->estVivant()) {
        const bool colere = boss->estEnColere();
        const float cx = LARGEUR_UI * 0.5f;
        const float nw = MeasureTextEx(police, boss->nom.c_str(), 18.0f, 0.5f).x;
        texteContour(boss->nom.c_str(), int(cx - nw * 0.5f), 10, 18, colere ? OR_DOUX : CREME, BLEU_NUIT);

        const int jx = int(cx) - 160, jy = 34, jw = 320, jh = 14;
        DrawRectangle(jx - 8, jy - 2, 8, jh + 4, BLEU_NUIT);
        DrawRectangle(jx - 6, jy, 5, jh, {132, 162, 190, 255});
        DrawRectangle(jx + jw, jy - 2, 8, jh + 4, BLEU_NUIT);
        DrawRectangle(jx + jw + 1, jy, 5, jh, {132, 162, 190, 255});

        DrawRectangle(jx - 2, jy - 2, jw + 4, jh + 4, BLEU_NUIT);
        DrawRectangle(jx, jy, jw, jh, {22, 30, 44, 240});
        const int bossFill = jw * clamp(boss->vie, 0, boss->vieMax) / max(1, boss->vieMax);
        if (bossFill > 0) {
            DrawRectangle(jx, jy, bossFill, jh, colere ? ROUGE_CORAIL : OR_DOUX);
            DrawRectangle(jx, jy, bossFill, 3, colere ? Color{252, 152, 144, 255} : Color{254, 228, 138, 255});
        }
        for (int s = 1; s < 10; ++s) {
            DrawRectangle(jx + s * (jw / 10), jy, 2, jh, BLEU_NUIT);
        }

        DrawRectangle(int(cx) - 7, jy - 5, 14, 10, BLEU_NUIT);
        DrawRectangle(int(cx) - 5, jy - 3, 10, 6, colere ? ROUGE_CORAIL : OR_DOUX);
        DrawRectangle(int(cx) - 2, jy - 1, 4, 2, CREME);
    }

}

void Jeu::dessinerOverlay() const {
    DrawRectangle(0, 0, LARGEUR_UI, HAUTEUR_UI, Fade({10, 16, 26, 255}, 0.82f));

    if (etat == Etat::Pause) {
        const Rectangle cadre = {300.0f, 142.0f, 360.0f, 240.0f};
        dessinerPanneauFSTM(cadre, {22, 36, 56, 248}, {108, 162, 194, 255}, VERT_FSTM);

        const float pw = MeasureTextEx(police, "PAUSE", 40.0f, 0.5f).x;
        texteContour("PAUSE", int(LARGEUR_UI * 0.5f - pw * 0.5f), 166, 40, CREME, BLEU_NUIT);
        DrawLine(350, 218, 610, 218, {68, 102, 138, 255});

        const char *libelles[2] = {"Reprendre", "Retour au menu"};
        for (int i = 0; i < 2; ++i) {
            const Rectangle btn = {350.0f, float(240 + i * 58), 260.0f, 44.0f};
            const bool actif = (optionPause == i);
            const Color fond = actif ? VERT_FSTM : Color{52, 74, 98, 255};
            const Color ombre = actif ? VERT_OMBRE : Color{30, 46, 64, 255};
            dessinerBouton(btn, libelles[i], fond, ombre, actif ? BLEU_NUIT : CREME, actif);
        }
        return;
    }

    if (etat == Etat::BulletinFinal) {
        const Rectangle carte = {124, 72, 712, 402};
        dessinerPanneauFSTM(carte, {20, 42, 68, 250}, {132, 188, 220, 255}, OR_DOUX);
        dessinerRuban(LARGEUR_UI * 0.5f, 44.0f, 420.0f, 50.0f, "BULLETIN DE PHASE", OR_DOUX, OR_OMBRE);

        DrawRectangle(156, 114, 648, 72, {14, 30, 50, 255});
        DrawRectangleLinesEx({156, 114, 648, 72}, 1.5f, {64, 108, 144, 255});
        const char *moyTxt = formaterMoyenne(sommeNotes());
        const char *mentTxt = mentionUniversitaire(sommeNotes());
        const float mw = MeasureTextEx(police, moyTxt, 32.0f, 0.5f).x;
        const float menW = MeasureTextEx(police, mentTxt, 18.0f, 0.5f).x;
        texteContour(moyTxt, int(LARGEUR_UI * 0.5f - mw * 0.5f), 122, 32, CREME, BLEU_NUIT);
        texteGauche(mentTxt, int(LARGEUR_UI * 0.5f - menW * 0.5f), 158, 18, VERT_FSTM);

        for (int i = 0; i < 4; ++i) {
            const int y = 204 + i * 42;
            DrawRectangle(156, y, 648, 32, {26, 54, 86, 220});
            DrawRectangle(156, y, 36, 32, BLEU_NUIT);
            texteGauche(TextFormat("%02d", i + 1), 165, y + 7, 16, OR_DOUX);
            texteGauche(NOMS_MODULES[i], 206, y + 6, 19, CREME);

            DrawRectangle(540, y + 11, 140, 10, {14, 28, 44, 255});
            const Color colNote = notes[i] >= 12 ? VERT_FSTM : (notes[i] >= 10 ? OR_DOUX : ROUGE_CORAIL);
            DrawRectangle(540, y + 11, 140 * notes[i] / 20, 10, colNote);
            DrawRectangleLinesEx({540, float(y + 11), 140, 10}, 1.0f, {74, 114, 148, 255});

            texteGauche(TextFormat("%d / 20", notes[i]), 704, y + 6, 19, OR_DOUX);
        }

        const Rectangle btnMenu = {210, 404, 220, 44};
        const Rectangle btnRejouer = {530, 404, 220, 44};
        dessinerBouton(btnMenu, "Menu", ROUGE_CORAIL, ROUGE_OMBRE, CREME, optionFin == 1);
        dessinerBouton(btnRejouer, "Rejouer", VERT_FSTM, VERT_OMBRE, BLEU_NUIT, optionFin == 0);
        return;
    }

    const bool echec = (etat == Etat::PartiePerdue);
    const Rectangle carte = {180, 62, 600, 418};
    dessinerPanneauFSTM(carte,
                        echec ? Color{54, 28, 38, 250} : Color{22, 52, 82, 250},
                        echec ? ROUGE_CORAIL : Color{122, 188, 224, 255},
                        echec ? ROUGE_CORAIL : OR_DOUX);

    if (!echec) {
        for (int r = 0; r < 10; ++r) {
            const float a = float(r) * PI / 5.0f;
            triangleSur({480, 208},
                        {480 + cos(a - 0.08f) * 210, 208 + sin(a - 0.08f) * 120},
                        {480 + cos(a + 0.08f) * 210, 208 + sin(a + 0.08f) * 120},
                        Fade(VERT_FSTM, 0.08f));
        }
    }

    dessinerRuban(LARGEUR_UI * 0.5f, 32.0f, 380.0f, 50.0f,
                  echec ? "MODULE NON VALIDÉ" : "MODULE VALIDÉ !",
                  echec ? ROUGE_CORAIL : VERT_FSTM,
                  echec ? ROUGE_OMBRE : VERT_OMBRE);

    texteCentre(TextFormat("Module %02d - %s", module + 1, NOMS_MODULES[module]), 96, 21, CREME);

    const bool reussis[3] = {
        !echec && niveau.compterDrapeauxLeves() == 3,
        !echec && parades >= objectifParades(),
        !echec && tempsModule <= float(tempsLimite())
    };
    const char *nomsObj[3] = {"Présence (P)", "Defences", "Chrono"};
    const int xs[3] = {308, 480, 652};

    for (int i = 0; i < 3; ++i) {
        const Rectangle box = {float(xs[i] - 78), 132.0f, 156.0f, 134.0f};
        DrawRectangleRec(box, echec ? Color{40, 20, 28, 220} : Color{16, 36, 58, 220});
        DrawRectangleLinesEx(box, 1.5f, reussis[i] ? VERT_FSTM : Color{74, 108, 138, 255});

        const int starY = (i == 1) ? 168 : 174;
        const float anim = echec ? 1.0f : clamp((tempsEcranFin - float(i) * 0.12f) * 5.0f, 0.0f, 1.0f);
        dessinerEtoile(float(xs[i]), float(starY), 26.0f * (0.4f + 0.6f * anim),
                       12.0f * (0.4f + 0.6f * anim), reussis[i]);

        const char *val = "";
        if (i == 0) val = TextFormat("%d / 3", niveau.compterDrapeauxLeves());
        else if (i == 1) val = TextFormat("%d / %d", parades, objectifParades());
        else {
            const int dix = int(round(tempsModule * 10.0f));
            val = TextFormat("%d,%d / %d s", dix / 10, dix % 10, tempsLimite());
        }
        const float nw = MeasureTextEx(police, nomsObj[i], 15.0f, 0.5f).x;
        const float vw = MeasureTextEx(police, val, 18.0f, 0.5f).x;
        texteGauche(nomsObj[i], int(xs[i] - nw * 0.5f), 210, 15, {196, 222, 240, 255});
        texteGauche(val, int(xs[i] - vw * 0.5f), 232, 18, reussis[i] ? OR_DOUX : CREME);
    }

    DrawRectangle(292, 294, 376, 54, echec ? Color{38, 18, 24, 255} : Color{14, 30, 50, 255});
    DrawRectangleLinesEx({292, 294, 376, 54}, 2.0f, echec ? ROUGE_CORAIL : OR_DOUX);
    const char *noteTxt = echec ? "NOTE :   0 / 20" : TextFormat("NOTE :   %d / 20", notes[module]);
    const float nw = MeasureTextEx(police, noteTxt, 28.0f, 0.5f).x;
    texteContour(noteTxt, int(LARGEUR_UI * 0.5f - nw * 0.5f), 307, 28, CREME, BLEU_NUIT);

    if (echec && echecNote) {
        texteCentre("La note finale du module est tombée à zéro.", 362, 18, CREME);
    }

    const Rectangle btnGauche = {250, 410, 200, 44};
    const Rectangle btnDroite = {510, 410, 200, 44};
    dessinerBouton(btnGauche, "Menu", VERT_FSTM, VERT_OMBRE, BLEU_NUIT,
                   optionFin == 1);
    const char *lblSuiv = echec ? "Recommencer" : (module < 3 ? "Suivant" : "Bulletin");
    dessinerBouton(btnDroite, lblSuiv, OR_DOUX, OR_OMBRE, BLEU_NUIT,
                   optionFin == 0);
}

void Jeu::dessiner() const {
    ClearBackground({10, 16, 28, 255});
    const Rectangle vue = calculerVue();
    if (vue.width <= 0.0f || vue.height <= 0.0f) return;

    const float echelleUI = vue.width / float(LARGEUR_UI);
    const Camera2D camUI = {{vue.x, vue.y}, {0.0f, 0.0f}, 0.0f, echelleUI};
    const float secousse = (flashParade > 0.42f) ? (int(flashParade * 40) % 2 ? echelleUI * 2.0f : -echelleUI * 2.0f) : 0.0f;
    const Camera2D camMonde = {{vue.x + secousse, vue.y}, {float(cameraX), 0.0f}, 0.0f, echelleUI * 2.0f};
    const Camera2D camFond = {{vue.x, vue.y}, {0.0f, 0.0f}, 0.0f, echelleUI * 2.0f};

    BeginScissorMode(int(vue.x), int(vue.y), int(vue.width), int(vue.height));

    if (etat == Etat::Menu) {
        BeginMode2D(camUI);
        dessinerMenu();
        EndMode2D();
        EndScissorMode();
        return;
    }

    BeginMode2D(camFond);
    niveau.dessinerFond(cameraX, enSalle, tempsNiveau);
    EndMode2D();

    BeginMode2D(camMonde);
    niveau.dessiner(enSalle);
    if (enSalle && boss && boss->estVivant()) boss->dessiner();
    for (const Projectile &p : projectiles) p.dessiner();
    joueur.dessiner();
    for (const Particule &p : particules) {
        DrawLineEx(p.position, {p.position.x - p.vitesse.x * 0.04f, p.position.y - p.vitesse.y * 0.04f},
                   1.5f, Fade(p.couleur, min(1.0f, p.dureeVie * 8.0f)));
    }
    EndMode2D();

    BeginMode2D(camUI);
    if (fonduSalle > 0.0f) DrawRectangle(0, 0, LARGEUR_UI, HAUTEUR_UI, Fade(BLEU_NUIT, fonduSalle / 0.35f));
    dessinerHUD();
    if (etat != Etat::EnCours) dessinerOverlay();
    EndMode2D();

    EndScissorMode();
}
