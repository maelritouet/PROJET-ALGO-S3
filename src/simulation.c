#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "simulation.h"
#include "carte.h"
#include "trajet.h"
#include "station.h"
#include "batterie.h"
#include "commandes.h"
#include "verificateur.h"
#include "historique.h"
#include "stats.h"
#include "config.h"

Robot *simulation_robot_en(const Entrepot *e, Position p)
{
    for (Noeud *n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (carte_meme_position(r->position, p)) {
            return r;
        }
    }
    return NULL;
}

Robot *simulation_chercher_robot(const Entrepot *e, const char *id)
{
    for (Noeud *n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (strcmp(r->id, id) == 0) {
            return r;
        }
    }
    return NULL;
}

static Station *robot_station(const Entrepot *e, const Robot *r)
{
    if (!carte_est_station(e, r->position.x, r->position.y)) {
        return NULL;
    }
    return station_trouver(e, r->position);
}

static void memoriser_positions(const Entrepot *e, Position *positions)
{
    int i = 0;
    for (Noeud *n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        positions[i] = r->position;
        i++;
    }
}

static void robot_viser(Robot *r, OBJECTIF objectif, Station *station)
{
    if (r->station_visee != NULL && r->station_visee != station) {
        station_quitter_file(r->station_visee, r);
    }
    r->objectif = objectif;
    r->station_visee = station;
    liste_vider(&r->trajet, 1);
}

static void robot_aller_charger(const Entrepot *e, Robot *r)
{
    Station *s = station_choisir_charge(e, r, 1);
    if (s == NULL || trajet_longueur(e, r->position, s->position) * batterie_consommation(r->type) > r->batterie) {
        s = station_choisir_charge(e, r, 0);
    }
    robot_viser(r, OBJECTIF_CHARGE, s);
}

static void robot_decider_libre(Entrepot *e, Robot *r)
{
    Station *libre;
    if (r->batterie < SEUIL_RECHARGE_LIBRE * 10) {
        robot_aller_charger(e, r);
        return;
    }
    libre = station_choisir_charge(e, r, 1);
    if (libre != NULL) {
        robot_viser(r, OBJECTIF_CHARGE, libre);
        return;
    }
    robot_viser(r, OBJECTIF_CIRCULER, NULL);
}

static void robot_decider(Entrepot *e, Robot *r)
{
    Commande *c = r->commande;
    if (c != NULL) {
        if (!liste_triee_est_vide(&r->arrets)) {
            robot_viser(r, OBJECTIF_PRISE, NULL);
            return;
        }
        if (!pile_est_vide(&r->bac)) {
            robot_viser(r, OBJECTIF_DEPOT, c->station);
            return;
        }
        if (commandes_reste_a_planifier(c)) {
            commandes_planifier_tournee(e, r);
            while (liste_triee_taille(&r->arrets) > 1
                   && batterie_besoin_tournee(e, r) > BATTERIE_PLEINE) {
                commandes_annuler_dernier_arret(r);
            }
            if (r->batterie < BATTERIE_PLEINE && r->batterie < batterie_besoin_tournee(e, r)) {
                robot_aller_charger(e, r);
            } else {
                robot_viser(r, OBJECTIF_PRISE, NULL);
            }
            return;
        }
        r->commande = NULL;
    }
    robot_decider_libre(e, r);
}

static void robot_prendre(Robot *r)
{
    Arret *a = liste_triee_premier(&r->arrets);
    pile_empiler(&r->bac, a->produit);
    r->charge += a->produit->poids;
    a->produit->stock--;
    a->produit->stock_reserve--;
    a->quantite--;
    if (a->quantite == 0) {
        free(liste_triee_retirer_tete(&r->arrets));
        liste_vider(&r->trajet, 1);
        if (liste_triee_est_vide(&r->arrets)) {
            robot_viser(r, OBJECTIF_DEPOT, r->commande->station);
        }
    }
}

static void robot_deposer(Entrepot *e, Robot *r)
{
    Produit *p = pile_depiler(&r->bac);
    r->charge -= p->poids;
    if (pile_est_vide(&r->bac)) {
        r->charge = 0.0;
    }
    commandes_deposer(e, r, p);
    if (pile_est_vide(&r->bac)) {
        robot_decider(e, r);
    }
}

