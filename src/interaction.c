#include <stdio.h>
#include <time.h>
#include "interaction.h"
#include "affichage.h"
#include "simulation.h"
#include "commandes.h"
#include "config.h"

static void attendre_ms(int ms)
{
    clock_t debut = clock();
    while ((clock() - debut) * 1000 / CLOCKS_PER_SEC < ms) {
    }
}

void interaction_afficher_direct(const Entrepot *e)
{
    affichage_ecran(e, e->historique.queue->donnee, 0);
}

static void afficher_invite(const Entrepot *e)
{
    printf("\n[Entree] tick suivant | c continuer %d ticks | v <ms> vitesse (%d ms) | r <id> robot\n",
           TICKS_CONTINU, e->delai_ms);
    printf("o <id> commande | b reculer / a avancer dans l'historique | e bouchons | q quitter\n> ");
    fflush(stdout);
}

static void reculer(Entrepot *e)
{
    if (e->curseur_historique == NULL) {
        e->curseur_historique = e->historique.queue;
    }
    if (e->curseur_historique->precedent != NULL) {
        e->curseur_historique = e->curseur_historique->precedent;
    }
    affichage_ecran(e, e->curseur_historique->donnee, 1);
}

static void avancer(Entrepot *e)
{
    if (e->curseur_historique == NULL) {
        interaction_afficher_direct(e);
        return;
    }
    e->curseur_historique = e->curseur_historique->suivant;
    if (e->curseur_historique == NULL || e->curseur_historique == e->historique.queue) {
        e->curseur_historique = NULL;
        interaction_afficher_direct(e);
    } else {
        affichage_ecran(e, e->curseur_historique->donnee, 1);
    }
}

int interaction_avant_tick(Entrepot *e)
{
    char ligne[100];
    char lettre;
    char argument[32];
    int valeur;
    Robot *r;
    Commande *c;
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
            e->stats.quitte = 1;
            return 0;
        }
        lettre = '\n';
        argument[0] = '\0';
        sscanf(ligne, " %c %31s", &lettre, argument);
        switch (lettre) {
        case '\n':
            return 1;
        case 'c':
            e->ticks_a_enchainer = TICKS_CONTINU - 1;
            return 1;
        case 'v':
            if (sscanf(argument, "%d", &valeur) == 1 && valeur >= 0) {
                e->delai_ms = valeur;
            }
            printf("Vitesse : %d ms entre deux ticks en mode continu\n", e->delai_ms);
            break;
        case 'r':
            r = simulation_chercher_robot(e, argument);
            if (r != NULL) {
                affichage_robot(r);
            } else {
                printf("Robot '%s' inconnu\n", argument);
            }
            break;
        case 'o':
            c = commandes_chercher(e, argument);
            if (c != NULL) {
                affichage_commande(c);
            } else {
                printf("Commande '%s' inconnue\n", argument);
            }
            break;
        case 'b':
            reculer(e);
            break;
        case 'a':
            avancer(e);
            break;
        case 'e':
            e->afficher_bouchons = !e->afficher_bouchons;
            interaction_afficher_direct(e);
            break;
        case 'q':
            e->stats.quitte = 1;
            return 0;
        default:
            printf("Commande inconnue '%c'\n", lettre);
            break;
        }
    }
}
