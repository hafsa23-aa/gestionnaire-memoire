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

    printf("Budget memoire : %d Mio\n", BUDGET_MIO);
    printf("Travaux lus : %d\n", n);

    for (int i = 0; i < n; i++) {
        printf("%s : %d Mio, %d s\n",
               travaux[i].nom, travaux[i].memoire, travaux[i].duree);

        /* un travail plus gros que le budget ne pourrait jamais demarrer */
        if (travaux[i].memoire > BUDGET_MIO) {
            fprintf(stderr, "%s depasse le budget\n", travaux[i].nom);
            return EXIT_FAILURE;
        }
    }

    return EXIT_SUCCESS;
}
