#ifndef STATS_H
#define STATS_H

#include "types.h"

typedef struct {
    int terminees;
    int en_retard;
    int refusees;
    int en_cours;
    int pannes;
    long distance_totale;
    double temps_moyen;
    int score;
} Bilan;

void stats_calculer(const Entrepot *e, Bilan *b);
void stats_afficher_rapport(const Entrepot *e);
int stats_case_plus_embouteillee(const Entrepot *e, Position *ou);
void stats_evenement(Entrepot *e, const char *texte);
const char *stats_nom_etat_robot(ETAT_ROBOT etat);
const char *stats_nom_type_robot(TYPE_ROBOT type);

#endif
