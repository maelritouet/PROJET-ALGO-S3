#include <stdio.h>
#include <string.h>
#include <time.h>
#include "interaction.h"
#include "affichage.h"
#include "simulation.h"
#include "commandes.h"
#include "config.h"

/*
 * Fonctionnement (bibliothèque standard seulement, donc pas de lecture
 * de touche "sans Entrée") :
 *   - en pas à pas, une invite est affichée sous la carte et l'on tape une
 *     commande suivie de Entrée ;
 *   - "c" lance le mode continu : TICKS_CONTINU ticks sont enchaînés, avec
 *     une pause de delai_ms entre deux, puis l'invite revient (pause).
 */

/* Valeurs renvoyées par traiter_saisie. */
#define RESTER_A_L_INVITE 0
#define FAIRE_UN_TICK 1
#define QUITTER 2

/*
 * Attend "ms" millisecondes en mesurant le temps avec clock().
 */
static void attendre_ms(int ms)
{
    clock_t debut = clock();

    while ((clock() - debut) * 1000 / CLOCKS_PER_SEC < ms) {
        /* attente active */
    }
}

/*
 * Affiche l'état actuel (la photo la plus récente de l'historique).
 */
void interaction_afficher_direct(const Entrepot *e)
{
    affichage_ecran(e, e->historique.queue->donnee, 0);
}

/*
 * Affiche la liste des commandes disponibles et l'invite.
 */
static void afficher_invite(const Entrepot *e)
{
    printf("\n[Entree] tick suivant | c continuer %d ticks | v <ms> vitesse (%d ms) | r <id> robot\n"
           "o <id> commande | b reculer / a avancer dans l'historique | q quitter\n> ",
           TICKS_CONTINU, e->delai_ms);
    fflush(stdout);
}

/*
 * Recule d'un tick dans l'historique et l'affiche.
 */
static void reculer(Entrepot *e)
{
    if (e->curseur_historique == NULL) {
        e->curseur_historique = e->historique.queue;     /* on part du présent */
    }
    if (e->curseur_historique->precedent != NULL) {
        e->curseur_historique = e->curseur_historique->precedent;
    }
    affichage_ecran(e, e->curseur_historique->donnee, 1);
}

/*
 * Avance d'un tick dans l'historique ; arrivé au présent, revient à
 * l'affichage normal.
 */
static void avancer(Entrepot *e)
{
    if (e->curseur_historique != NULL) {
        e->curseur_historique = e->curseur_historique->suivant;
        if (e->curseur_historique == e->historique.queue) {
            e->curseur_historique = NULL;
        }
    }
    if (e->curseur_historique == NULL) {
        interaction_afficher_direct(e);
    } else {
        affichage_ecran(e, e->curseur_historique->donnee, 1);
    }
}

/*
 * Affiche le détail du robot ou de la commande demandé(e).
 * lettre : 'r' ou 'o' ; id : identifiant tapé.
 */
static void afficher_detail(const Entrepot *e, char lettre, const char *id)
{
    Robot *r;
    Commande *c;

    if (lettre == 'r') {
        r = simulation_chercher_robot(e, id);
        if (r != NULL) {
            affichage_robot(r);
        } else {
            printf("Robot '%s' inconnu\n", id);
        }
    } else {
        c = commandes_chercher(e, id);
        if (c != NULL) {
            affichage_commande(c);
        } else {
            printf("Commande '%s' inconnue\n", id);
        }
    }
}

/*
 * Exécute une ligne tapée par l'utilisateur.
 * Renvoie RESTER_A_L_INVITE, FAIRE_UN_TICK ou QUITTER.
 */
static int traiter_saisie(Entrepot *e, const char *ligne)
{
    char lettre = ' ';
    char argument[32] = "";
    int valeur;

    sscanf(ligne, " %c %31s", &lettre, argument);
    switch (lettre) {
    case ' ':
        return FAIRE_UN_TICK;                 /* Entrée seule */
    case 'c':
        e->ticks_a_enchainer = TICKS_CONTINU - 1;
        return FAIRE_UN_TICK;
    case 'v':
        if (sscanf(argument, "%d", &valeur) == 1 && valeur >= 0) {
            e->delai_ms = valeur;
        }
        printf("Vitesse : %d ms entre deux ticks en mode continu\n", e->delai_ms);
        return RESTER_A_L_INVITE;
    case 'r':
    case 'o':
        afficher_detail(e, lettre, argument);
        return RESTER_A_L_INVITE;
    case 'b':
        reculer(e);
        return RESTER_A_L_INVITE;
    case 'a':
        avancer(e);
        return RESTER_A_L_INVITE;
    case 'q':
        return QUITTER;
    default:
        printf("Commande inconnue '%c'\n", lettre);
        return RESTER_A_L_INVITE;
    }
}

/*
 * À appeler avant chaque tick en mode affichage.
 * En mode continu : affiche, attend, et laisse passer le tick.
 * Sinon : affiche puis lit des commandes jusqu'à ce que l'utilisateur
 * demande un tick ou quitte.
 * Renvoie 1 pour faire le tick, 0 pour arrêter la simulation.
 */
int interaction_avant_tick(Entrepot *e)
{
    char ligne[100];
    int resultat;

    e->curseur_historique = NULL;
    interaction_afficher_direct(e);
    if (e->ticks_a_enchainer > 0) {
        e->ticks_a_enchainer--;
        attendre_ms(e->delai_ms);
        return 1;
    }
    while (1) {
        afficher_invite(e);
        if (fgets(ligne, sizeof(ligne), stdin) == NULL) {
            e->stats.quitte = 1;              /* fin de l'entrée standard */
            return 0;
        }
        resultat = traiter_saisie(e, ligne);
        if (resultat == FAIRE_UN_TICK) {
            return 1;
        }
        if (resultat == QUITTER) {
            e->stats.quitte = 1;
            return 0;
        }
    }
}
