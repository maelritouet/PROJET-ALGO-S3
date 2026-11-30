#ifndef LECTURE_H
#define LECTURE_H

#include "types.h"

/*
 * Lecture et validation des quatre fichiers d'un scénario.
 * En cas d'erreur, un message "fichier:ligne: cause" est écrit sur stderr.
 */

void entrepot_initialiser(Entrepot *e);
int lecture_scenario(Entrepot *e, const char *dossier);
Produit *lecture_chercher_produit(const Entrepot *e, const char *reference);

#endif
