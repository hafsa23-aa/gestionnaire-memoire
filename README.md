# Gestionnaire de travaux sous contrainte de mémoire

Projet du module Systèmes d'exploitation, en C et Bash sous Linux.

Un serveur reçoit des travaux et peut en lancer plusieurs à la fois, sans que
le total de leurs besoins dépasse un budget mémoire de 1000 Mio. Le programme
compare plusieurs politiques d'ordonnancement avec admission en mémoire.

## Fonctionnalités

- Lecture des travaux dans un fichier texte
- Trois politiques : FCFS strict, SJF strict et SJF avec dépassement
- Un processus fils par travail (fork), récupéré avec waitpid
- Réservation du budget au lancement et restitution à la fin
- Mesure de la mémoire résidente réelle (VmRSS dans /proc)
- Suspension des admissions en cas de dépassement observé
- Journal horodaté des décisions, temps d'attente et durée totale

## Architecture

~~~
fichier de travaux
        |
        v
lecture.c -> main.c -> ordonnanceur.c -> fork -> processus fils (memoire.c)
                              ^                          |
                              |                          |
                              +-- waitpid et /proc ------+
~~~

- include/travail.h : structures et prototypes
- src/main.c : arguments et vérification du budget
- src/lecture.c : lecture du fichier de travaux
- src/ordonnanceur.c : file d'attente, admission, politiques, journal
- src/memoire.c : code des fils et mesure de la mémoire
- tests/test.sh : tests automatiques
- data/ : jeux de données
- docs/ : journaux d'exécution et résultats attendus

## Compilation

Prérequis : Linux (ou WSL), gcc, make, bash et environ 1 Gio de mémoire libre.

~~~
make
~~~

## Exécution

~~~
./gestionnaire fichier_travaux fcfs|sjf|sjf-dep
./gestionnaire data/travaux.txt fcfs
./gestionnaire data/depassement.txt fcfs
~~~

Chaque ligne d'un fichier de travaux contient : nom, mémoire estimée (Mio),
durée (s) et, en option, la mémoire réellement consommée (Mio). Sans cette
dernière valeur, le travail consomme 90 % de son estimation.

## Règles d'admission

- FCFS strict : ordre d'arrivée ; si la tête de file ne tient pas, tout attend.
- SJF strict : plus courte durée d'abord, avec le même blocage.
- SJF avec dépassement : plus court travail parmi ceux qui tiennent en mémoire.
- Si un processus dépasse sa réservation, ou si le total mesuré dépasse le
  budget, les nouvelles admissions sont suspendues. Aucun processus n'est tué.

## Tests

~~~
make test
~~~

Durée d'environ 3 minutes. Résultats attendus sur data/travaux.txt :

- FCFS strict : attente moyenne 10 s, durée totale 45 s
- SJF strict : attente moyenne 5 s, durée totale 40 s
- SJF avec dépassement : attente moyenne 3 s, durée totale 30 s

## Limites

- Tous les travaux sont disponibles au départ.
- Le nombre de travaux est limité à 100.
- Les travaux sont simulés : ils occupent de la mémoire puis attendent.
- La mémoire est surveillée toutes les 100 ms, sans limite imposée par le noyau.
- SJF avec dépassement peut provoquer la famine d'un gros travail si de
  nouveaux petits travaux arrivaient continuellement.

## Expériences

Le budget peut être passé en 3e argument (1000 Mio par défaut) :

~~~
./gestionnaire data/travaux.txt fcfs 700
./gestionnaire data/famine.txt sjf-dep
~~~

Les fichiers famine.txt et famine_longue.txt montrent qu'avec le dépassement,
l'attente d'un gros travail grandit avec le nombre de petits travaux.
