#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "travail.h"

#define BUDGET_MIO 1000

int main(int argc, char *argv[])
{
    /* affichage ligne par ligne, meme quand la sortie passe par un tube */
    setvbuf(stdout, NULL, _IOLBF, 0);

    if (argc != 3) {
        fprintf(stderr, "Usage : %s fichier_travaux fcfs|sjf|sjf-dep\n",
                argv[0]);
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

    Travail travaux[MAX_TRAVAUX];
    int n = lire_travaux(argv[1], travaux, MAX_TRAVAUX);
    if (n < 0)
        return EXIT_FAILURE;

    /* un travail plus gros que le budget ne pourrait jamais demarrer */
    for (int i = 0; i < n; i++) {
        if (travaux[i].memoire > BUDGET_MIO) {
            fprintf(stderr, "%s depasse le budget\n", travaux[i].nom);
            return EXIT_FAILURE;
        }
    }

    printf("Budget memoire : %d Mio, %d travaux\n", BUDGET_MIO, n);

    if (executer(travaux, n, BUDGET_MIO, politique) < 0)
        return EXIT_FAILURE;

    return EXIT_SUCCESS;
}
