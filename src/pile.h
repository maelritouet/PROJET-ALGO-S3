#ifndef PILE_H
#define PILE_H

/*
 * Pile générique (dernier entré, premier sorti).
 * Utilisée pour le bac d'un robot : le dernier produit pris est au-dessus,
 * et c'est le premier déchargé à la station.
 */

typedef struct NoeudPile {
    void *donnee;
    struct NoeudPile *dessous;
} NoeudPile;

typedef struct {
    NoeudPile *sommet;
    int taille;
} Pile;

void pile_initialiser(Pile *p);
void pile_empiler(Pile *p, void *donnee);
void *pile_depiler(Pile *p);
void *pile_sommet(const Pile *p);
int pile_taille(const Pile *p);
int pile_est_vide(const Pile *p);
void pile_vider(Pile *p, int liberer_donnees);

#endif
