#include <stdio.h>
#include <stdlib.h>
#include "liste.h"

/*
 * malloc qui vérifie le résultat : si la mémoire manque, le programme
 * s'arrête avec un message. Utilisée par tous les modules, ce qui évite
 * de répéter le test "== NULL" après chaque malloc.
 */
void *allouer(size_t taille)
{
    void *p = malloc(taille);

    if (p == NULL) {
        fprintf(stderr, "Erreur : memoire insuffisante\n");
        exit(EXIT_FAILURE);
    }
    return p;
}

/*
 * Met une liste dans l'état "vide". À appeler avant toute utilisation.
 * l : la liste à initialiser.
 */
void liste_initialiser(Liste *l)
{
    l->tete = NULL;
    l->taille = 0;
}

/*
 * Crée un nouveau noeud contenant "donnee" (arrête le programme si la
 * mémoire manque).
 * Renvoie le noeud créé, dont le suivant vaut NULL.
 */
static Noeud *liste_creer_noeud(void *donnee)
{
    Noeud *n = allouer(sizeof(Noeud));
    n->donnee = donnee;
    n->suivant = NULL;
    return n;
}

/*
 * Ajoute un élément au début de la liste.
 * l : la liste, donnee : l'élément à ajouter.
 */
void liste_ajouter_tete(Liste *l, void *donnee)
{
    Noeud *n = liste_creer_noeud(donnee);
    n->suivant = l->tete;
    l->tete = n;
    l->taille++;
}

/*
 * Ajoute un élément à la fin de la liste (parcours jusqu'au dernier noeud).
 * l : la liste, donnee : l'élément à ajouter.
 */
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

/*
 * Renvoie le premier élément sans le retirer (NULL si la liste est vide).
 */
void *liste_premier(const Liste *l)
{
    if (l->tete == NULL) {
        return NULL;
    }
    return l->tete->donnee;
}

/*
 * Retire le premier élément de la liste.
 * Renvoie l'élément retiré (NULL si la liste est vide).
 * Le noeud est libéré, mais pas l'élément : c'est à l'appelant de le faire.
 */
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

/*
 * Retire de la liste le premier noeud qui contient exactement "donnee"
 * (comparaison des pointeurs). L'élément lui-même n'est pas libéré.
 * Renvoie 1 si un élément a été retiré, 0 sinon.
 */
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

/*
 * Recherche un élément (comparaison des pointeurs).
 * Renvoie 1 s'il est dans la liste, 0 sinon.
 */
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

/*
 * Renvoie l'élément numéro "indice" (0 = le premier), ou NULL si
 * l'indice est en dehors de la liste.
 */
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

/*
 * Renvoie le nombre d'éléments de la liste.
 */
int liste_taille(const Liste *l)
{
    return l->taille;
}

/*
 * Renvoie 1 si la liste est vide, 0 sinon.
 */
int liste_est_vide(const Liste *l)
{
    return l->tete == NULL;
}

/*
 * Supprime tous les noeuds de la liste.
 * liberer_donnees : 1 pour faire aussi free() sur chaque élément
 * (uniquement si l'élément a été alloué par un simple malloc),
 * 0 pour ne libérer que les noeuds.
 */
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
