#include <stdio.h>
#include <stdlib.h>
#include "liste_double.h"

/*
 * Met une liste double dans l'état "vide".
 */
void liste_double_initialiser(ListeDouble *l)
{
    l->tete = NULL;
    l->queue = NULL;
    l->taille = 0;
}

/*
 * Crée un noeud isolé contenant "donnee" (arrête le programme si la
 * mémoire manque).
 */
static NoeudDouble *liste_double_creer_noeud(void *donnee)
{
    NoeudDouble *n = malloc(sizeof(NoeudDouble));
    if (n == NULL) {
        fprintf(stderr, "Erreur : memoire insuffisante (liste double)\n");
        exit(EXIT_FAILURE);
    }
    n->donnee = donnee;
    n->precedent = NULL;
    n->suivant = NULL;
    return n;
}

/*
 * Ajoute un élément au début de la liste.
 */
void liste_double_ajouter_tete(ListeDouble *l, void *donnee)
{
    NoeudDouble *n = liste_double_creer_noeud(donnee);

    n->suivant = l->tete;
    if (l->tete != NULL) {
        l->tete->precedent = n;
    } else {
        l->queue = n;
    }
    l->tete = n;
    l->taille++;
}

/*
 * Ajoute un élément à la fin de la liste (en O(1) grâce au pointeur queue).
 */
void liste_double_ajouter_fin(ListeDouble *l, void *donnee)
{
    NoeudDouble *n = liste_double_creer_noeud(donnee);

    n->precedent = l->queue;
    if (l->queue != NULL) {
        l->queue->suivant = n;
    } else {
        l->tete = n;
    }
    l->queue = n;
    l->taille++;
}

/*
 * Retire le premier élément et le renvoie (NULL si vide).
 */
void *liste_double_retirer_tete(ListeDouble *l)
{
    NoeudDouble *ancien = l->tete;
    void *donnee;

    if (ancien == NULL) {
        return NULL;
    }
    donnee = ancien->donnee;
    l->tete = ancien->suivant;
    if (l->tete != NULL) {
        l->tete->precedent = NULL;
    } else {
        l->queue = NULL;
    }
    free(ancien);
    l->taille--;
    return donnee;
}

/*
 * Retire le dernier élément et le renvoie (NULL si vide).
 */
void *liste_double_retirer_fin(ListeDouble *l)
{
    NoeudDouble *ancien = l->queue;
    void *donnee;

    if (ancien == NULL) {
        return NULL;
    }
    donnee = ancien->donnee;
    l->queue = ancien->precedent;
    if (l->queue != NULL) {
        l->queue->suivant = NULL;
    } else {
        l->tete = NULL;
    }
    free(ancien);
    l->taille--;
    return donnee;
}

/*
 * Renvoie le nombre d'éléments.
 */
int liste_double_taille(const ListeDouble *l)
{
    return l->taille;
}

/*
 * Renvoie 1 si la liste est vide, 0 sinon.
 */
int liste_double_est_vide(const ListeDouble *l)
{
    return l->tete == NULL;
}

/*
 * Supprime tous les noeuds. Si liberer_donnees vaut 1, fait aussi
 * free() sur chaque élément.
 */
void liste_double_vider(ListeDouble *l, int liberer_donnees)
{
    void *donnee;

    while (l->tete != NULL) {
        donnee = liste_double_retirer_tete(l);
        if (liberer_donnees) {
            free(donnee);
        }
    }
}
