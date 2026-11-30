# Utilisation de l'IA

*Brouillon à compléter par le groupe.*

## Outils utilisés

- Claude Code (Anthropic), assistant de programmation dans le terminal / VS Code.

## Pour quelles parties

- Écriture du code à partir de notre cahier des charges : architecture et répartition des modules (README), choix de conception imposés (trajets par BFS, résolution des conflits, files d'attente, batterie, tournées, historique, interaction avec `fgets`), style de code « débutant ».
- Écriture des tests (`tests/tests.c`), du générateur et des brouillons de `ARCHITECTURE.md` et `EXPLICATIONS.md`.
- Débogage à l'aide de traces : pannes de batterie, files d'attente des stations.

## Erreurs rencontrées

- Énumérés du sujet avec des valeurs en double (`STANDARD`, `EN_ATTENTE`) : refusés par le compilateur C, d'où les préfixes `ROBOT_`, `PRODUIT_`, `PRIORITE_`, `COMMANDE_`.
- Première version des files d'attente : un robot entrait dans la file d'une station dès qu'il décidait d'y aller. Le premier de la file pouvait être loin, la station restait vide et les robots suivants faisaient des tours jusqu'à la panne. Corrigé : on prend place une case avant la station, et un robot refusé quitte la file.
- Première version de la batterie : une marge fixe d'un « tour complet de la carte » bloquait les robots lourds (recharge, départ, recharge… sans fin) et ne suffisait pas sans raccourcis. Corrigé : marge = « tour de refus » mesuré sur la carte, deux marges avant une tournée, une marge pour l'urgence, contrôle sur la case suivante.
- Un test des tournées attendait le mauvais résultat (le produit fragile n'était pas le dernier arrêt vu de R02) : c'était le test qui était faux, pas le code.

## Ce que nous avons vérifié nous-mêmes

*(à compléter : relecture de chaque module par son responsable, modifications faites à la main, etc.)*
