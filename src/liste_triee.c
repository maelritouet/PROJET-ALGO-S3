#include <stdio.h>
#include <stdlib.h>
#include "liste_triee.h"

/*
 * Met une liste triée dans l'état "vide".
 */
void liste_triee_initialiser(ListeTriee *l)
{
    l->tete = NULL;
    l->taille = 0;
}

/*
 * Insère "donnee" avec la clé "cle" à la bonne place.
 * On avance tant que la clé du noeud suivant est <= cle : ainsi, à clé
 * égale, le nouvel élément se retrouve après les anciens.
 */
void liste_triee_inserer(ListeTriee *l, int cle, void *donnee)
{
    NoeudTrie *n = malloc(sizeof(NoeudTrie));
    NoeudTrie *courant;

    if (n == NULL) {
        fprintf(stderr, "Erreur : memoire insuffisante (liste triee)\n");
        exit(EXIT_FAILURE);
    }
    n->cle = cle;
    n->donnee = donnee;

    /* Cas 1 : insertion en tête (liste vide ou clé plus petite que la tête). */
    if (l->tete == NULL || cle < l->tete->cle) {
        n->suivant = l->tete;
        l->tete = n;
    } else {
        /* Cas 2 : on cherche le dernier noeud dont la clé est <= cle. */
        courant = l->tete;
        while (courant->suivant != NULL && courant->suivant->cle <= cle) {
            courant = courant->suivant;
        }
        n->suivant = courant->suivant;
        courant->suivant = n;
    }
    l->taille++;
}

/*
 * Renvoie le premier élément (plus petite clé) sans le retirer, ou NULL.
 */
void *liste_triee_premier(const ListeTriee *l)
{
    if (l->tete == NULL) {
        return NULL;
    }
    return l->tete->donnee;
}

/*
 * Renvoie la clé du premier élément. La liste ne doit pas être vide.
 */
int liste_triee_premiere_cle(const ListeTriee *l)
{
    return l->tete->cle;
}

/*
 * Renvoie la clé du dernier élément (la plus grande).
 * La liste ne doit pas être vide.
 */
int liste_triee_derniere_cle(const ListeTriee *l)
{
    NoeudTrie *courant = l->tete;

    while (courant->suivant != NULL) {
        courant = courant->suivant;
    }
    return courant->cle;
}

/*
 * Retire le premier élément et le renvoie (NULL si la liste est vide).
 */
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

/*
 * Retire le noeud qui contient "donnee" (comparaison des pointeurs).
 * Renvoie 1 si trouvé et retiré, 0 sinon.
 */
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

/*
 * Renvoie le nombre d'éléments.
 */
int liste_triee_taille(const ListeTriee *l)
{
    return l->taille;
}

/*
 * Renvoie 1 si la liste est vide, 0 sinon.
 */
int liste_triee_est_vide(const ListeTriee *l)
{
    return l->tete == NULL;
}

/*
 * Supprime tous les noeuds. Si liberer_donnees vaut 1, fait aussi
 * free() sur chaque élément.
 */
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
