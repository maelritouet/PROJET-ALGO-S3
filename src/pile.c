#include <stdio.h>
#include <stdlib.h>
#include "pile.h"
#include "liste.h"

void pile_initialiser(Pile *p)
{
    p->sommet = NULL;
    p->taille = 0;
}

void pile_empiler(Pile *p, void *donnee)
{
    NoeudPile *n = allouer(sizeof(NoeudPile));
    n->donnee = donnee;
    n->dessous = p->sommet;
    p->sommet = n;
    p->taille++;
}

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

void *pile_sommet(const Pile *p)
{
    if (p->sommet == NULL) {
        return NULL;
    }
    return p->sommet->donnee;
}

int pile_taille(const Pile *p)
{
    return p->taille;
}

int pile_est_vide(const Pile *p)
{
    return p->sommet == NULL;
}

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
