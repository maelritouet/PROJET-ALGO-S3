#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "commandes.h"
#include "station.h"
#include "trajet.h"
#include "stats.h"
#include "batterie.h"
#include "config.h"

/* ------------------------------------------------------------------ */
/*                        Compatibilité robot                          */
/* ------------------------------------------------------------------ */

/*
 * Renvoie la charge maximale (kg) d'un type de robot.
 */
double commandes_charge_max(TYPE_ROBOT type)
{
    double charges[] = {CHARGE_MAX_LEGER, CHARGE_MAX_STANDARD, CHARGE_MAX_LOURD};

    return charges[type];   /* même ordre que l'énuméré TYPE_ROBOT */
}

/*
 * Un robot est compatible avec une commande s'il peut transporter au
 * moins une unité de chacun de ses produits : poids unitaire <= charge
 * max, et produit volumineux => robot lourd.
 * Renvoie 1 si compatible, 0 sinon.
 */
int commandes_robot_compatible(const Commande *c, const Robot *r)
{
    Noeud *n;

    for (n = c->lignes.tete; n != NULL; n = n->suivant) {
        LigneCommande *l = n->donnee;
        if (l->produit->categorie == PRODUIT_VOLUMINEUX && r->type != ROBOT_LOURD) {
            return 0;
        }
        if (l->produit->poids > commandes_charge_max(r->type)) {
            return 0;
        }
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/*                    Arrivée des commandes et stock                   */
/* ------------------------------------------------------------------ */

/*
 * Renvoie la quantité totale de produit p demandée par la commande
 * (le même produit peut apparaître sur plusieurs lignes).
 */
static int quantite_totale(const Commande *c, const Produit *p)
{
    int total = 0;
    Noeud *n;

    for (n = c->lignes.tete; n != NULL; n = n->suivant) {
        LigneCommande *l = n->donnee;
        if (l->produit == p) {
            total += l->quantite;
        }
    }
    return total;
}

/*
 * Renvoie 1 si le stock disponible (stock - réservé) suffit pour toutes
 * les lignes de la commande, 0 sinon.
 */
static int stock_suffisant(const Commande *c)
{
    Noeud *n;

    for (n = c->lignes.tete; n != NULL; n = n->suivant) {
        LigneCommande *l = n->donnee;
        Produit *p = l->produit;
        if (p->stock - p->stock_reserve < quantite_totale(c, p)) {
            return 0;
        }
    }
    return 1;
}

/*
 * Réserve le stock de toutes les lignes : une autre commande ne pourra
 * plus compter sur ces unités.
 */
static void reserver_stock(Commande *c)
{
    Noeud *n;

    for (n = c->lignes.tete; n != NULL; n = n->suivant) {
        LigneCommande *l = n->donnee;
        l->produit->stock_reserve += l->quantite;
    }
}

/*
 * Renvoie 1 si au moins un robot de la flotte peut transporter la commande.
 */
static int flotte_compatible(const Entrepot *e, const Commande *c)
{
    Noeud *n;

    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        if (commandes_robot_compatible(c, n->donnee)) {
            return 1;
        }
    }
    return 0;
}

/*
 * Refuse une commande et journalise la raison.
 */
static void refuser(Entrepot *e, Commande *c, const char *raison)
{
    char texte[160];

    c->etat = COMMANDE_REFUSEE;
    snprintf(texte, sizeof(texte), "tick %d : commande %s refusee (%s)", e->tick, c->id, raison);
    stats_evenement(e, texte);
}

/*
 * Traite les commandes dont le tick d'arrivée est atteint : elles sont
 * refusées (stock insuffisant ou aucun robot capable) ou mises en attente
 * (express dans la liste triée par échéance, standard dans la file).
 */
void commandes_gerer_arrivees(Entrepot *e)
{
    Commande *c;

    while (!liste_triee_est_vide(&e->commandes_a_venir)
           && liste_triee_premiere_cle(&e->commandes_a_venir) <= e->tick) {
        c = liste_triee_retirer_tete(&e->commandes_a_venir);
        if (!stock_suffisant(c)) {
            refuser(e, c, "stock insuffisant");
        } else if (!flotte_compatible(e, c)) {
            refuser(e, c, "aucun robot ne peut la transporter");
        } else {
            reserver_stock(c);
            c->etat = COMMANDE_EN_ATTENTE;
            if (c->priorite == PRIORITE_EXPRESS) {
                liste_triee_inserer(&e->express_en_attente, c->echeance, c);
            } else {
                file_enfiler(&e->standard_en_attente, c);
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*                            Affectation                              */
/* ------------------------------------------------------------------ */

/*
 * Un robot est libre s'il n'a pas de commande et n'est pas en panne.
 */
static int robot_est_libre(const Robot *r)
{
    return r->commande == NULL && r->etat != EN_PANNE;
}

/*
 * Renvoie 1 s'il reste au moins un robot libre.
 */
static int il_reste_un_robot_libre(const Entrepot *e)
{
    Noeud *n;

    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        if (robot_est_libre(n->donnee)) {
            return 1;
        }
    }
    return 0;
}

/*
 * Longueur du trajet du robot jusqu'au premier arrêt de la commande,
 * c'est-à-dire jusqu'à la case de prélèvement la plus proche parmi ses
 * lignes. Renvoie -1 si aucune n'est accessible.
 */
static int distance_premier_arret(const Entrepot *e, const Robot *r, const Commande *c)
{
    int meilleure = -1, d;
    Noeud *n;

    for (n = c->lignes.tete; n != NULL; n = n->suivant) {
        LigneCommande *l = n->donnee;
        d = trajet_longueur(e, r->position, l->produit->prelevement);
        if (d >= 0 && (meilleure < 0 || d < meilleure)) {
            meilleure = d;
        }
    }
    return meilleure;
}

/*
 * Estime en combien de ticks le robot r terminerait la commande c
 * (niveau 3, AFFECTATION_RAPIDE). Estimation volontairement simple :
 *   - aller au premier arrêt, puis une boucle « arrêt -> station P »
 *     par tournée nécessaire (poids total / charge max, au moins 1) ;
 *   - un robot lourd met 2 ticks par case ;
 *   - 2 ticks par unité (1 pour la prendre, 1 pour la déposer) ;
 *   - s'il n'a pas une batterie pleine, le temps de recharge qui manque.
 * d_premier : longueur du trajet jusqu'au premier arrêt (déjà calculée).
 */
static int temps_estime(const Entrepot *e, const Robot *r, const Commande *c, int d_premier)
{
    Station *station = station_choisir_preparation(e);
    double poids = 0.0;
    int unites = 0, tournees, boucle, ticks_par_case, temps;
    Noeud *n;
    LigneCommande *premiere = c->lignes.tete->donnee;

    for (n = c->lignes.tete; n != NULL; n = n->suivant) {
        LigneCommande *l = n->donnee;
        poids += l->quantite * l->produit->poids;
        unites += l->quantite;
    }
    tournees = 1 + (int)(poids / commandes_charge_max(r->type));
    boucle = trajet_longueur(e, premiere->produit->prelevement, station->position);
    ticks_par_case = (r->type == ROBOT_LOURD) ? 2 : 1;
    temps = (d_premier + tournees * boucle) * ticks_par_case + 2 * unites;
    temps += (BATTERIE_PLEINE - r->batterie) / (RECHARGE_PAR_TICK * 10);
    return temps;
}

/*
 * Choisit le robot libre et compatible qui convient le mieux :
 *   - AFFECTATION_RAPIDE = 1 : celui qui terminerait la commande le plus tôt ;
 *   - AFFECTATION_RAPIDE = 0 : celui dont le trajet jusqu'au premier arrêt
 *     est le plus court.
 * À égalité, le premier du fichier. Renvoie NULL si aucun robot ne convient.
 */
static Robot *choisir_robot(const Entrepot *e, const Commande *c)
{
    Robot *meilleur = NULL;
    int cout_meilleur = 0, d, cout;
    Noeud *n;

    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (!robot_est_libre(r) || !commandes_robot_compatible(c, r)) {
            continue;
        }
        d = distance_premier_arret(e, r, c);
        if (d < 0) {
            continue;
        }
        cout = AFFECTATION_RAPIDE ? temps_estime(e, r, c, d) : d;
        if (meilleur == NULL || cout < cout_meilleur) {
            meilleur = r;
            cout_meilleur = cout;
        }
    }
    return meilleur;
}

/*
 * Lance une commande : choix de la station P, lien commande <-> robot.
 * Le robot décidera de sa tournée au début de son prochain tour d'action
 * (champ doit_decider).
 */
static void lancer(Entrepot *e, Commande *c, Robot *r)
{
    char texte[160];

    c->etat = COMMANDE_EN_PREPARATION;
    c->station = station_choisir_preparation(e);
    c->station->nb_commandes++;
    c->robot = r;
    r->commande = c;
    r->doit_decider = 1;
    snprintf(texte, sizeof(texte), "tick %d : commande %s confiee a %s (station %s)",
             e->tick, c->id, r->id, c->station->id);
    stats_evenement(e, texte);
}

/*
 * Affecte les commandes en attente aux robots libres.
 * Les express (triées par échéance) passent toujours avant les standard
 * (file). Une commande qu'aucun robot libre ne peut prendre (par exemple
 * un produit volumineux alors que les robots lourds sont occupés) reste
 * en attente sans bloquer les suivantes.
 */
void commandes_affecter(Entrepot *e)
{
    NoeudTrie *n = e->express_en_attente.tete, *suivant;
    Commande *c;
    Robot *r;
    int i, nb;

    while (n != NULL && il_reste_un_robot_libre(e)) {
        suivant = n->suivant;            /* n peut être supprimé juste après */
        c = n->donnee;
        r = choisir_robot(e, c);
        if (r != NULL) {
            liste_triee_retirer(&e->express_en_attente, c);
            lancer(e, c, r);
        }
        n = suivant;
    }

    /* File standard : on défile chaque commande une fois ; celles qui ne
       peuvent pas partir sont ré-enfilées. Après un tour complet, leur
       ordre relatif est inchangé. */
    nb = file_taille(&e->standard_en_attente);
    for (i = 0; i < nb; i++) {
        c = file_defiler(&e->standard_en_attente);
        r = il_reste_un_robot_libre(e) ? choisir_robot(e, c) : NULL;
        if (r != NULL) {
            lancer(e, c, r);
        } else {
            file_enfiler(&e->standard_en_attente, c);
        }
    }
}

/* ------------------------------------------------------------------ */
/*                              Tournées                               */
/* ------------------------------------------------------------------ */

/*
 * Renvoie 1 s'il reste des unités de la commande qui ne sont dans aucune
 * tournée.
 */
int commandes_reste_a_planifier(const Commande *c)
{
    Noeud *n;

    for (n = c->lignes.tete; n != NULL; n = n->suivant) {
        LigneCommande *l = n->donnee;
        if (l->quantite_planifiee < l->quantite) {
            return 1;
        }
    }
    return 0;
}

/*
 * Rang de passage d'une case de prélèvement sur le circuit, à partir de
 * la position du robot (plus petit = visité plus tôt).
 * Un tour de circuit ne descend qu'une seule allée : on regroupe donc les
 * arrêts par allée, dans l'ordre où le robot atteindra le haut de chaque
 * allée (distance jusqu'à la case (x, 1)), puis de haut en bas (y).
 * Cas particulier : si le robot est déjà dans l'allée, au-dessus de la
 * case, il l'atteint directement sans faire de tour.
 */
static int rang_de_passage(const Entrepot *e, const Robot *r, Position s)
{
    Position haut_allee;
    int d;

    /* Robot dans la même colonne, entre le couloir haut et la case. */
    if (r->position.x == s.x && r->position.y >= 1 && r->position.y <= s.y) {
        return s.y;
    }
    haut_allee.x = s.x;
    haut_allee.y = 1;
    d = trajet_longueur(e, r->position, haut_allee);
    return (d + 1) * e->hauteur + s.y;
}

/*
 * Crée un arrêt (prendre nb unités de la ligne l) et l'insère dans la
 * liste triée des arrêts du robot.
 */
static void ajouter_arret(Robot *r, LigneCommande *l, int nb, int rang)
{
    Arret *a = allouer(sizeof(Arret));
    a->produit = l->produit;
    a->quantite = nb;
    a->ligne = l;
    l->quantite_planifiee += nb;
    liste_triee_inserer(&r->arrets, rang, a);
}

/*
 * Nombre d'unités d'un produit de poids "poids" que l'on peut ajouter
 * avec "place" kg disponibles, sans dépasser "reste" unités.
 */
static int unites_possibles(double poids, double place, int reste)
{
    int nb = (int)((place + 1e-9) / poids);   /* 1e-9 : évite 2.9999 -> 2 */

    if (nb > reste) {
        nb = reste;
    }
    return nb;
}

/*
 * Ajoute à la tournée les lignes NON fragiles, tant que le poids le permet
 * (une ligne trop lourde est découpée : le reste ira dans une prochaine
 * tournée). Sans TOURNEES (niveau 1), on s'arrête après la première ligne.
 * Renvoie le poids total ajouté.
 */
static double planifier_non_fragiles(Entrepot *e, Robot *r, double capacite)
{
    double poids = 0.0;
    int nb;
    Noeud *n;

    for (n = r->commande->lignes.tete; n != NULL; n = n->suivant) {
        LigneCommande *l = n->donnee;
        if (l->produit->categorie == PRODUIT_FRAGILE) {
            continue;
        }
        nb = unites_possibles(l->produit->poids, capacite - poids, l->quantite - l->quantite_planifiee);
        if (nb > 0) {
            ajouter_arret(r, l, nb, rang_de_passage(e, r, l->produit->prelevement));
            poids += nb * l->produit->poids;
            if (!TOURNEES) {
                return poids;
            }
        }
    }
    return poids;
}

/*
 * Ajoute au plus UNE unité d'un produit fragile, à condition qu'elle soit
 * le dernier arrêt de la tournée (rang >= celui de tous les autres
 * arrêts) : ainsi rien ne sera posé dessus dans le bac. Sinon elle
 * attendra une prochaine tournée.
 */
static void planifier_un_fragile(Entrepot *e, Robot *r, double place)
{
    int rang;
    Noeud *n;

    if (!TOURNEES && !liste_triee_est_vide(&r->arrets)) {
        return;
    }
    for (n = r->commande->lignes.tete; n != NULL; n = n->suivant) {
        LigneCommande *l = n->donnee;
        if (l->produit->categorie != PRODUIT_FRAGILE || l->quantite_planifiee >= l->quantite
            || l->produit->poids > place + 1e-9) {
            continue;
        }
        rang = rang_de_passage(e, r, l->produit->prelevement);
        if (liste_triee_est_vide(&r->arrets) || rang >= liste_triee_derniere_cle(&r->arrets)) {
            ajouter_arret(r, l, 1, rang);
            return;
        }
    }
}

/*
 * Prépare la prochaine tournée du robot pour sa commande : remplit la
 * liste triée de ses arrêts (ordre de passage sur le circuit) en
 * respectant sa charge maximale et la règle du produit fragile.
 * Chaque tournée contient au moins une unité (le robot est compatible).
 */
void commandes_planifier_tournee(Entrepot *e, Robot *r)
{
    double capacite = commandes_charge_max(r->type) - r->charge;
    double poids = planifier_non_fragiles(e, r, capacite);

    planifier_un_fragile(e, r, capacite - poids);
}

/*
 * Retire le dernier arrêt de la tournée du robot : ses unités redeviennent
 * "à planifier" pour une prochaine tournée.
 */
void commandes_annuler_dernier_arret(Robot *r)
{
    NoeudTrie *n = r->arrets.tete;
    Arret *a;

    if (n == NULL) {
        return;
    }
    while (n->suivant != NULL) {
        n = n->suivant;
    }
    a = n->donnee;
    a->ligne->quantite_planifiee -= a->quantite;
    liste_triee_retirer(&r->arrets, a);
    free(a);
}

/* ------------------------------------------------------------------ */
/*                          Dépôt et fin                               */
/* ------------------------------------------------------------------ */

/*
 * Renvoie 1 si toutes les lignes de la commande ont été déposées.
 */
static int commande_complete(const Commande *c)
{
    Noeud *n;

    for (n = c->lignes.tete; n != NULL; n = n->suivant) {
        LigneCommande *l = n->donnee;
        if (l->quantite_deposee < l->quantite) {
            return 0;
        }
    }
    return 1;
}

/*
 * Termine une commande : à l'heure ou en retard selon l'échéance.
 */
static void terminer(Entrepot *e, Commande *c)
{
    char texte[160];

    c->tick_fin = e->tick;
    c->etat = (e->tick > c->echeance) ? COMMANDE_EN_RETARD : COMMANDE_TERMINEE;
    c->station->nb_commandes--;
    liste_ajouter_fin(&e->commandes_terminees, c);
    snprintf(texte, sizeof(texte), "tick %d : commande %s terminee%s", e->tick, c->id,
             c->etat == COMMANDE_EN_RETARD ? " EN RETARD" : "");
    stats_evenement(e, texte);
}

/*
 * Enregistre le dépôt d'une unité du produit p par le robot à la station
 * de sa commande, et termine la commande si c'était la dernière unité.
 */
void commandes_deposer(Entrepot *e, Robot *r, Produit *p)
{
    Commande *c = r->commande;
    Noeud *n;

    for (n = c->lignes.tete; n != NULL; n = n->suivant) {
        LigneCommande *l = n->donnee;
        if (l->produit == p && l->quantite_deposee < l->quantite) {
            l->quantite_deposee++;
            break;
        }
    }
    if (commande_complete(c)) {
        terminer(e, c);
    }
}

/* ------------------------------------------------------------------ */
/*                            Recherche                                */
/* ------------------------------------------------------------------ */

/*
 * Renvoie la commande d'identifiant "id", ou NULL.
 */
Commande *commandes_chercher(const Entrepot *e, const char *id)
{
    Noeud *n;

    for (n = e->commandes.tete; n != NULL; n = n->suivant) {
        Commande *c = n->donnee;
        if (strcmp(c->id, id) == 0) {
            return c;
        }
    }
    return NULL;
}

/*
 * Renvoie le nom lisible d'un état de commande.
 */
const char *commandes_nom_etat(ETAT_COMMANDE etat)
{
    const char *noms[] = {"A_VENIR", "EN_ATTENTE", "EN_PREPARATION", "TERMINEE", "EN_RETARD", "REFUSEE"};

    return noms[etat];   /* même ordre que l'énuméré ETAT_COMMANDE */
}
