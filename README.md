# Simulateur d'entrepôt logistique — Projet C fin de semestre

Groupe : Mael, Este, Aurélie, Shahan, Thibault

Simulation, tick par tick, d'une flotte de robots qui préparent des commandes dans un entrepôt en grille à sens unique. Le programme lit 4 fichiers (carte, produits, robots, commandes), affecte les commandes aux robots, construit leurs trajets, les fait avancer sans collision, gère leur batterie et produit des statistiques et un score.

---

## 1. Vue d'ensemble

```
          scenario/ (carte.txt, produits.csv, robots.csv, commandes.csv)
                                  │
                                  ▼
                        ┌───────────────────┐
                        │  LECTURE + CARTE  │  parse, valide, remplit l'Entrepot
                        └─────────┬─────────┘
                                  ▼
   ┌───────────────────────────────────────────────────────────────┐
   │                     BOUCLE DE SIMULATION (1 tick)             │
   │                                                               │
   │  1. Arrivée des commandes   (à venir → en attente / refusée)  │
   │  2. Lancement + affectation (commande → station P → robot)    │
   │  3. Batterie                (besoin de recharge ?)            │
   │  4. Décision de chaque robot (prochaine case du trajet)       │
   │  5. Résolution des conflits + déplacements                    │
   │  6. Vérificateur            (collisions, sens interdits)      │
   │  7. Historique              (snapshot du tick)                │
   │  8. Affichage / stats       (ou rien en mode sans affichage)  │
   │  9. Détection de blocage    (20 ticks sans mouvement)         │
   └───────────────────────────────────────────────────────────────┘
                                  │
                                  ▼
                   Statistiques de fin + ligne SCORE
```

Toutes les données dont le nombre n'est connu qu'à la lecture vivent dans **nos propres structures** (listes, pile, file, tableau 2D dynamique). Aucun tableau de taille fixe pour les robots, produits ou commandes.

---

## 2. Arborescence

```
projet/
├── Makefile                 all, clean, test  (-Wall -Wextra -Werror)
├── README.md
├── IA.md
├── src/
│   ├── config.h             constantes : dossier du scénario, affichage on/off,
│   │                        graine, ticks max, vitesse
│   ├── types.h              tous les énumérés + structures (contrat commun)
│   │
│   ├── liste.c/.h           liste simplement chaînée
│   ├── liste_triee.c/.h     insertion à la bonne place
│   ├── liste_double.c/.h    liste doublement chaînée
│   ├── pile.c/.h            pile (bac du robot)
│   ├── file.c/.h            file (files d'attente, commandes standard)
│   │
│   ├── carte.c/.h           tableau 2D dynamique, accès aux cases,
│   │                        case de prélèvement, case d'accès
│   ├── lecture.c/.h         lecture + validation des 4 fichiers
│   │
│   ├── trajet.c/.h          construction des trajets (règle de base, raccourcis)
│   ├── commandes.c/.h       arrivée, priorités, affectation, tournées
│   ├── simulation.c/.h      boucle de tick, déplacements, conflits
│   ├── station.c/.h         files d'attente des stations P et C
│   ├── batterie.c/.h        consommation, décision de recharge
│   ├── verificateur.c/.h    contrôle indépendant de chaque tick
│   ├── stats.c/.h           statistiques, rapport, ligne SCORE
│   │
│   ├── affichage.c/.h       rendu terminal ANSI
│   ├── interaction.c/.h     pause, pas à pas, vitesse, détails, quitter
│   ├── historique.c/.h      300 derniers ticks, avancer / reculer
│   │
│   └── main.c
├── generateur/
│   └── generateur.c         programme séparé : produit des scénarios valides
├── tests/
│   └── tests.c              make test
└── scenarios/               01_exemple … 04_grand, erreurs/, nos scénarios
```

---

## 3. Dépendances entre modules

```
                        types.h  ◄── tout le monde
                           │
        structures de données (liste, liste_triee, liste_double, pile, file)
                           │
                     carte + lecture
                           │
      ┌──────────┬─────────┼──────────┬───────────┐
    trajet   commandes   station   batterie   historique
      └──────────┴────┬────┴──────────┘           │
                  simulation ◄────────────────────┘
                      │
       ┌──────────────┼───────────────┐
  verificateur      stats       affichage + interaction
  (lit l'état,      (score)
   ne modifie rien)
```

