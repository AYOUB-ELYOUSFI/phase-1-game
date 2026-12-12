#include "Jeu.h"

int main() {
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(Jeu::LARGEUR_UI, Jeu::HAUTEUR_UI, "Phase 1 Challenge");
    if (!IsWindowReady()) {
        return 1;
    }

    SetExitKey(KEY_NULL);
    SetWindowMinSize(640, 360);
    SetTargetFPS(60);

    InitAudioDevice();
    Jeu jeu;
    jeu.chargerRessources();

    while (!WindowShouldClose() && !jeu.doitQuitter()) {
        if (IsKeyPressed(KEY_F11)) ToggleBorderlessWindowed();

        const int droite = IsKeyDown(KEY_RIGHT) ? 1 : 0;
        const int gauche = IsKeyDown(KEY_LEFT) ? 1 : 0;
        const Commandes cmd = {
            droite - gauche,
            IsKeyPressed(KEY_UP),
            IsKeyDown(KEY_SPACE),
            IsKeyDown(KEY_UP),
            IsKeyPressed(KEY_DOWN)
        };

        const bool hautMenu = IsKeyPressed(KEY_UP);
        const bool basMenu = IsKeyPressed(KEY_DOWN);
        const bool gaucheMenu = IsKeyPressed(KEY_LEFT);
        const bool droiteMenu = IsKeyPressed(KEY_RIGHT);
        const bool confirmer = IsKeyPressed(KEY_ENTER);
        const bool retour = IsKeyPressed(KEY_ESCAPE);

        jeu.mettreAJour(cmd, hautMenu, basMenu, gaucheMenu, droiteMenu,
                        confirmer, retour, GetFrameTime());

        BeginDrawing();
        jeu.dessiner();
        EndDrawing();
    }

    jeu.dechargerRessources();
    if (IsAudioDeviceReady()) CloseAudioDevice();
    CloseWindow();
    return 0;
}
