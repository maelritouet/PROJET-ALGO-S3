#include <stdio.h>
#include <stdlib.h>
#include "pile.h"

/*
 * Met une pile dans l'état "vide".
 */
void pile_initialiser(Pile *p)
{
    p->sommet = NULL;
    p->taille = 0;
}

/*
 * Pose un élément sur le dessus de la pile.
 */
void pile_empiler(Pile *p, void *donnee)
{
    NoeudPile *n = malloc(sizeof(NoeudPile));
    if (n == NULL) {
        fprintf(stderr, "Erreur : memoire insuffisante (pile)\n");
        exit(EXIT_FAILURE);
    }
    n->donnee = donnee;
    n->dessous = p->sommet;
    p->sommet = n;
    p->taille++;
}

/*
 * Retire l'élément du dessus et le renvoie (NULL si la pile est vide).
 */
void *pile_depiler(Pile *p)
{
    NoeudPile *ancien = p->sommet;
    void *donnee;

    if (ancien == NULL) {
        return NULL;
    }
    donnee = ancien->donnee;
    p->sommet = ancien->dessous;
    free(ancien);
    p->taille--;
    return donnee;
}

/*
 * Renvoie l'élément du dessus sans le retirer (NULL si vide).
 */
void *pile_sommet(const Pile *p)
{
    if (p->sommet == NULL) {
        return NULL;
    }
    return p->sommet->donnee;
}

/*
 * Renvoie le nombre d'éléments de la pile.
 */
int pile_taille(const Pile *p)
{
    return p->taille;
}

/*
 * Renvoie 1 si la pile est vide, 0 sinon.
 */
int pile_est_vide(const Pile *p)
{
    return p->sommet == NULL;
}

/*
 * Vide la pile. Si liberer_donnees vaut 1, fait aussi free() sur
 * chaque élément.
 */
void pile_vider(Pile *p, int liberer_donnees)
{
    void *donnee;

    while (p->sommet != NULL) {
        donnee = pile_depiler(p);
        if (liberer_donnees) {
            free(donnee);
        }
    }
}
