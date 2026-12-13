#ifndef TRAJET_H
#define TRAJET_H

#include "types.h"

#define TOUTES_LES_ALLEES (-2)
#define AUCUNE_ALLEE (-1)

int trajet_colonne_autorisee(const Entrepot *e, Position arrivee);
void trajet_calculer(const Entrepot *e, Position depart, Position arrivee, Liste *trajet);
int trajet_longueur(const Entrepot *e, Position depart, Position arrivee);

#endif
