#include <stdio.h>
#include <stdlib.h>
#include "liste.h"

void *allouer(size_t taille)
{
    void *p = malloc(taille);
    if (p == NULL) {
        fprintf(stderr, "Erreur : memoire insuffisante\n");
        exit(EXIT_FAILURE);
    }
    return p;
}

void liste_initialiser(Liste *l)
{
    l->tete = NULL;
    l->taille = 0;
}

static Noeud *liste_creer_noeud(void *donnee)
{
    Noeud *n = allouer(sizeof(Noeud));
    n->donnee = donnee;
    n->suivant = NULL;
    return n;
}

void liste_ajouter_tete(Liste *l, void *donnee)
{
    Noeud *n = liste_creer_noeud(donnee);
    n->suivant = l->tete;
    l->tete = n;
    l->taille++;
}

void liste_ajouter_fin(Liste *l, void *donnee)
{
    Noeud *n = liste_creer_noeud(donnee);
    Noeud *courant;
    if (l->tete == NULL) {
        l->tete = n;
    } else {
        courant = l->tete;
        while (courant->suivant != NULL) {
            courant = courant->suivant;
        }
        courant->suivant = n;
    }
    l->taille++;
}

void *liste_premier(const Liste *l)
{
    if (l->tete == NULL) {
        return NULL;
    }
    return l->tete->donnee;
}

void *liste_retirer_tete(Liste *l)
{
    Noeud *ancien = l->tete;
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

int liste_retirer(Liste *l, void *donnee)
{
    Noeud *precedent = NULL;
    Noeud *courant = l->tete;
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

int liste_contient(const Liste *l, const void *donnee)
{
    Noeud *courant = l->tete;
    while (courant != NULL) {
        if (courant->donnee == donnee) {
            return 1;
        }
        courant = courant->suivant;
    }
    return 0;
}

void *liste_element(const Liste *l, int indice)
{
    Noeud *courant = l->tete;
    int i = 0;
    if (indice < 0) {
        return NULL;
    }
    while (courant != NULL && i < indice) {
        courant = courant->suivant;
        i++;
    }
    if (courant == NULL) {
        return NULL;
    }
    return courant->donnee;
}

int liste_taille(const Liste *l)
{
    return l->taille;
}

int liste_est_vide(const Liste *l)
{
    return l->tete == NULL;
}

void liste_vider(Liste *l, int liberer_donnees)
{
    void *donnee;
    while (l->tete != NULL) {
        donnee = liste_retirer_tete(l);
        if (liberer_donnees) {
            free(donnee);
        }
    }
}
