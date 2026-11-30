#include <stdio.h>
#include <stdlib.h>
#include "config.h"
#include "types.h"
#include "lecture.h"
#include "simulation.h"
#include "interaction.h"
#include "stats.h"

/*
 * Programme principal : lit le scénario de DOSSIER_SCENARIO, fait tourner
 * la simulation (avec ou sans affichage selon AFFICHAGE) puis affiche le
 * rapport dont la dernière ligne est la ligne SCORE.
 * Renvoie 0 si tout s'est bien passé, 1 si le scénario est invalide.
 */
int main(void)
{
    Entrepot e;

    srand(GRAINE);     /* une seule fois ; la simulation elle-même n'utilise pas rand() */

    if (!lecture_scenario(&e, DOSSIER_SCENARIO)) {
        fprintf(stderr, "Scenario invalide : %s\n", DOSSIER_SCENARIO);
        simulation_liberer(&e);
        return EXIT_FAILURE;
    }
    simulation_initialiser(&e);

    while (!simulation_terminee(&e)) {
        if (AFFICHAGE && !interaction_avant_tick(&e)) {
            break;
        }
        simulation_tick(&e);
    }

    if (AFFICHAGE) {
        interaction_afficher_direct(&e);
    }
    stats_afficher_rapport(&e);
    simulation_liberer(&e);
    return EXIT_SUCCESS;
}
