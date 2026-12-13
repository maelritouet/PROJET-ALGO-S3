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

/*
 * Déroulement d'un tick (simulation_tick) :
 *   1. arrivée des nouvelles commandes ;
 *   2. affectation des commandes en attente aux robots libres ;
 *   3. chaque robot, dans l'ordre du fichier, agit sur place (prendre,
 *      déposer, recharger) OU calcule l'intention d'aller sur une case ;
 *   4. résolution des conflits entre intentions ;
 *   5. application des déplacements autorisés ;
 *   6. vérificateur, historique, détection de blocage.
 */

/* ------------------------------------------------------------------ */
/*                           Petits outils                             */
/* ------------------------------------------------------------------ */

/*
 * Renvoie le robot qui occupe la case p, ou NULL si elle est libre.
 */
Robot *simulation_robot_en(const Entrepot *e, Position p)
{
    Noeud *n;

    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (carte_meme_position(r->position, p)) {
            return r;
        }
    }
    return NULL;
}

/*
 * Renvoie le robot d'identifiant "id", ou NULL.
 */
Robot *simulation_chercher_robot(const Entrepot *e, const char *id)
{
    Noeud *n;

    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (strcmp(r->id, id) == 0) {
            return r;
        }
    }
    return NULL;
}

/*
 * Renvoie la station dans laquelle se trouve le robot, ou NULL.
 */
static Station *robot_station(const Entrepot *e, const Robot *r)
{
    if (!carte_est_station(e, r->position.x, r->position.y)) {
        return NULL;
    }
    return station_trouver(e, r->position);
}

/*
 * Mémorise la position de chaque robot dans le tableau "positions"
 * (dans l'ordre de la liste des robots), pour le vérificateur.
 */
static void memoriser_positions(const Entrepot *e, Position *positions)
{
    int i = 0;
    Noeud *n;

    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        positions[i] = r->position;
        i++;
    }
}

/* ------------------------------------------------------------------ */
/*                       Décisions d'un robot                          */
/* ------------------------------------------------------------------ */

/*
 * Change l'objectif du robot. S'il visait une autre station, il quitte
 * sa file d'attente. Son trajet est effacé (il sera recalculé).
 * Remarque : le robot n'entre dans la file d'une station qu'en arrivant
 * devant elle (voir robot_aller_vers_station).
 */
static void robot_viser(Robot *r, OBJECTIF objectif, Station *station)
{
    if (r->station_visee != NULL && r->station_visee != station) {
        station_quitter_file(r->station_visee, r);
    }
    r->objectif = objectif;
    r->station_visee = station;
    liste_vider(&r->trajet, 1);
}

/*
 * Envoie le robot se recharger : de préférence dans la station C libre la
 * plus proche, sinon dans la plus proche qui a de la place dans sa file.
 */
static void robot_aller_charger(const Entrepot *e, Robot *r)
{
    Station *s = station_choisir_charge(e, r, 1);

    if (s == NULL) {
        s = station_choisir_charge(e, r, 0);
    }
    robot_viser(r, OBJECTIF_CHARGE, s);
}

/*
 * Décision d'un robot qui n'a plus de commande :
 *   - batterie faible : il va se recharger ;
 *   - une station C est complètement libre : il va s'y garer ;
 *   - sinon il circule en suivant les flèches.
 */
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

/*
 * Choisit le prochain objectif du robot. Appelée quand il vient de
 * recevoir une commande, de finir de déposer ou de finir de se recharger.
 */
