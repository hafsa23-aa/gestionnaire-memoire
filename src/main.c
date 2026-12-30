#include <stdio.h>
#include <stdlib.h>
#include "travail.h"

#define BUDGET_MIO 1000

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage : %s fichier_travaux\n", argv[0]);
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

    if (executer_fcfs(travaux, n, BUDGET_MIO) < 0)
        return EXIT_FAILURE;

    return EXIT_SUCCESS;
}
