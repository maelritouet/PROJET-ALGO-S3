#include <stdio.h>
#include <time.h>
#include "interaction.h"
#include "affichage.h"
#include "simulation.h"
#include "commandes.h"
#include "config.h"

/*
 * INTERACTION
 *
 * Avant chaque tick, main appelle interaction_avant_tick.
 * Le programme est en PAUSE : il affiche la carte, puis une invite "> ",
 * et attend que l'utilisateur tape une commande puis Entrée (lue avec fgets).
 *
 *   Entrée     : faire un tick
 *   c          : mode continu, enchaîner TICKS_CONTINU ticks (50)
 *   v <ms>     : changer la vitesse du mode continu
 *   r <id>     : détail d'un robot
 *   o <id>     : détail d'une commande
 *   b / a      : reculer / avancer dans l'historique
 *   q          : quitter
 *
 * Avec la bibliothèque standard, on ne peut pas lire une touche sans Entrée :
 * le mode continu s'arrête donc tout seul au bout de 50 ticks.
 */

/*
 * Attend "ms" millisecondes.
 * clock() donne le temps écoulé en "tops d'horloge" ;
 * CLOCKS_PER_SEC = nombre de tops par seconde.
 * On boucle jusqu'à ce que le temps voulu soit passé.
 */
static void attendre_ms(int ms)
{
    clock_t debut = clock();

    while ((clock() - debut) * 1000 / CLOCKS_PER_SEC < ms) {
        /* on attend */
    }
}

/*
 * Affiche le présent : la photo la plus récente (queue de l'historique).
 */
void interaction_afficher_direct(const Entrepot *e)
{
    affichage_ecran(e, e->historique.queue->donnee, 0);
}

/*
 * Affiche l'aide des commandes et l'invite "> ".
 */
static void afficher_invite(const Entrepot *e)
{
    printf("\n[Entree] tick suivant | c continuer %d ticks | v <ms> vitesse (%d ms) | r <id> robot\n",
           TICKS_CONTINU, e->delai_ms);
    printf("o <id> commande | b reculer / a avancer dans l'historique | e bouchons | q quitter\n> ");
    fflush(stdout);   /* force l'affichage de "> " tout de suite */
}

/*
 * Commande "b" : recule d'un tick dans l'historique.
 * e->curseur_historique pointe sur la photo affichée :
 *   NULL = on regarde le présent.
 */
static void reculer(Entrepot *e)
{
    /* Si on est au présent, on part de la photo la plus récente. */
    if (e->curseur_historique == NULL) {
        e->curseur_historique = e->historique.queue;
    }
    /* On recule d'une photo, sauf si on est déjà sur la plus ancienne. */
    if (e->curseur_historique->precedent != NULL) {
        e->curseur_historique = e->curseur_historique->precedent;
    }
    affichage_ecran(e, e->curseur_historique->donnee, 1);
}

/*
 * Commande "a" : avance d'un tick dans l'historique.
 * Quand on retombe sur le présent, on revient à l'affichage normal.
 */
static void avancer(Entrepot *e)
{
    /* Déjà au présent : rien à avancer. */
    if (e->curseur_historique == NULL) {
        interaction_afficher_direct(e);
        return;
    }

    e->curseur_historique = e->curseur_historique->suivant;

    if (e->curseur_historique == NULL || e->curseur_historique == e->historique.queue) {
        /* On est revenu au présent (ou il n'y a qu'une seule photo). */
        e->curseur_historique = NULL;
        interaction_afficher_direct(e);
    } else {
        affichage_ecran(e, e->curseur_historique->donnee, 1);
    }
}

/*
 * Appelée par main avant chaque tick (seulement si AFFICHAGE vaut 1).
 * Renvoie 1 pour faire le tick, 0 pour arrêter la simulation.
 */
int interaction_avant_tick(Entrepot *e)
{
    char ligne[100];
    char lettre;
    char argument[32];
    int valeur;
    Robot *r;
    Commande *c;

    /* On affiche toujours le présent avant un tick. */
    e->curseur_historique = NULL;
    interaction_afficher_direct(e);

    /* Mode continu : il reste des ticks à enchaîner, on attend et on continue. */
    if (e->ticks_a_enchainer > 0) {
        e->ticks_a_enchainer--;
        attendre_ms(e->delai_ms);
        return 1;
    }

    /* Mode pause : on lit des commandes jusqu'à un tick ou "q". */
    while (1) {
        afficher_invite(e);

        if (fgets(ligne, sizeof(ligne), stdin) == NULL) {
            /* Plus rien à lire (fin de l'entrée) : on arrête. */
            e->stats.quitte = 1;
            return 0;
        }

        /* On découpe la ligne : une lettre, puis éventuellement un mot.
           L'espace devant %c saute les espaces du début.
           Ex : "r R1\n" -> lettre = 'r', argument = "R1"
                "\n"     -> rien de lu, lettre reste '\n' (Entrée seule) */
        lettre = '\n';
        argument[0] = '\0';
        sscanf(ligne, " %c %31s", &lettre, argument);

        switch (lettre) {
        case '\n':                       /* Entrée seule : un tick */
            return 1;

        case 'c':                        /* continuer */
            /* Ce tick-ci + (TICKS_CONTINU - 1) suivants = TICKS_CONTINU ticks. */
            e->ticks_a_enchainer = TICKS_CONTINU - 1;
            return 1;

        case 'v':                        /* vitesse */
            if (sscanf(argument, "%d", &valeur) == 1 && valeur >= 0) {
                e->delai_ms = valeur;
            }
            printf("Vitesse : %d ms entre deux ticks en mode continu\n", e->delai_ms);
            break;

        case 'r':                        /* détail d'un robot */
            r = simulation_chercher_robot(e, argument);
            if (r != NULL) {
                affichage_robot(r);
            } else {
                printf("Robot '%s' inconnu\n", argument);
            }
            break;

        case 'o':                        /* détail d'une commande */
            c = commandes_chercher(e, argument);
            if (c != NULL) {
                affichage_commande(c);
            } else {
                printf("Commande '%s' inconnue\n", argument);
            }
            break;

        case 'b':                        /* reculer dans l'historique */
            reculer(e);
            break;

        case 'a':                        /* avancer dans l'historique */
            avancer(e);
            break;

        case 'e':                        /* carte des bouchons (niveau 3) */
            e->afficher_bouchons = !e->afficher_bouchons;
            interaction_afficher_direct(e);
            break;

        case 'q':                        /* quitter */
            e->stats.quitte = 1;
            return 0;

        default:
            printf("Commande inconnue '%c'\n", lettre);
            break;
        }
        /* Pour v, r, o, b, a : on reste en pause et on redemande. */
    }
}
