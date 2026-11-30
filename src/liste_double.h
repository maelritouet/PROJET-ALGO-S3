#ifndef LISTE_DOUBLE_H
#define LISTE_DOUBLE_H

/*
 * Liste doublement chaînée générique : chaque noeud connaît son
 * précédent et son suivant, on peut donc la parcourir dans les deux sens.
 * Utilisée pour l'historique des derniers ticks.
 */

typedef struct NoeudDouble {
    void *donnee;
    struct NoeudDouble *precedent;
    struct NoeudDouble *suivant;
} NoeudDouble;

typedef struct {
    NoeudDouble *tete;
    NoeudDouble *queue;
    int taille;
} ListeDouble;

void liste_double_initialiser(ListeDouble *l);
void liste_double_ajouter_tete(ListeDouble *l, void *donnee);
void liste_double_ajouter_fin(ListeDouble *l, void *donnee);
void *liste_double_retirer_tete(ListeDouble *l);
void *liste_double_retirer_fin(ListeDouble *l);
int liste_double_taille(const ListeDouble *l);
int liste_double_est_vide(const ListeDouble *l);
void liste_double_vider(ListeDouble *l, int liberer_donnees);

#endif