static void robot_decider(Entrepot *e, Robot *r)
{
    Commande *c = r->commande;

    if (c != NULL) {
        if (!liste_triee_est_vide(&r->arrets)) {           /* tournée en cours */
            robot_viser(r, OBJECTIF_PRISE, NULL);
            return;
        }
        if (!pile_est_vide(&r->bac)) {                     /* bac à vider */
            robot_viser(r, OBJECTIF_DEPOT, c->station);
            return;
        }
        if (commandes_reste_a_planifier(c)) {              /* nouvelle tournée */
            commandes_planifier_tournee(e, r);
            /* Tournée trop longue même avec une batterie pleine : on la
               raccourcit (les arrêts retirés iront dans une autre tournée). */
            while (liste_triee_taille(&r->arrets) > 1
                   && batterie_besoin_tournee(e, r) > BATTERIE_PLEINE) {
                commandes_annuler_dernier_arret(r);
            }
            if (r->batterie < BATTERIE_PLEINE && r->batterie < batterie_besoin_tournee(e, r)) {
                robot_aller_charger(e, r);                 /* d'abord recharger */
            } else {
                robot_viser(r, OBJECTIF_PRISE, NULL);
            }
            return;
        }
        r->commande = NULL;                                /* commande finie */
    }
    robot_decider_libre(e, r);
}

/* ------------------------------------------------------------------ */
/*                    Actions sur place (sans bouger)                  */
/* ------------------------------------------------------------------ */

/*
 * Le robot prend une unité du produit de son premier arrêt (1 tick).
 * Quand l'arrêt est terminé, il est retiré de la liste.
 */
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

/*
 * Le robot dépose l'unité du dessus de son bac (1 tick). Quand le bac
 * est vide, il choisit son prochain objectif.
 */
static void robot_deposer(Entrepot *e, Robot *r)
{
    Produit *p = pile_depiler(&r->bac);

    r->charge -= p->poids;
    if (pile_est_vide(&r->bac)) {
        r->charge = 0.0;          /* évite les petits restes d'arrondi */
    }
    commandes_deposer(e, r, p);
    if (pile_est_vide(&r->bac)) {
        robot_decider(e, r);
    }
}

/*
 * Le robot tombe en panne définitivement : il reste sur sa case.
 */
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

/* ------------------------------------------------------------------ */
/*                       Intentions de déplacement                     */
/* ------------------------------------------------------------------ */

/*
 * Enregistre que le robot veut aller en "cible" pendant ce tick.
 * Un robot lourd n'avance qu'une fois tous les 2 ticks.
 */
static void robot_vouloir_aller(const Entrepot *e, Robot *r, Position cible)
{
    if (r->type == ROBOT_LOURD && e->tick - r->dernier_tick_mouvement < 2) {
        return;
    }
    r->veut_bouger = 1;
    r->cible = cible;
}

/*
 * Le robot suit son trajet vers "destination" (calculé par BFS s'il est
 * vide) : il veut aller sur la première case de la liste.
 */
static void robot_suivre_trajet(const Entrepot *e, Robot *r, Position destination)
{
    Position *prochaine;

    if (liste_est_vide(&r->trajet)) {
        trajet_calculer(e, r->position, destination, &r->trajet);
    }
    if (liste_est_vide(&r->trajet)) {       /* sécurité : destination inaccessible */
        robot_vouloir_aller(e, r, carte_case_suivante(e, r->position));
        return;
    }
    prochaine = liste_premier(&r->trajet);
    robot_vouloir_aller(e, r, *prochaine);
}

/*
 * Le robot se dirige vers une station.
 *   - Une case avant la case d'accès, il prend place dans la file (s'il
 *     reste de la place). S'il est le premier de la file mais que la
 *     station est occupée, c'est bien son tour : il attend sur cette case
 *     que la station se libère (le robot présent sort par la case
 *     d'accès, qui reste libre).
 *   - Sur la case d'accès : si c'est son tour (station vide, file vide ou
 *     lui en tête), il entre ; sinon il quitte la file, continue dans le
 *     sens de la flèche et refera un tour.
 * Ainsi, la file ne contient que des robots qui sont devant la station.
 * Un robot qui va se recharger entre au passage dans n'importe quelle
 * station C libre dont il atteint la case d'accès.
 */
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
            /* Pas son tour : il libère sa place dans la file (sinon la
               station resterait vide pendant tout son tour) et repart. */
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
            return;                       /* premier de la file : il attend */
        }
    }
    robot_suivre_trajet(e, r, s->position);
}

/*
 * Robot sans but : il suit les flèches (il ne s'arrête jamais sur le
 * circuit). Il part se recharger si sa batterie passe sous le seuil, et
 * se gare dans une station C libre s'il passe devant.
 */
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

