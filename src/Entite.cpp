#include "Entite.h"
#include <algorithm>

using namespace std;

Entite::Entite(Rectangle zoneInitiale, int vieInitiale)
    : zone(zoneInitiale), vie(vieInitiale), vieMax(vieInitiale) {}

bool Entite::estVivant() const {
    return vie > 0;
}

void Entite::subirDegats(int degats) {
    if (estVivant() && degats > 0) {
        vie = max(0, vie - degats);
    }
}
