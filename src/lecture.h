#ifndef LECTURE_H
#define LECTURE_H

#include "types.h"

void entrepot_initialiser(Entrepot *e);
int lecture_scenario(Entrepot *e, const char *dossier);
Produit *lecture_chercher_produit(const Entrepot *e, const char *reference);

#endif
