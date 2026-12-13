# Script de la présentation (5 minutes)

Diaporama : `presentation_soutenance.html` (ouvrir dans un navigateur).
Touches : ← → pour changer de diapo, `n` pour afficher les notes, `f` pour le plein écran.

| # | Diapo | Qui | Durée |
|---|---|---|---|
| 1 | Simulateur d'entrepôt logistique | Mael | 0:15 |
| 2 | 16 modules, aucune variable globale | Mael | 0:40 |
| 3 | Nos propres structures, génériques | Esteban | 0:35 |
| 4 | Lire, vérifier, refuser sans planter | Shahan | 0:35 |
| 5 | Un tick en sept étapes | Mael | 0:40 |
| 6 | Trajets : un seul BFS, deux règles | Mael | 0:30 |
| 7 | Files, batterie et contrôle | Thibault | 0:40 |
| 8 | Piloter la simulation au clavier | Aurélie | 0:35 |
| 9 | Zéro erreur, zéro panne | Thibault | 0:25 |

Total : environ 4 min 55 s. Si on déborde, la diapo 6 peut sauter (la démo montre les trajets).

---

## 1. Couverture · Mael (15 s)

Bonjour, nous sommes Mael, Esteban, Aurélie, Shahan et Thibault. Notre projet simule un entrepôt automatisé : une flotte de robots prépare des commandes dans une grille où chaque case impose un sens de circulation. Le programme lit quatre fichiers, fait avancer la simulation tick par tick sans aucune collision, gère la batterie des robots, et termine par une ligne SCORE. Sur le plan, c'est l'entrepôt d'exemple du sujet, avec le trajet de R02 jusqu'au vase puis jusqu'à la station P2.

## 2. Architecture · Mael (40 s)

Le code est découpé en seize modules, chacun avec son point h. On les a rangés en couches : en bas, les structures de données d'Esteban ; puis la lecture des fichiers, par Shahan ; le moteur de la simulation, ma partie ; les règles et le contrôle, par Thibault ; et l'interface, par Aurélie.

Trois principes. Toutes les données vivent dans une seule structure Entrepot, passée par pointeur : aucune variable globale. Tous les paramètres sont des define dans config.h : le jour J, on change le dossier du scénario et on recompile. Et le vérificateur ne dépend que de types.h : il refait ses propres calculs, donc il ne peut pas hériter d'un bug de la simulation.

Je passe la parole à Esteban.

## 3. Structures de données · Esteban (35 s)

Le sujet impose d'écrire nous-mêmes nos structures, et interdit les tableaux de taille fixe pour les robots, les produits et les commandes. Toutes nos structures stockent des void étoile : le même code sert pour des robots, des produits ou des cases de trajet.

Le détail important : la liste triée insère un nouvel élément après ceux qui ont la même clé. L'ordre d'arrivée est donc conservé, et deux exécutions donnent exactement le même résultat. La liste double garde un pointeur de queue, donc l'ajout d'un tick à l'historique est immédiat.

Tout est vérifié par make test : ajout, insertion triée, suppression, recherche et libération.

Shahan, la lecture des fichiers.

## 4. Lecture · Shahan (35 s)

On lit les quatre fichiers dans cet ordre, parce que chacun a besoin des précédents : il faut la carte pour placer les produits, et les produits pour vérifier les commandes.

La carte est contrôlée en trois passes : la bordure et les couloirs, puis chaque colonne, qui doit être une allée complète ou faite d'étagères et de murs, puis chaque étagère, qui doit toucher exactement une allée.

À la première erreur, on écrit le fichier, la ligne et la cause, on libère toute la mémoire et on sort avec le code 1. Les six scénarios d'erreur fournis sont tous refusés, chacun à la bonne ligne. Le générateur de scénarios fait aussi partie de mes modules : c'est lui qui produit notre scénario de référence.

Mael, le moteur.

## 5. Un tick · Mael (40 s)

Voici un tick. Un : les commandes arrivent ; on réserve le stock, ou on refuse la commande. Deux : on les affecte aux robots libres, les express d'abord, au robot qui la terminera le plus tôt.

Puis le cœur, en bleu. Chaque robot agit sur place, ou annonce la case où il veut aller, sans bouger. On résout ensuite les conflits sur les positions du début du tick : la case doit être libre, et si deux robots la veulent, celui qui vient d'un couloir passe avant celui qui sort d'une allée, qui passe avant celui qui sort d'une station. Seulement après, tout le monde bouge en même temps.

C'est pour ça qu'aucune collision n'est possible : le vérificateur compte zéro erreur sur tous nos scénarios.

## 6. Trajets · Mael (30 s)

Pour les trajets, chaque case de circulation est un sommet d'un graphe orienté, et on fait un parcours en largeur, un BFS. Comme chaque déplacement coûte un tick, le BFS donne directement le plus court chemin.

Avec la règle de base, on n'autorise que l'allée de la destination : si l'étagère est à gauche du robot, le BFS trouve tout seul le tour complet. Pour les raccourcis, on autorise toutes les allées. C'est le même code, une seule fonction change.

Sur le grand scénario, le score passe de 3507 à 3618, et la simulation finit avant la limite de 50 000 ticks.

Thibault, les stations et la batterie.

## 7. Files, batterie, contrôle · Thibault (40 s)

Chaque station a une file de trois robots au plus. Un robot prend sa place une case avant la station ; si ce n'est pas son tour quand il arrive devant, il refait un tour, comme le demande le sujet.

La batterie est un entier en dixièmes de pour cent, pour éviter les erreurs d'arrondi. Avant de partir, un robot vérifie qu'il peut faire sa tournée, revenir à une station de charge, plus deux marges de sécurité. En route, une seule marge suffit : comme ça, il n'oscille jamais entre partir et recharger. Résultat : zéro panne.

Enfin, le vérificateur est un module séparé qui ne connaît que types.h. Il compare les positions avant et après chaque tick : zéro erreur.

Aurélie, l'affichage.

## 8. Affichage · Aurélie (35 s)

L'affichage se fait dans le terminal, avec des séquences ANSI pour les couleurs et l'effacement de l'écran. La bibliothèque standard ne sait pas lire une touche sans Entrée : le programme démarre donc en pause. Entrée avance d'un tick, c en enchaîne cinquante, et on peut afficher le détail d'un robot ou d'une commande.

Toute la carte est dessinée à partir d'une photo de l'historique : c'est ce qui permet de revoir le passé avec exactement le même code. L'historique garde les 300 derniers ticks dans une liste doublement chaînée, et b et a permettent de reculer et d'avancer.

La touche e affiche la carte des bouchons, une de nos idées du niveau 3.

Thibault, les résultats.

## 9. Résultats · Thibault (25 s)

En mode sans affichage, sur nos cinq scénarios : zéro erreur du vérificateur et zéro robot en panne. Le grand scénario, 60 cases sur 30, avec 20 robots et 1000 commandes, tourne en 0,8 seconde, pour une limite de 30 secondes ; 968 commandes y sont terminées, les 32 autres sont refusées faute de stock.

Les niveaux 1 et 2 sont complets, et on a mesuré deux idées du niveau 3 : confier une commande au robot qui la finira le plus tôt, et la carte des bouchons.

Place à la démo.
