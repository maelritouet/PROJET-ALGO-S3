#include <stdio.h>
#include <stdlib.h>
#include "liste_triee.h"
#include "liste.h"

void liste_triee_initialiser(ListeTriee *l)
{
    l->tete = NULL;
    l->taille = 0;
}

void liste_triee_inserer(ListeTriee *l, int cle, void *donnee)
{
    NoeudTrie *n = allouer(sizeof(NoeudTrie));
    NoeudTrie *courant;
    n->cle = cle;
    n->donnee = donnee;
    if (l->tete == NULL || cle < l->tete->cle) {
        n->suivant = l->tete;
        l->tete = n;
    } else {
        courant = l->tete;
        while (courant->suivant != NULL && courant->suivant->cle <= cle) {
            courant = courant->suivant;
        }
        n->suivant = courant->suivant;
        courant->suivant = n;
    }
    l->taille++;
}

void *liste_triee_premier(const ListeTriee *l)
{
    if (l->tete == NULL) {
        return NULL;
    }
    return l->tete->donnee;
}

int liste_triee_premiere_cle(const ListeTriee *l)
{
    return l->tete->cle;
}

int liste_triee_derniere_cle(const ListeTriee *l)
{
    NoeudTrie *courant = l->tete;
    while (courant->suivant != NULL) {
        courant = courant->suivant;
    }
    return courant->cle;
}

void *liste_triee_retirer_tete(ListeTriee *l)
{
    NoeudTrie *ancien = l->tete;
    void *donnee;
    if (ancien == NULL) {
        return NULL;
    }
    donnee = ancien->donnee;
    l->tete = ancien->suivant;
    free(ancien);
    l->taille--;
    return donnee;
}

int liste_triee_retirer(ListeTriee *l, void *donnee)
{
    NoeudTrie *precedent = NULL;
    NoeudTrie *courant = l->tete;
    while (courant != NULL && courant->donnee != donnee) {
        precedent = courant;
        courant = courant->suivant;
    }
    if (courant == NULL) {
        return 0;
    }
    if (precedent == NULL) {
        l->tete = courant->suivant;
    } else {
        precedent->suivant = courant->suivant;
    }
    free(courant);
    l->taille--;
    return 1;
}

int liste_triee_taille(const ListeTriee *l)
{
    return l->taille;
}

int liste_triee_est_vide(const ListeTriee *l)
{
    return l->tete == NULL;
}

void liste_triee_vider(ListeTriee *l, int liberer_donnees)
{
    void *donnee;
    while (l->tete != NULL) {
        donnee = liste_triee_retirer_tete(l);
        if (liberer_donnees) {
            free(donnee);
        }
    }
}
