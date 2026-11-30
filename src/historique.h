#ifndef HISTORIQUE_H
#define HISTORIQUE_H

#include "types.h"

/*
 * Historique des TAILLE_HISTORIQUE derniers ticks dans une liste
 * doublement chaînée (on peut le parcourir en avant et en arrière).
 * Chaque élément est un InstantHistorique : position et état de chaque robot.
 */

void historique_enregistrer(Entrepot *e);
void historique_vider(Entrepot *e);

#endif