static void robot_tomber_en_panne(Entrepot *e, Robot *r)
{
    char texte[160];
    r->etat = EN_PANNE;
    r->veut_bouger = 0;
    if (r->station_visee != NULL) {
        station_quitter_file(r->station_visee, r);
    }
    snprintf(texte, sizeof(texte), "tick %d : %s tombe en panne en (%d,%d)",
             e->tick, r->id, r->position.x, r->position.y);
    stats_evenement(e, texte);
}

static void robot_vouloir_aller(const Entrepot *e, Robot *r, Position cible)
{
    if (r->type == ROBOT_LOURD && e->tick - r->dernier_tick_mouvement < 2) {
        return;
    }
    r->veut_bouger = 1;
    r->cible = cible;
}

static void robot_suivre_trajet(const Entrepot *e, Robot *r, Position destination)
{
    Position *prochaine;
    if (liste_est_vide(&r->trajet)) {
        trajet_calculer(e, r->position, destination, &r->trajet);
    }
    if (liste_est_vide(&r->trajet)) {
        robot_vouloir_aller(e, r, carte_case_suivante(e, r->position));
        return;
    }
    prochaine = liste_premier(&r->trajet);
    robot_vouloir_aller(e, r, *prochaine);
}

static void robot_aller_vers_station(const Entrepot *e, Robot *r, Station *s)
{
    Station *au_passage;
    Position *prochaine;
    if (r->objectif == OBJECTIF_CHARGE) {
        au_passage = station_charge_libre_a_acces(e, r->position);
        if (au_passage != NULL && au_passage != s) {
            robot_viser(r, OBJECTIF_CHARGE, au_passage);
            s = au_passage;
        }
    }
    if (carte_meme_position(r->position, s->acces)) {
        station_rejoindre_file(s, r);
        if (station_est_son_tour(s, r)) {
            robot_vouloir_aller(e, r, s->position);
        } else {
            station_quitter_file(s, r);
            liste_vider(&r->trajet, 1);
            robot_vouloir_aller(e, r, carte_case_suivante(e, r->position));
        }
        return;
    }
    if (liste_est_vide(&r->trajet)) {
        trajet_calculer(e, r->position, s->position, &r->trajet);
    }
    prochaine = liste_premier(&r->trajet);
    if (prochaine != NULL && carte_meme_position(*prochaine, s->acces)) {
        station_rejoindre_file(s, r);
        if (file_premier(&s->file) == r && s->present != NULL) {
            return;
        }
    }
    robot_suivre_trajet(e, r, s->position);
}

static void robot_circuler(const Entrepot *e, Robot *r)
{
    Station *libre = station_charge_libre_a_acces(e, r->position);
    if (libre != NULL) {
        robot_viser(r, OBJECTIF_CHARGE, libre);
        robot_vouloir_aller(e, r, libre->position);
        return;
    }
    if (r->batterie < SEUIL_RECHARGE_LIBRE * 10) {
        robot_aller_charger(e, r);
        if (r->station_visee != NULL) {
            robot_aller_vers_station(e, r, r->station_visee);
            return;
        }
    }
    robot_vouloir_aller(e, r, carte_case_suivante(e, r->position));
}

static void robot_calculer_intention(const Entrepot *e, Robot *r)
{
    Arret *a;
    if (r->objectif == OBJECTIF_PRISE) {
        a = liste_triee_premier(&r->arrets);
        robot_suivre_trajet(e, r, a->produit->prelevement);
    } else if ((r->objectif == OBJECTIF_DEPOT || r->objectif == OBJECTIF_CHARGE)
               && r->station_visee != NULL) {
        robot_aller_vers_station(e, r, r->station_visee);
    } else {
        robot_circuler(e, r);
    }
}

static int robot_agir_en_station(Entrepot *e, Robot *r, Station *s)
{
    if (s->type == STATION_PREPARATION && r->objectif == OBJECTIF_DEPOT && !pile_est_vide(&r->bac)) {
        robot_deposer(e, r);
        return 1;
    }
    if (s->type == STATION_CHARGE && r->objectif == OBJECTIF_CHARGE) {
        if (r->batterie < BATTERIE_PLEINE) {
            batterie_recharger(r);
            return 1;
        }
        if (r->commande != NULL) {
            robot_decider(e, r);
        } else if (station_charge_demandee(e)) {
            robot_viser(r, OBJECTIF_CIRCULER, NULL);
        } else {
            return 0;
        }
    }
    robot_vouloir_aller(e, r, s->acces);
    return 0;
}

