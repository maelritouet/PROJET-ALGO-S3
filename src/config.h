#ifndef CONFIG_H
#define CONFIG_H

#define DOSSIER_SCENARIO "scenarios/01_exemple"
#define AFFICHAGE 1             /* 0 = mode sans affichage (rapport + SCORE) */
#define GRAINE 42
#define TICKS_MAX 50000
#define VITESSE_MS 100

#define RACCOURCIS 1            /* 0 = règle de base (niveau 1) */
#define TOURNEES 1              /* 0 = une ligne par trajet (niveau 1) */
#define AFFECTATION_RAPIDE 1    /* 1 = robot qui finit le plus tôt (niveau 3), 0 = le plus proche */
#define TICKS_CONTINU 50
#define TAILLE_HISTORIQUE 300
#define TICKS_BLOCAGE 20
#define TAILLE_FILE_STATION 3
#define SEUIL_RECHARGE_LIBRE 50
#define RECHARGE_PAR_TICK 5
#define FICHIER_JOURNAL "journal.txt"

#define CHARGE_MAX_LEGER 10.0
#define CHARGE_MAX_STANDARD 40.0
#define CHARGE_MAX_LOURD 150.0
#define CONSO_LEGER 1           /* dixièmes de % par case */
#define CONSO_STANDARD 2
#define CONSO_LOURD 3

#endif
