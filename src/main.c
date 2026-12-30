#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "travail.h"

#define BUDGET_DEFAUT_MIO 1000

int main(int argc, char *argv[])
{
    /* affichage ligne par ligne, meme quand la sortie passe par un tube */
    setvbuf(stdout, NULL, _IOLBF, 0);

    if (argc != 3 && argc != 4) {
        fprintf(stderr, "Usage : %s fichier_travaux fcfs|sjf|sjf-dep "
                "[budget_Mio]\n", argv[0]);
        return EXIT_FAILURE;
    }

    Politique politique;
    if (strcmp(argv[2], "fcfs") == 0)
        politique = FCFS;
    else if (strcmp(argv[2], "sjf") == 0)
        politique = SJF;
    else if (strcmp(argv[2], "sjf-dep") == 0)
        politique = SJF_DEPASSEMENT;
    else {
        fprintf(stderr, "Politique inconnue : %s\n", argv[2]);
        return EXIT_FAILURE;
    }

    /* budget facultatif en 3e argument */
    int budget = BUDGET_DEFAUT_MIO;
    if (argc == 4) {
        char *fin;
        long valeur = strtol(argv[3], &fin, 10);
        if (*argv[3] == '\0' || *fin != '\0' || valeur <= 0
            || valeur > 1000000) {
            fprintf(stderr, "Budget invalide : %s\n", argv[3]);
            return EXIT_FAILURE;
        }
        budget = (int)valeur;
    }

    Travail travaux[MAX_TRAVAUX];
    int n = lire_travaux(argv[1], travaux, MAX_TRAVAUX);
    if (n < 0)
        return EXIT_FAILURE;

    /* un travail plus gros que le budget ne pourrait jamais demarrer */
    for (int i = 0; i < n; i++) {
        if (travaux[i].memoire > budget) {
            fprintf(stderr, "%s depasse le budget\n", travaux[i].nom);
            return EXIT_FAILURE;
        }
    }

    printf("Budget memoire : %d Mio, %d travaux\n", budget, n);

    if (executer(travaux, n, budget, politique) < 0)
        return EXIT_FAILURE;

    return EXIT_SUCCESS;
}