static int robot_agir(Entrepot *e, Robot *r)
{
    Station *ici;
    Arret *a;
    r->veut_bouger = 0;
    if (r->etat == EN_PANNE) {
        return 0;
    }
    if (r->doit_decider) {
        r->doit_decider = 0;
        robot_decider(e, r);
    }
    ici = robot_station(e, r);
    if (ici != NULL) {
        return robot_agir_en_station(e, r, ici);
    }
    if (r->batterie <= 0) {
        robot_tomber_en_panne(e, r);
        return 0;
    }
    if (r->objectif == OBJECTIF_PRISE) {
        a = liste_triee_premier(&r->arrets);
        if (carte_meme_position(r->position, a->produit->prelevement)) {
            robot_prendre(r);
            return 1;
        }
    }
    robot_calculer_intention(e, r);
    if (r->veut_bouger && r->objectif != OBJECTIF_CHARGE && batterie_en_danger(e, r, r->cible)) {
        r->veut_bouger = 0;
        robot_aller_charger(e, r);
        robot_calculer_intention(e, r);
    }
    return 0;
}

static int priorite_origine(const Entrepot *e, const Robot *r)
{
    if (carte_est_station(e, r->position.x, r->position.y)) {
        return 2;
    }
    if (carte_est_couloir(e, r->position.x, r->position.y)) {
        return 0;
    }
    return 1;
}

static int passe_avant(const Entrepot *e, const Robot *a, const Robot *b)
{
    int pa = priorite_origine(e, a);
    int pb = priorite_origine(e, b);
    if (pa != pb) {
        return pa < pb;
    }
    return strcmp(a->id, b->id) < 0;
}

static void robot_attendre(Entrepot *e, Robot *r)
{
    r->veut_bouger = 0;
    e->attentes[r->position.y][r->position.x]++;
}

static void resoudre_conflits(Entrepot *e)
{
    for (Noeud *n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (r->veut_bouger && simulation_robot_en(e, r->cible) != NULL) {
            robot_attendre(e, r);
        }
    }
    for (Noeud *n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *a = n->donnee;
        for (Noeud *m = e->robots.tete; a->veut_bouger && m != NULL; m = m->suivant) {
            Robot *b = m->donnee;
            if (b != a && b->veut_bouger && carte_meme_position(a->cible, b->cible)
                && passe_avant(e, b, a)) {
                robot_attendre(e, a);
            }
        }
    }
}

static void deplacer_robot(Entrepot *e, Robot *r)
{
    Station *depart = robot_station(e, r);
    Station *arrivee;
    Position *tete = liste_premier(&r->trajet);
    if (depart != NULL) {
        station_sortir(depart, r);
    }
    r->position = r->cible;
    if (tete != NULL && carte_meme_position(*tete, r->cible)) {
        free(liste_retirer_tete(&r->trajet));
    }
    arrivee = robot_station(e, r);
    if (arrivee != NULL) {
        station_entrer(arrivee, r);
    }
    batterie_consommer(r);
    r->distance_totale++;
    r->dernier_tick_mouvement = e->tick;
    if (r->batterie <= 0 && (arrivee == NULL || arrivee->type != STATION_CHARGE)) {
        robot_tomber_en_panne(e, r);
    }
}

static int deplacer_robots(Entrepot *e)
{
    int a_bouge = 0;
    for (Noeud *n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (r->veut_bouger) {
            deplacer_robot(e, r);
            r->veut_bouger = 0;
            a_bouge = 1;
        }
    }
    return a_bouge;
}

static void mettre_a_jour_etat(const Entrepot *e, Robot *r)
{
    Station *ici;
    if (r->etat == EN_PANNE) {
        return;
    }
    ici = robot_station(e, r);
    if (ici != NULL && ici->type == STATION_CHARGE) {
        r->etat = EN_CHARGE;
    } else if (r->station_visee != NULL && file_contient(&r->station_visee->file, r)) {
        r->etat = EN_ATTENTE;
    } else if (r->commande != NULL) {
        r->etat = EN_MISSION;
    } else {
        r->etat = LIBRE;
    }
}

