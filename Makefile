# Simulateur d'entrepôt logistique
#   make        : compile le simulateur (./entrepot) et le générateur
#   make test   : compile et lance les tests (./tests_entrepot)
#   make clean  : supprime les fichiers produits par la compilation

CC = gcc
CFLAGS = -Wall -Wextra -Werror -std=c99 -O2

# Modules communs au simulateur et aux tests (tout sauf main.c).
MODULES = src/liste.c src/liste_triee.c src/liste_double.c src/pile.c src/file.c \
          src/carte.c src/lecture.c src/trajet.c src/commandes.c src/simulation.c \
          src/station.c src/batterie.c src/verificateur.c src/stats.c \
          src/affichage.c src/interaction.c src/historique.c

OBJETS = $(MODULES:.c=.o)
ENTETES = $(wildcard src/*.h)

all: entrepot generateur/generateur

entrepot: $(OBJETS) src/main.o
	$(CC) $(CFLAGS) -o $@ $^

generateur/generateur: generateur/generateur.c
	$(CC) $(CFLAGS) -o $@ $<

tests_entrepot: $(OBJETS) tests/tests.o
	$(CC) $(CFLAGS) -o $@ $^

# Chaque .o dépend de son .c et (par simplicité) de tous les .h.
%.o: %.c $(ENTETES)
	$(CC) $(CFLAGS) -c -o $@ $<

test: tests_entrepot
	./tests_entrepot

# Génère le scénario de référence (paramètres en haut de generateur/generateur.c).
scenario: generateur/generateur
	mkdir -p scenarios/05_reference
	./generateur/generateur

clean:
	rm -f src/*.o tests/*.o entrepot tests_entrepot generateur/generateur journal.txt

.PHONY: all test clean scenario