/*
 * Calcule l'intention d'un robot qui est sur une case de circulation.
 */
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

/* ------------------------------------------------------------------ */
/*                       Action d'un robot pour ce tick                */
/* ------------------------------------------------------------------ */

/*
 * Action d'un robot qui se trouve dans une station : déposer (P),
 * recharger (C), rester garé (C), ou sortir vers la case d'accès.
 * Renvoie 1 si le robot a fait une action sur place, 0 sinon.
 */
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
            robot_decider(e, r);          /* rechargé : il reprend sa commande */
        } else if (station_charge_demandee(e)) {
            robot_viser(r, OBJECTIF_CIRCULER, NULL);   /* il laisse sa place */
        } else {
            return 0;                     /* garé, il attend une commande */
        }
    }
    robot_vouloir_aller(e, r, s->acces);  /* il sort de la station */
    return 0;
}

/*
 * Fait agir un robot pour ce tick : action sur place, ou calcul de
 * l'intention de déplacement (appliquée plus tard).
 * Renvoie 1 si le robot a fait une action sur place (prise, dépôt, charge).
 */
static int robot_agir(Entrepot *e, Robot *r)
{
    Station *ici;
    Arret *a;

    r->veut_bouger = 0;
    if (r->etat == EN_PANNE) {
        return 0;
    }
    if (r->doit_decider) {                /* vient de recevoir une commande */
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
    /* Sécurité : si ce déplacement l'empêcherait d'atteindre une station
       de charge, il part se recharger tout de suite. */
    if (r->veut_bouger && r->objectif != OBJECTIF_CHARGE && batterie_en_danger(e, r, r->cible)) {
        r->veut_bouger = 0;
        robot_aller_charger(e, r);
        robot_calculer_intention(e, r);
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/*                    Conflits et déplacements                         */
/* ------------------------------------------------------------------ */

/*
 * Priorité d'un robot selon d'où il vient (plus petit = plus prioritaire) :
 * 0 = il arrive par un couloir, 1 = il sort d'une allée, 2 = il sort
 * d'une station.
 */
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

/*
 * Renvoie 1 si le robot a passe avant le robot b pour une même case :
 * meilleure priorité d'origine, puis plus petit identifiant.
 */
static int passe_avant(const Entrepot *e, const Robot *a, const Robot *b)
{
    int pa = priorite_origine(e, a);
    int pb = priorite_origine(e, b);

    if (pa != pb) {
        return pa < pb;
    }
    return strcmp(a->id, b->id) < 0;
}

/*
 * Le robot voulait avancer mais doit attendre : on compte cette attente
 * sur sa case, pour la carte des bouchons (niveau 3).
 */
static void robot_attendre(Entrepot *e, Robot *r)
{
    r->veut_bouger = 0;
    e->attentes[r->position.y][r->position.x]++;
}

/*
 * Résout les conflits entre intentions :
 *   1. un robot n'entre que dans une case libre AU DÉBUT du tick
 *      (positions pas encore modifiées) ;
 *   2. si plusieurs robots visent la même case, seul le plus prioritaire
 *      passe ; les autres attendent.
 * Le plus prioritaire n'est jamais battu, donc il garde son intention, et
 * tous les autres la perdent en se comparant à lui.
 */
static void resoudre_conflits(Entrepot *e)
{
    Noeud *n, *m;

    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (r->veut_bouger && simulation_robot_en(e, r->cible) != NULL) {
            robot_attendre(e, r);
        }
    }
    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *a = n->donnee;
        for (m = e->robots.tete; a->veut_bouger && m != NULL; m = m->suivant) {
            Robot *b = m->donnee;
            if (b != a && b->veut_bouger && carte_meme_position(a->cible, b->cible)
                && passe_avant(e, b, a)) {
                robot_attendre(e, a);
            }
        }
    }
}

/*
 * Déplace un robot sur sa case cible : sortie / entrée de station,
 * avancée dans le trajet, batterie, distance.
 */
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
        free(liste_retirer_tete(&r->trajet));     /* case atteinte */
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

/*
 * Applique tous les déplacements autorisés.
 * Renvoie 1 si au moins un robot a bougé.
 */
static int deplacer_robots(Entrepot *e)
{
    int a_bouge = 0;
    Noeud *n;

    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (r->veut_bouger) {
            deplacer_robot(e, r);
            r->veut_bouger = 0;
            a_bouge = 1;
        }
    }
    return a_bouge;
}

