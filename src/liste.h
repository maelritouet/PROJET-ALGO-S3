#ifndef LISTE_H
#define LISTE_H

/*
 * Liste simplement chaînée générique.
 * Chaque noeud contient un pointeur "donnee" vers n'importe quel objet
 * (Robot *, Produit *, LigneCommande *, Position *...).
 * Utilisée pour : robots, catalogue des produits, lignes de commande,
 * trajet d'un robot (on retire les cases en tête au fur et à mesure).
 */

#include <stddef.h>

/* malloc qui arrête le programme si la mémoire manque (voir liste.c). */
void *allouer(size_t taille);

typedef struct Noeud {
    void *donnee;
    struct Noeud *suivant;
} Noeud;

typedef struct {
    Noeud *tete;
    int taille;
} Liste;

void liste_initialiser(Liste *l);
void liste_ajouter_tete(Liste *l, void *donnee);
void liste_ajouter_fin(Liste *l, void *donnee);
void *liste_premier(const Liste *l);
void *liste_retirer_tete(Liste *l);
int liste_retirer(Liste *l, void *donnee);
int liste_contient(const Liste *l, const void *donnee);
void *liste_element(const Liste *l, int indice);
int liste_taille(const Liste *l);
int liste_est_vide(const Liste *l);
void liste_vider(Liste *l, int liberer_donnees);

#endif
