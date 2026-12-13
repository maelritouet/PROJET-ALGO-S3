#include <stdio.h>
#include <stdlib.h>
#include "config.h"
#include "types.h"
#include "lecture.h"
#include "simulation.h"
#include "interaction.h"
#include "stats.h"

int main(void)
{
    Entrepot e;
    srand(GRAINE);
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
