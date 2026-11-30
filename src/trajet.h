#ifndef TRAJET_H
#define TRAJET_H

#include "types.h"

/*
 * Construction des trajets par parcours en largeur (BFS) sur le graphe
 * orienté des cases. Un trajet est une liste simple de Position *
 * (sans la case de départ, avec la case d'arrivée).
 */

/* Valeurs possibles de la "colonne autorisée" depuis le couloir haut. */
#define TOUTES_LES_ALLEES (-2)
#define AUCUNE_ALLEE (-1)

int trajet_colonne_autorisee(const Entrepot *e, Position arrivee);
void trajet_calculer(const Entrepot *e, Position depart, Position arrivee, Liste *trajet);
int trajet_longueur(const Entrepot *e, Position depart, Position arrivee);

#endif
