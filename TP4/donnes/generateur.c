/*
 * generateur.c - TP4 Les tris
 * Genere, pour chaque taille N :
 *   tree_N.txt    : N entiers distincts tries en ordre CROISSANT   (meilleur cas)
 *   inverse_N.txt : les memes entiers en ordre DECROISSANT         (pire cas)
 *   random_N.txt  : les memes entiers melanges au hasard           (cas moyen)
 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define MAXVAL 10000000  /* valeurs dans [0, MAXVAL-1] */

/* nombre aleatoire dans [0,1) */
static double alea(void) { return rand() / (RAND_MAX + 1.0); }

/* Tirage sans doublon, directement en ordre croissant (methode du "selection sampling") :
   pour chaque valeur v de 0 a MAXVAL-1, on la garde avec la probabilite
   (nb restant a choisir) / (nb de valeurs restantes). */
static void tirer_croissant(int *t, int n) {
    int choisis = 0;
    for (int v = 0; v < MAXVAL && choisis < n; v++)
        if (alea() * (MAXVAL - v) < n - choisis)
            t[choisis++] = v;
}

static void ecrire(const char *prefixe, int n, const int *t) {
    char nom[64];
    sprintf(nom, "%s_%d.txt", prefixe, n);
    FILE *f = fopen(nom, "w");
    if (!f) { perror(nom); exit(1); }
    for (int i = 0; i < n; i++) fprintf(f, "%d\n", t[i]);
    fclose(f);
    printf("  %s\n", nom);
}

int main(int argc, char **argv) {
    int defaut[] = {1000, 5000, 10000, 20000, 32000, 50000, 64000, 100000,
                     128000, 200000, 256000, 400000, 512000, 800000, 1024000, 2048000};
    int nb = sizeof(defaut) / sizeof(int);
    int *tailles = defaut;

    if (argc > 1) {                     /* tailles donnees en arguments */
        nb = argc - 1;
        tailles = malloc(nb * sizeof(int));
        for (int i = 0; i < nb; i++) tailles[i] = atoi(argv[i + 1]);
    }

    srand((unsigned)time(NULL));

    for (int s = 0; s < nb; s++) {
        int n = tailles[s];
        if (n <= 0 || n > MAXVAL) { printf("taille %d ignoree\n", n); continue; }
        int *t = malloc(n * sizeof(int));
        int *r = malloc(n * sizeof(int));
        int *inv = malloc(n * sizeof(int));

        printf("N = %d\n", n);
        tirer_croissant(t, n);                         /* croissant */
        for (int i = 0; i < n; i++) inv[i] = t[n - 1 - i];  /* decroissant */

        for (int i = 0; i < n; i++) r[i] = t[i];       /* melange (Fisher-Yates) */
        for (int i = n - 1; i > 0; i--) {
            int j = (int)(alea() * (i + 1));
            int tmp = r[i]; r[i] = r[j]; r[j] = tmp;
        }

        ecrire("tree", n, t);
        ecrire("inverse", n, inv);
        ecrire("random", n, r);
        free(t); free(r); free(inv);
    }
    return 0;
}