Règles :
- **`types.h` et les `.h` d'abord.** Chacun publie les signatures de son module avant d'écrire le `.c`. Les autres codent avec ces signatures sans attendre l'implémentation.
- **Le vérificateur ne dépend pas de `simulation`.** Il compare l'état avant/après d'un tick et compte les erreurs (deux robots sur une case, déplacement contre la flèche). C'est une exigence du sujet.
- Pas de variables globales : tout passe par un pointeur `Entrepot *`.

---

## 4. Qui utilise quelle structure

| Structure | Utilisée pour |
|---|---|
| Liste simple | robots, catalogue produits (recherche par référence), lignes de commande, trajet d'un robot (on retire en tête) |
| Liste triée | commandes à venir (par tick d'arrivée), commandes express en attente (par échéance), arrêts d'une tournée (ordre de passage) |
| Liste double | historique des 300 derniers ticks |
| Pile | bac du robot (fragile = pris en dernier) |
| File | file d'attente de chaque station (3 max), commandes standard en attente |
| Tableau 2D dynamique | carte |

---

## 5. Répartition

| Membre | Modules | Ce que ça couvre |
|---|---|---|
| **Mael** | `trajet`, `commandes`, `simulation` | Construction des trajets (règle de base puis raccourcis), boucle de tick, déplacements et priorités aux croisements, robots lourds, affectation robot ↔ commande, tournées multi-lignes (poids, fragile, découpage) |
| **Este** | `liste`, `liste_triee`, `liste_double`, `pile`, `file`, `tests/` | Toutes les structures de données + `make test` (ajout, insertion triée, suppression, recherche, libération) |
| **Aurélie** | `affichage`, `interaction`, `historique` | Rendu ANSI (carte, robots, stations, files), commandes interactives, navigation dans l'historique en pause |
| **Shahan** | `carte`, `lecture`, `generateur/` | Lecture des 4 fichiers, détection d'erreurs (fichier + ligne + cause), vérification de la structure de la carte, rejet des 6 scénarios `erreurs/`, générateur de scénarios |
| **Thibault** | `station`, `batterie`, `verificateur`, `stats` | Files d'attente des stations, choix de la station P, recharge et décision de partir en charge, vérificateur indépendant, statistiques, mode sans affichage, ligne SCORE |

Points d'interface à surveiller :
- **Este ↔ tout le monde** : ses `.h` sont à figer en premier.
- **Shahan → Mael / Thibault** : la carte doit fournir la case de prélèvement d'une étagère et la case d'accès d'une station.
- **Mael ↔ Thibault** : `batterie` a besoin de la longueur d'un trajet (`trajet`) ; `simulation` appelle `station` pour entrer / sortir / faire la queue.
- **Aurélie ↔ Mael** : l'historique enregistre un snapshot à la fin de chaque tick de `simulation`.

---

## 6. Niveaux réalisés

- **Niveau 1** : complet (lecture et validation, affichage, règle de base, missions simples, règles de circulation, commandes interactives, statistiques).
- **Niveau 2** : complet (tournées, raccourcis, batterie, affectation, historique, blocage, mode sans affichage, générateur, performance).
- **Niveau 3** : affectation au robot qui terminera la commande le plus tôt (`AFFECTATION_RAPIDE`), carte des bouchons (touche `e`, et case du plus gros bouchon dans le rapport).

Les résultats mesurés (effet des raccourcis, des tournées et de l'affectation) sont dans le document d'architecture.

---

## 7. Compilation et utilisation

```
make            # compile le simulateur (./entrepot) et le générateur
make test       # compile et lance les tests (./tests_entrepot)
make scenario   # (re)génère scenarios/05_reference avec le générateur
make clean      # supprime les .o, les exécutables et journal.txt
./entrepot      # à lancer depuis la racine du projet
```

Compilation : `gcc -Wall -Wextra -Werror -std=c99 -O2`, aucun avertissement. Bibliothèque standard uniquement.

### Paramètres (`src/config.h`)

Aucun argument au lancement : on modifie `src/config.h` puis on refait `make`.

| Constante | Rôle | Défaut |
|---|---|---|
| `DOSSIER_SCENARIO` | dossier du scénario (relatif à l'endroit où l'on lance `./entrepot`) | `"scenarios/01_exemple"` |
| `AFFICHAGE` | 1 = affichage + commandes interactives, 0 = mode sans affichage | `1` |
| `GRAINE` | graine passée une seule fois à `srand` | `42` |
| `TICKS_MAX` | nombre maximal de ticks | `50000` |
| `VITESSE_MS` | délai entre deux ticks en mode continu (ms) | `100` |
| `RACCOURCIS` | 1 = plus court chemin par n'importe quelle allée (niveau 2), 0 = règle de base | `1` |
| `TOURNEES` | 1 = plusieurs lignes par trajet (niveau 2), 0 = une ligne par trajet | `1` |
| `AFFECTATION_RAPIDE` | 1 = robot qui terminera la commande le plus tôt (niveau 3), 0 = robot le plus proche du premier arrêt (niveau 2) | `1` |
| `TICKS_CONTINU` | ticks enchaînés par la commande `c` | `50` |
| `SEUIL_RECHARGE_LIBRE` | un robot sans commande sous ce seuil (%) va se recharger | `50` |

Le jour de la soutenance : changer `DOSSIER_SCENARIO`, `make`, `./entrepot`.

### Ce que produit le programme

- **Scénario invalide** : un message `fichier:ligne: cause` sur la sortie d'erreur, code de retour 1, aucun plantage. Exemple :
  `scenarios/erreurs/e3_ligne_mal_formee/robots.csv:3: ligne mal formee : 5 champs attendus, 4 trouves`
- **Mode sans affichage** (`AFFICHAGE 0`) : la simulation tourne à pleine vitesse puis affiche un rapport dont la **dernière ligne** est
  `SCORE;<score>;terminees=<n>;en_retard=<n>;refusees=<n>;erreurs=<n>;pannes=<n>;ticks=<n>`
- **Journal** : `journal.txt` (dans le dossier de lancement) reçoit les événements : commandes confiées, terminées, refusées (avec la raison), pannes, erreurs du vérificateur, blocage.

La simulation s'arrête quand toutes les commandes sont terminées ou refusées, en cas de blocage (aucun robot n'agit pendant 20 ticks alors que des missions sont en cours : les robots concernés sont affichés), ou au bout de `TICKS_MAX` ticks.

---

## 8. Commandes interactives (mode `AFFICHAGE 1`)

La bibliothèque standard ne permet pas de lire une touche sans appuyer sur Entrée, ni de savoir si une touche a été pressée sans bloquer. Notre interprétation de « pause / pas à pas / vitesse » est donc la suivante :

- le programme est **en pause par défaut** : il affiche la carte puis une invite `>` en dessous et attend une commande (lue avec `fgets`) ;
- **pas à pas** : Entrée fait avancer d'un tick ;
- **mode continu** : `c` enchaîne `TICKS_CONTINU` ticks (50) en réaffichant la carte à chaque tick, avec une pause de `v` millisecondes entre deux (mesurée avec `clock()` de `<time.h>`), puis revient à l'invite.

| Commande | Effet |
|---|---|
| *Entrée* | avance d'un tick |
| `c` | continue : enchaîne 50 ticks, puis pause |
| `v <ms>` | vitesse du mode continu, ex. `v 20` (0 = le plus vite possible) |
| `r <id>` | détail d'un robot, ex. `r R02` : état, batterie, charge, bac (du dessus vers le dessous), arrêts restants |
| `o <id>` | détail d'une commande, ex. `o C0001` : priorité, échéance, état, station, robot, lignes (demandé / déposé) |
| `b` | recule d'un tick dans l'historique (300 derniers ticks) |
| `a` | avance d'un tick dans l'historique ; arrivé au présent, retour à l'affichage normal |
| `e` | affiche / masque la carte des bouchons : les flèches sont colorées selon le nombre de ticks d'attente sur la case (jaune clair, jaune foncé, rouge) |
| `q` | quitte (le rapport et la ligne SCORE sont quand même affichés) |

Lecture de l'écran : chaque case fait 2 caractères. Un robot est affiché par son numéro (`01` = premier robot du fichier), sur un fond coloré selon son état : blanc = libre, vert = en mission, jaune = dans une file d'attente, cyan = en charge, rouge = en panne. `[]` = étagère, briques grises = mur, `P1`/`C1` = stations. Sous la carte : chaque station avec le robot présent et sa file d'attente, puis une ligne par robot, puis le dernier événement.
