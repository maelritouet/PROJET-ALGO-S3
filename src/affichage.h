#ifndef AFFICHAGE_H
#define AFFICHAGE_H

#include "types.h"

void affichage_ecran(const Entrepot *e, const InstantHistorique *instant, int en_historique);
void affichage_robot(const Robot *r);
void affichage_commande(const Commande *c);

#endif