/*
 * Met à jour le champ "etat" du robot à partir de sa situation.
 */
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

/* ------------------------------------------------------------------ */
/*                        Blocage et fin                               */
/* ------------------------------------------------------------------ */

/*
 * Renvoie 1 si au moins un robot (pas en panne) a une commande en cours.
 */
static int mission_en_cours(const Entrepot *e)
{
    Noeud *n;

    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (r->commande != NULL && r->etat != EN_PANNE) {
            return 1;
        }
    }
    return 0;
}

/*
 * Compte les ticks consécutifs où aucun robot n'a agi (ni bougé, ni pris,
 * ni déposé, ni rechargé) alors que des missions sont en cours.
 * Au-delà de TICKS_BLOCAGE, la simulation est déclarée bloquée.
 */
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

/*
 * La simulation est finie si l'utilisateur a quitté, en cas de blocage,
 * au bout de TICKS_MAX ticks, ou quand plus aucune commande n'est à venir,
 * en attente ou en préparation.
 */
int simulation_terminee(const Entrepot *e)
{
    Noeud *n;

    if (e->stats.quitte || e->stats.bloque || e->tick >= TICKS_MAX) {
        return 1;
    }
    if (!liste_triee_est_vide(&e->commandes_a_venir) || !liste_triee_est_vide(&e->express_en_attente)
        || !file_est_vide(&e->standard_en_attente)) {
        return 0;
    }
    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (r->commande != NULL) {
            return 0;
        }
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/*                    Initialisation, tick, libération                 */
/* ------------------------------------------------------------------ */

/*
 * Prépare la simulation après la lecture : tableaux de positions pour le
 * vérificateur, table des distances de recharge, journal, premier état
 * de l'historique.
 */
void simulation_initialiser(Entrepot *e)
{
    Noeud *n;

    e->positions_avant = allouer(e->nb_robots * sizeof(Position));
    e->positions_apres = allouer(e->nb_robots * sizeof(Position));
    batterie_preparer(e);
    e->journal = fopen(FICHIER_JOURNAL, "w");
    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        robot_decider(e, n->donnee);
        mettre_a_jour_etat(e, n->donnee);
    }
    historique_enregistrer(e);
}

/*
 * Fait avancer la simulation d'un tick (voir le déroulement en haut du
 * fichier).
 */
void simulation_tick(Entrepot *e)
{
    int activite = 0;
    Noeud *n;

    commandes_gerer_arrivees(e);
    commandes_affecter(e);
    memoriser_positions(e, e->positions_avant);

    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        if (robot_agir(e, n->donnee)) {
            activite = 1;
        }
    }
    resoudre_conflits(e);
    if (deplacer_robots(e)) {
        activite = 1;
    }
    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        mettre_a_jour_etat(e, n->donnee);
    }

    memoriser_positions(e, e->positions_apres);
    e->stats.erreurs += verificateur_controler(e->carte, e->largeur, e->hauteur, e->positions_avant,
                                               e->positions_apres, e->nb_robots, e->journal, e->tick);
    e->tick++;
    historique_enregistrer(e);
    detecter_blocage(e, activite);
}

/*
 * Libère un robot et tout ce qu'il contient. Les produits de son bac
 * appartiennent au catalogue : ils ne sont pas libérés ici.
 */
static void robot_liberer(Robot *r)
{
    pile_vider(&r->bac, 0);
    liste_triee_vider(&r->arrets, 1);
    liste_vider(&r->trajet, 1);
    free(r);
}

/*
 * Libère toute la mémoire de l'entrepôt (fonctionne aussi après une
 * lecture interrompue par une erreur).
 */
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
    /* Ces listes ne contiennent que des pointeurs vers des commandes déjà libérées. */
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