static int mission_en_cours(const Entrepot *e)
{
    for (Noeud *n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (r->commande != NULL && r->etat != EN_PANNE) {
            return 1;
        }
    }
    return 0;
}

static void detecter_blocage(Entrepot *e, int activite)
{
    if (activite || !mission_en_cours(e)) {
        e->stats.ticks_inactifs = 0;
        return;
    }
    e->stats.ticks_inactifs++;
    if (e->stats.ticks_inactifs >= TICKS_BLOCAGE) {
        e->stats.bloque = 1;
        stats_evenement(e, "BLOCAGE detecte : aucun robot n'agit");
    }
}

int simulation_terminee(const Entrepot *e)
{
    int robots_actifs = 0;
    if (e->stats.quitte || e->stats.bloque || e->tick >= TICKS_MAX) {
        return 1;
    }
    for (Noeud *n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (r->etat != EN_PANNE) {
            robots_actifs++;
        }
    }
    if (robots_actifs == 0) {
        return 1;
    }
    if (!liste_triee_est_vide(&e->commandes_a_venir) || !liste_triee_est_vide(&e->express_en_attente)
        || !file_est_vide(&e->standard_en_attente)) {
        return 0;
    }
    for (Noeud *n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (r->commande != NULL && r->etat != EN_PANNE) {
            return 0;
        }
    }
    return 1;
}

void simulation_initialiser(Entrepot *e)
{
    e->positions_avant = allouer(e->nb_robots * sizeof(Position));
    e->positions_apres = allouer(e->nb_robots * sizeof(Position));
    batterie_preparer(e);
    e->journal = fopen(FICHIER_JOURNAL, "w");
    for (Noeud *n = e->robots.tete; n != NULL; n = n->suivant) {
        robot_decider(e, n->donnee);
        mettre_a_jour_etat(e, n->donnee);
    }
    historique_enregistrer(e);
}

void simulation_tick(Entrepot *e)
{
    int activite = 0;
    commandes_gerer_arrivees(e);
    commandes_affecter(e);
    memoriser_positions(e, e->positions_avant);
    for (Noeud *n = e->robots.tete; n != NULL; n = n->suivant) {
        if (robot_agir(e, n->donnee)) {
            activite = 1;
        }
    }
    resoudre_conflits(e);
    if (deplacer_robots(e)) {
        activite = 1;
    }
    for (Noeud *n = e->robots.tete; n != NULL; n = n->suivant) {
        mettre_a_jour_etat(e, n->donnee);
    }
    memoriser_positions(e, e->positions_apres);
    e->stats.erreurs += verificateur_controler(e->carte, e->largeur, e->hauteur, e->positions_avant,
                                               e->positions_apres, e->nb_robots, e->journal, e->tick);
    e->tick++;
    historique_enregistrer(e);
    detecter_blocage(e, activite);
}

static void robot_liberer(Robot *r)
{
    pile_vider(&r->bac, 0);
    liste_triee_vider(&r->arrets, 1);
    liste_vider(&r->trajet, 1);
    free(r);
}

void simulation_liberer(Entrepot *e)
{
    Commande *c;
    while (!liste_est_vide(&e->robots)) {
        robot_liberer(liste_retirer_tete(&e->robots));
    }
    while (!liste_est_vide(&e->commandes)) {
        c = liste_retirer_tete(&e->commandes);
        liste_vider(&c->lignes, 1);
        free(c);
    }
    liste_triee_vider(&e->commandes_a_venir, 0);
    liste_triee_vider(&e->express_en_attente, 0);
    file_vider(&e->standard_en_attente, 0);
    liste_vider(&e->commandes_terminees, 0);
    liste_vider(&e->produits, 1);
    station_liberer_toutes(e);
    historique_vider(e);
    batterie_liberer(e);
    carte_liberer(e);
    free(e->positions_avant);
    free(e->positions_apres);
    e->positions_avant = NULL;
    e->positions_apres = NULL;
    if (e->journal != NULL) {
        fclose(e->journal);
        e->journal = NULL;
    }
}
