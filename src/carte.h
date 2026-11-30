#ifndef CARTE_H
#define CARTE_H

#include "types.h"

/*
 * Carte de l'entrepôt : tableau 2D alloué dynamiquement (carte[y][x]),
 * accès aux cases, vérification de l'organisation imposée par le sujet,
 * case de prélèvement d'une étagère et case d'accès d'une station.
 */

void carte_allouer(Entrepot *e, int largeur, int hauteur);
void carte_liberer(Entrepot *e);

int carte_type_depuis_caractere(char c, TYPE_CASE *type);
char carte_caractere(TYPE_CASE type);

int carte_dans_limites(const Entrepot *e, int x, int y);
int carte_est_circulation(const Entrepot *e, int x, int y);
int carte_est_station(const Entrepot *e, int x, int y);
int carte_est_couloir(const Entrepot *e, int x, int y);
int carte_est_case_acces(const Entrepot *e, int x, int y);
int carte_meme_position(Position a, Position b);

Position carte_case_suivante(const Entrepot *e, Position p);
int carte_case_prelevement(const Entrepot *e, Position etagere, Position *prelevement);
int carte_case_acces(const Entrepot *e, Position station, Position *acces);

int carte_verifier(const Entrepot *e, const char *fichier);

#endif
