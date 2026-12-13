#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "commandes.h"
#include "station.h"
#include "trajet.h"
#include "stats.h"
#include "batterie.h"
#include "config.h"

double commandes_charge_max(TYPE_ROBOT type)
{
    double charges[] = {CHARGE_MAX_LEGER, CHARGE_MAX_STANDARD, CHARGE_MAX_LOURD};
    return charges[type];
}

int commandes_robot_compatible(const Commande *c, const Robot *r)
{
    for (Noeud *n = c->lignes.tete; n != NULL; n = n->suivant) {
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

static int quantite_totale(const Commande *c, const Produit *p)
{
    int total = 0;
    for (Noeud *n = c->lignes.tete; n != NULL; n = n->suivant) {
        LigneCommande *l = n->donnee;
        if (l->produit == p) {
            total += l->quantite;
        }
    }
    return total;
}

static int stock_suffisant(const Commande *c)
{
    for (Noeud *n = c->lignes.tete; n != NULL; n = n->suivant) {
        LigneCommande *l = n->donnee;
        Produit *p = l->produit;
        if (p->stock - p->stock_reserve < quantite_totale(c, p)) {
            return 0;
        }
    }
    return 1;
}

static void reserver_stock(Commande *c)
{
    for (Noeud *n = c->lignes.tete; n != NULL; n = n->suivant) {
        LigneCommande *l = n->donnee;
        l->produit->stock_reserve += l->quantite;
    }
}

static int flotte_compatible(const Entrepot *e, const Commande *c)
{
    for (Noeud *n = e->robots.tete; n != NULL; n = n->suivant) {
        if (commandes_robot_compatible(c, n->donnee)) {
            return 1;
        }
    }
    return 0;
}

static void refuser(Entrepot *e, Commande *c, const char *raison)
{
    char texte[160];
    c->etat = COMMANDE_REFUSEE;
    snprintf(texte, sizeof(texte), "tick %d : commande %s refusee (%s)", e->tick, c->id, raison);
    stats_evenement(e, texte);
}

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

static int robot_est_libre(const Robot *r)
{
    return r->commande == NULL && r->etat != EN_PANNE;
}

static int il_reste_un_robot_libre(const Entrepot *e)
{
    for (Noeud *n = e->robots.tete; n != NULL; n = n->suivant) {
        if (robot_est_libre(n->donnee)) {
            return 1;
        }
    }
    return 0;
}

static int distance_premier_arret(const Entrepot *e, const Robot *r, const Commande *c)
{
    int meilleure = -1, d;
    for (Noeud *n = c->lignes.tete; n != NULL; n = n->suivant) {
        LigneCommande *l = n->donnee;
        d = trajet_longueur(e, r->position, l->produit->prelevement);
        if (d >= 0 && (meilleure < 0 || d < meilleure)) {
            meilleure = d;
        }
    }
    return meilleure;
}

static int temps_estime(const Entrepot *e, const Robot *r, const Commande *c, int d_premier)
{
    Station *station = station_choisir_preparation(e);
    double poids = 0.0;
    int unites = 0, tournees, boucle, ticks_par_case, temps;
    LigneCommande *premiere = c->lignes.tete->donnee;
    for (Noeud *n = c->lignes.tete; n != NULL; n = n->suivant) {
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

static Robot *choisir_robot(const Entrepot *e, const Commande *c)
{
    Robot *meilleur = NULL;
    int cout_meilleur = 0, d, cout;
    for (Noeud *n = e->robots.tete; n != NULL; n = n->suivant) {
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

void commandes_affecter(Entrepot *e)
{
    NoeudTrie *n = e->express_en_attente.tete, *suivant;
    Commande *c;
    Robot *r;
    int nb;
    while (n != NULL && il_reste_un_robot_libre(e)) {
        suivant = n->suivant;
        c = n->donnee;
        r = choisir_robot(e, c);
        if (r != NULL) {
            liste_triee_retirer(&e->express_en_attente, c);
            lancer(e, c, r);
        }
        n = suivant;
    }
    nb = file_taille(&e->standard_en_attente);
    for (int i = 0; i < nb; i++) {
        c = file_defiler(&e->standard_en_attente);
        r = il_reste_un_robot_libre(e) ? choisir_robot(e, c) : NULL;
        if (r != NULL) {
            lancer(e, c, r);
        } else {
            file_enfiler(&e->standard_en_attente, c);
        }
    }
}

int commandes_reste_a_planifier(const Commande *c)
{
    for (Noeud *n = c->lignes.tete; n != NULL; n = n->suivant) {
        LigneCommande *l = n->donnee;
        if (l->quantite_planifiee < l->quantite) {
            return 1;
        }
    }
    return 0;
}

static int rang_de_passage(const Entrepot *e, const Robot *r, Position s)
{
    Position haut_allee;
    int d;
    if (r->position.x == s.x && r->position.y >= 1 && r->position.y <= s.y) {
        return s.y;
    }
    haut_allee.x = s.x;
    haut_allee.y = 1;
    d = trajet_longueur(e, r->position, haut_allee);
    return (d + 1) * e->hauteur + s.y;
}

static void ajouter_arret(Robot *r, LigneCommande *l, int nb, int rang)
{
    Arret *a = allouer(sizeof(Arret));
    a->produit = l->produit;
    a->quantite = nb;
    a->ligne = l;
    l->quantite_planifiee += nb;
    liste_triee_inserer(&r->arrets, rang, a);
}

static int unites_possibles(double poids, double place, int reste)
{
    int nb = (int)((place + 1e-9) / poids);
    if (nb > reste) {
        nb = reste;
    }
    return nb;
}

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

void commandes_planifier_tournee(Entrepot *e, Robot *r)
{
    double capacite = commandes_charge_max(r->type) - r->charge;
    double poids = planifier_non_fragiles(e, r, capacite);
    planifier_un_fragile(e, r, capacite - poids);
}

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

static int commande_complete(const Commande *c)
{
    for (Noeud *n = c->lignes.tete; n != NULL; n = n->suivant) {
        LigneCommande *l = n->donnee;
        if (l->quantite_deposee < l->quantite) {
            return 0;
        }
    }
    return 1;
}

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

void commandes_deposer(Entrepot *e, Robot *r, Produit *p)
{
    Commande *c = r->commande;
    for (Noeud *n = c->lignes.tete; n != NULL; n = n->suivant) {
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

Commande *commandes_chercher(const Entrepot *e, const char *id)
{
    for (Noeud *n = e->commandes.tete; n != NULL; n = n->suivant) {
        Commande *c = n->donnee;
        if (strcmp(c->id, id) == 0) {
            return c;
        }
    }
    return NULL;
}

const char *commandes_nom_etat(ETAT_COMMANDE etat)
{
    const char *noms[] = {"A_VENIR", "EN_ATTENTE", "EN_PREPARATION", "TERMINEE", "EN_RETARD", "REFUSEE"};
    return noms[etat];
}
