#include <stdio.h>
#include <string.h>
#include "stats.h"

/* Points du score (annexe du sujet). */
#define POINTS_A_L_HEURE 10
#define POINTS_EN_RETARD 3
#define PENALITE_ERREUR 50
#define PENALITE_PANNE 20

/*
 * Compte les commandes selon leur état et calcule le temps moyen de
 * préparation (du tick d'arrivée au dernier dépôt).
 */
static void stats_compter_commandes(const Entrepot *e, Bilan *b)
{
    long somme_temps = 0;
    Noeud *n;

    for (n = e->commandes.tete; n != NULL; n = n->suivant) {
        Commande *c = n->donnee;
        if (c->etat == COMMANDE_TERMINEE || c->etat == COMMANDE_EN_RETARD) {
            b->terminees++;
            somme_temps += c->tick_fin - c->tick_arrivee;
            if (c->etat == COMMANDE_EN_RETARD) {
                b->en_retard++;
            }
        } else if (c->etat == COMMANDE_REFUSEE) {
            b->refusees++;
        } else {
            b->en_cours++;
        }
    }
    if (b->terminees > 0) {
        b->temps_moyen = (double)somme_temps / b->terminees;
    }
}

/*
 * Remplit le bilan : commandes, pannes, distance, score.
 */
void stats_calculer(const Entrepot *e, Bilan *b)
{
    Noeud *n;

    b->terminees = 0;
    b->en_retard = 0;
    b->refusees = 0;
    b->en_cours = 0;
    b->pannes = 0;
    b->distance_totale = 0;
    b->temps_moyen = 0.0;
    stats_compter_commandes(e, b);

    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        b->distance_totale += r->distance_totale;
        if (r->etat == EN_PANNE) {
            b->pannes++;
        }
    }
    b->score = POINTS_A_L_HEURE * (b->terminees - b->en_retard)
             + POINTS_EN_RETARD * b->en_retard
             - PENALITE_ERREUR * e->stats.erreurs
             - PENALITE_PANNE * b->pannes;
}

/*
 * Affiche la liste des robots qui ont une mission (utile en cas de blocage).
 */
static void stats_afficher_robots_en_mission(const Entrepot *e)
{
    Noeud *n;

    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (r->commande != NULL) {
            printf("  %s en (%d,%d), etat %s, commande %s\n", r->id, r->position.x,
                   r->position.y, stats_nom_etat_robot(r->etat), r->commande->id);
        }
    }
}

/*
 * Cherche la case où les robots ont le plus attendu (carte des bouchons,
 * niveau 3). Si "ou" n'est pas NULL, il reçoit sa position.
 * Renvoie le nombre d'attentes sur cette case (0 s'il n'y a eu aucun bouchon).
 */
int stats_case_plus_embouteillee(const Entrepot *e, Position *ou)
{
    int x, y, max = 0;

    for (y = 0; y < e->hauteur; y++) {
        for (x = 0; x < e->largeur; x++) {
            if (e->attentes[y][x] > max) {
                max = e->attentes[y][x];
                if (ou != NULL) {
                    ou->x = x;
                    ou->y = y;
                }
            }
        }
    }
    return max;
}

/*
 * Affiche le rapport de fin. La dernière ligne est toujours la ligne SCORE
 * au format imposé par le sujet.
 */
void stats_afficher_rapport(const Entrepot *e)
{
    Bilan b;
    Position bouchon;
    int max;

    stats_calculer(e, &b);
    printf("\n===== Rapport de simulation =====\n");
    if (e->stats.bloque) {
        printf("BLOCAGE : aucun robot n'a agi pendant %d ticks (tick %d). Robots concernes :\n",
               e->stats.ticks_inactifs, e->tick);
        stats_afficher_robots_en_mission(e);
    }
    printf("Ticks simules           : %d\n", e->tick);
    printf("Commandes               : %d au total\n", liste_taille(&e->commandes));
    printf("  terminees             : %d (dont %d en retard)\n", b.terminees, b.en_retard);
    printf("  refusees              : %d\n", b.refusees);
    printf("  non terminees         : %d\n", b.en_cours);
    printf("Temps moyen preparation : %.1f ticks (arrivee -> dernier depot)\n", b.temps_moyen);
    printf("Distance totale         : %ld cases\n", b.distance_totale);
    printf("Erreurs du verificateur : %d\n", e->stats.erreurs);
    printf("Robots en panne         : %d\n", b.pannes);
    max = stats_case_plus_embouteillee(e, &bouchon);
    if (max > 0) {
        printf("Plus gros bouchon       : case (%d,%d), %d ticks d'attente\n", bouchon.x, bouchon.y, max);
    }
    printf("SCORE;%d;terminees=%d;en_retard=%d;refusees=%d;erreurs=%d;pannes=%d;ticks=%d\n",
           b.score, b.terminees, b.en_retard, b.refusees, e->stats.erreurs, b.pannes, e->tick);
}

/*
 * Mémorise un événement : il devient le dernier message affiché sous la
 * carte et il est écrit dans le fichier journal (s'il est ouvert).
 */
void stats_evenement(Entrepot *e, const char *texte)
{
    strncpy(e->message, texte, sizeof(e->message) - 1);
    e->message[sizeof(e->message) - 1] = '\0';
    if (e->journal != NULL) {
        fprintf(e->journal, "%s\n", texte);
    }
}

/*
 * Renvoie le nom lisible d'un état de robot.
 */
const char *stats_nom_etat_robot(ETAT_ROBOT etat)
{
    const char *noms[] = {"LIBRE", "EN_MISSION", "EN_ATTENTE", "EN_CHARGE", "EN_PANNE"};

    return noms[etat];   /* même ordre que l'énuméré ETAT_ROBOT */
}

/*
 * Renvoie le nom lisible d'un type de robot.
 */
const char *stats_nom_type_robot(TYPE_ROBOT type)
{
    const char *noms[] = {"LEGER", "STANDARD", "LOURD"};

    return noms[type];   /* même ordre que l'énuméré TYPE_ROBOT */
}
