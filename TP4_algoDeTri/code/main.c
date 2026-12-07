#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#define CREER_DOSSIER(d) _mkdir(d)
#else
#include <sys/stat.h>
#define CREER_DOSSIER(d) mkdir(d, 0777)
#endif

/* On renomme temporairement le main() de code.c pour pouvoir reutiliser
 * toutes ses fonctions de tri SANS modifier une seule ligne de code.c ! */
#define main code_demo_main
#include "code.c"
#undef main

/* =========================================================================
 * TP N°4 : BENCHMARK AUTOMATIQUE DES 5 ALGORITHMES DE TRI
 * Module : Algorithmique Avancee et Complexite - Master 1 RSD / IL - USTHB
 *
 * Lit automatiquement les fichiers generes par data/generateur.c :
 *   - tree_N.txt    (Meilleur cas : deja trie croissant)
 *   - inverse_N.txt (Pire cas     : trie decroissant)
 *   - random_N.txt  (Cas moyen    : aleatoire)
 *
 * Mesure le temps d'execution (en ms, precision microseconde) et exporte :
 *   - resultats/resultats_tree.csv
 *   - resultats/resultats_inverse.csv
 *   - resultats/resultats_random.csv
 *   - resultats/recapitulatif_complet_TP4.csv
 *   - resultats/rapport_detaille_TP4.txt
 * ========================================================================= */

// Tailles possibles definies dans data/generateur.c
static const int TAILLES_DISPONIBLES[] = {
    1000, 5000, 10000, 20000, 32000, 50000, 64000, 100000,
    128000, 200000, 256000, 400000, 512000, 800000, 1024000, 2048000
};
static const int NB_TAILLES = sizeof(TAILLES_DISPONIBLES) / sizeof(TAILLES_DISPONIBLES[0]);

// Seuil pour le mode rapide (au-dela de 100 000, les tris en O(n^2) deviennent tres lents)
#define SEUIL_QUADRATIQUE_RAPIDE 100000

// -------------------------------------------------------------------------
// Chronometre haute precision (retourne le temps en millisecondes)
// -------------------------------------------------------------------------
static double temps_actuel_ms(void)
{
#ifdef _WIN32
    static LARGE_INTEGER freq;
    static int init = 0;
    if (!init) {
        QueryPerformanceFrequency(&freq);
        init = 1;
    }
    LARGE_INTEGER compteur;
    QueryPerformanceCounter(&compteur);
    return (double)compteur.QuadPart * 1000.0 / (double)freq.QuadPart;
#else
    return (double)clock() * 1000.0 / CLOCKS_PER_SEC;
#endif
}

// -------------------------------------------------------------------------
// Ouvre un fichier dans TP4_algoDeTri/resultats/
// -------------------------------------------------------------------------
static FILE *ouvrirFichierResultat(const char *nomFichier, const char *mode)
{
    CREER_DOSSIER("../resultats");
    CREER_DOSSIER("resultats");

    char chemin[256];
    snprintf(chemin, sizeof(chemin), "../resultats/%s", nomFichier);
    FILE *f = fopen(chemin, mode);
    if (!f) {
        snprintf(chemin, sizeof(chemin), "resultats/%s", nomFichier);
        f = fopen(chemin, mode);
    }
    return f;
}

// -------------------------------------------------------------------------
// Charge un fichier de donnees (tree_N.txt, inverse_N.txt, random_N.txt)
// depuis ../data/ (ou data/)
// -------------------------------------------------------------------------
static int *chargerDonnees(const char *prefixe, int n)
{
    char chemins[3][256];
    snprintf(chemins[0], sizeof(chemins[0]), "../data/%s_%d.txt", prefixe, n);
    snprintf(chemins[1], sizeof(chemins[1]), "data/%s_%d.txt", prefixe, n);
    snprintf(chemins[2], sizeof(chemins[2]), "%s_%d.txt", prefixe, n);

    FILE *f = NULL;
    for (int k = 0; k < 3; k++) {
        f = fopen(chemins[k], "r");
        if (f) break;
    }
    if (!f) return NULL;

    int *T = (int *)malloc((size_t)n * sizeof(int));
    if (!T) {
        fclose(f);
        printf("[ERREUR] Memoire insuffisante pour N = %d\n", n);
        return NULL;
    }

    for (int i = 0; i < n; i++) {
        if (fscanf(f, "%d", &T[i]) != 1) {
            printf("[ERREUR] Fichier %s_%d.txt incomplet (lu %d/%d)\n", prefixe, n, i, n);
            free(T);
            fclose(f);
            return NULL;
        }
    }
    fclose(f);
    return T;
}

// -------------------------------------------------------------------------
// Verifie que le tableau est bien trie par ordre croissant
// -------------------------------------------------------------------------
static int estTrie(const int *T, int n)
{
    for (int i = 0; i < n - 1; i++) {
        if (T[i] > T[i + 1]) return 0;
    }
    return 1;
}

// -------------------------------------------------------------------------
// Mesure un algorithme de tri sur un tableau source (copie avant chaque essai)
// -------------------------------------------------------------------------
typedef enum {
    ALGO_BULLE = 0,
    ALGO_GNOME = 1,
    ALGO_RAPIDE = 2,
    ALGO_DISTRIB = 3,
    ALGO_TAS = 4
} AlgoTri;

static double mesurerTri(AlgoTri algo, const int *source, int n, int nbReps, int *okSort)
{
    int *copie = (int *)malloc((size_t)n * sizeof(int));
    if (!copie) {
        *okSort = 0;
        return -1.0;
    }

    double somme_ms = 0.0;
    *okSort = 1;

    for (int r = 0; r < nbReps; r++) {
        memcpy(copie, source, (size_t)n * sizeof(int));

        double t0 = temps_actuel_ms();
        switch (algo) {
            case ALGO_BULLE:   triBulle(copie, n); break;
            case ALGO_GNOME:   triGnome(copie, n); break;
            case ALGO_RAPIDE:  triRapide(copie, 0, n - 1); break;
            case ALGO_DISTRIB: triDistribution(copie, n); break;
            case ALGO_TAS:     triTas(copie, n); break;
        }
        double t1 = temps_actuel_ms();
        somme_ms += (t1 - t0);

        if (r == 0 && !estTrie(copie, n)) {
            *okSort = 0;
        }
    }

    free(copie);
    return somme_ms / (double)nbReps;
}

// Formate un temps (ou "SKIP" si ignore) pour l'affichage tableau
static void formaterTemps(char *buf, size_t sz, double ms, int ok)
{
    if (ms < 0.0) {
        snprintf(buf, sz, "SKIP");
    } else if (!ok) {
        snprintf(buf, sz, "ERREUR");
    } else if (ms >= 1000.0) {
        snprintf(buf, sz, "%.3f s", ms / 1000.0);
    } else {
        snprintf(buf, sz, "%.4f ms", ms);
    }
}

// -------------------------------------------------------------------------
// Execute les 5 tris sur un fichier donne (cas + taille n)
// Affiche chaque colonne en temps reel des que l'algorithme termine,
// et force l'ecriture disque (fflush) pour ne rien perdre si Ctrl+C.
// -------------------------------------------------------------------------
static void executerCas(const char *cas, const char *labelCas, int n, int modeComplet,
                        FILE *csvCas, FILE *csvGlobal, FILE *rapportTxt)
{
    int *source = chargerDonnees(cas, n);
    if (!source) return; // Fichier pas encore genere -> on passe simplement

    // Detection des tris quadratiques O(n^2) selon le cas
    // Note : triRapide de code.c choisit le dernier element comme pivot,
    // il est donc aussi en O(n^2) sur les tableaux deja tries ('tree' et 'inverse').
    int executerQuadratiques = modeComplet || (n <= SEUIL_QUADRATIQUE_RAPIDE);
    int isRandom = (strcmp(cas, "random") == 0);

    // Nombre de repetitions pour obtenir des mesures fiables (PDF TP4 : plusieurs mesures)
    int repsRapides = (n <= 50000) ? 10 : ((n <= 400000) ? 5 : 3);
    int repsQuad    = (n <= 10000) ? 5 : 1;

    double tBulle = -1.0, tGnome = -1.0, tRapide = -1.0, tDistrib = -1.0, tTas = -1.0;
    int okBulle = 1, okGnome = 1, okRapide = 1, okDistrib = 1, okTas = 1;
    char sB[24], sG[24], sR[24], sD[24], sT[24];

    printf("%-9d | ", n);
    fflush(stdout);

    if (executerQuadratiques) {
        tBulle = mesurerTri(ALGO_BULLE, source, n, repsQuad, &okBulle);
    }
    formaterTemps(sB, sizeof(sB), tBulle, okBulle);
    printf("%-12s | ", sB);
    fflush(stdout);

    if (executerQuadratiques) {
        tGnome = mesurerTri(ALGO_GNOME, source, n, repsQuad, &okGnome);
    }
    formaterTemps(sG, sizeof(sG), tGnome, okGnome);
    printf("%-12s | ", sG);
    fflush(stdout);

    if (isRandom || executerQuadratiques) {
        int reps = isRandom ? repsRapides : repsQuad;
        tRapide = mesurerTri(ALGO_RAPIDE, source, n, reps, &okRapide);
    }
    formaterTemps(sR, sizeof(sR), tRapide, okRapide);
    printf("%-12s | ", sR);
    fflush(stdout);

    tDistrib = mesurerTri(ALGO_DISTRIB, source, n, repsRapides, &okDistrib);
    formaterTemps(sD, sizeof(sD), tDistrib, okDistrib);
    printf("%-12s | ", sD);
    fflush(stdout);

    tTas = mesurerTri(ALGO_TAS, source, n, repsRapides, &okTas);
    formaterTemps(sT, sizeof(sT), tTas, okTas);
    printf("%-12s\n", sT);
    fflush(stdout);

    free(source);

    if (rapportTxt) {
        fprintf(rapportTxt, "%-10s | %-9d | %-12s | %-12s | %-12s | %-12s | %-12s\n",
                labelCas, n, sB, sG, sR, sD, sT);
        fflush(rapportTxt);
    }

    // Export CSV (valeur numerique en ms, vide si SKIP pour ne pas casser les courbes Excel)
    if (csvCas) {
        fprintf(csvCas, "%d,", n);
        if (tBulle   >= 0.0) fprintf(csvCas, "%.4f,", tBulle);   else fprintf(csvCas, ",");
        if (tGnome   >= 0.0) fprintf(csvCas, "%.4f,", tGnome);   else fprintf(csvCas, ",");
        if (tRapide  >= 0.0) fprintf(csvCas, "%.4f,", tRapide);  else fprintf(csvCas, ",");
        if (tDistrib >= 0.0) fprintf(csvCas, "%.4f,", tDistrib); else fprintf(csvCas, ",");
        if (tTas     >= 0.0) fprintf(csvCas, "%.4f\n", tTas);    else fprintf(csvCas, "\n");
        fflush(csvCas);
    }

    if (csvGlobal) {
        fprintf(csvGlobal, "%s,%d,", labelCas, n);
        if (tBulle   >= 0.0) fprintf(csvGlobal, "%.4f,", tBulle);   else fprintf(csvGlobal, ",");
        if (tGnome   >= 0.0) fprintf(csvGlobal, "%.4f,", tGnome);   else fprintf(csvGlobal, ",");
        if (tRapide  >= 0.0) fprintf(csvGlobal, "%.4f,", tRapide);  else fprintf(csvGlobal, ",");
        if (tDistrib >= 0.0) fprintf(csvGlobal, "%.4f,", tDistrib); else fprintf(csvGlobal, ",");
        if (tTas     >= 0.0) fprintf(csvGlobal, "%.4f\n", tTas);    else fprintf(csvGlobal, "\n");
        fflush(csvGlobal);
    }
}

// -------------------------------------------------------------------------
// Verifie combien de fichiers de donnees existent dans data/
// -------------------------------------------------------------------------
static int compterFichiersPresents(void)
{
    const char *prefixes[] = {"tree", "inverse", "random"};
    int count = 0;
    for (int p = 0; p < 3; p++) {
        for (int i = 0; i < NB_TAILLES; i++) {
            char chemins[2][256];
            snprintf(chemins[0], sizeof(chemins[0]), "../data/%s_%d.txt", prefixes[p], TAILLES_DISPONIBLES[i]);
            snprintf(chemins[1], sizeof(chemins[1]), "data/%s_%d.txt", prefixes[p], TAILLES_DISPONIBLES[i]);
            FILE *f = fopen(chemins[0], "r");
            if (!f) f = fopen(chemins[1], "r");
            if (f) {
                count++;
                fclose(f);
            }
        }
    }
    return count;
}

int main(void)
{
    printf("===================================================================================\n");
    printf("   TP N04 : LES ALGORITHMES DE TRI - MESURES EXPERIMENTALES (USTHB)\n");
    printf("   Algorithmes : Tri Bulle, Tri Gnome, Tri Rapide, Tri Distribution, Tri par Tas\n");
    printf("===================================================================================\n\n");

    int nbPresents = compterFichiersPresents();
    if (nbPresents == 0) {
        printf("[ATTENTION] Aucun fichier de donnees (tree_*.txt, inverse_*.txt, random_*.txt)\n");
        printf("n'a ete trouve dans le dossier 'TP4_algoDeTri/data/' !\n\n");
        printf("Etape a faire d'abord :\n");
        printf("  1. Ouvrez le dossier TP4_algoDeTri/data\n");
        printf("  2. Lancez : generer.bat\n");
        printf("  3. Revenez dans TP4_algoDeTri/code et relancez : run.bat\n");
        return 1;
    }

    printf("-> %d fichier(s) de donnees detecte(s) dans data/.\n\n", nbPresents);
    printf("Choisissez le mode d'execution :\n");
    printf("  1. Mode RECOMMANDE (tous les tris jusqu'a N <= %d, puis tris rapides seulement)\n", SEUIL_QUADRATIQUE_RAPIDE);
    printf("  2. Mode COMPLET    (tous les tris sur TOUTES les tailles - tres long si N > 200 000)\n");
    printf("  3. Tester UNE seule taille N precise (ex: 200000 - sans ecraser les CSV du mode 1)\n");
    printf("  4. Tester UNIQUEMENT les grandes tailles sautees (N > %d) pour voir la limite (~5h max)\n", SEUIL_QUADRATIQUE_RAPIDE);
    printf("\nVotre choix (1, 2, 3 ou 4) : ");

    int choix = 1;
    if (scanf("%d", &choix) != 1) choix = 1;

    int tailleUnique = -1;
    int modeComplet = 0;
    int seulementGrandes = 0;

    if (choix == 2) {
        modeComplet = 1;
    } else if (choix == 3) {
        printf("Entrez la taille N a tester (ex: 1000, 10000, 200000...) : ");
        if (scanf("%d", &tailleUnique) != 1 || tailleUnique <= 0) {
            printf("[ERREUR] Taille invalide.\n");
            return 1;
        }
        if (tailleUnique > SEUIL_QUADRATIQUE_RAPIDE) {
            printf("Voulez-vous aussi executer les tris lents O(n^2) pour N=%d ? (1=Oui, 0=Non) : ", tailleUnique);
            int rep = 0;
            if (scanf("%d", &rep) == 1 && rep == 1) modeComplet = 1;
        } else {
            modeComplet = 1;
        }
    } else if (choix == 4) {
        modeComplet = 1;
        seulementGrandes = 1;
    }

    char nomCsvGlobal[96], nomRapport[96], suffixe[64] = "";
    if (choix == 2) {
        snprintf(suffixe, sizeof(suffixe), "_complet");
    } else if (choix == 3) {
        snprintf(suffixe, sizeof(suffixe), "_N_%d", tailleUnique);
    } else if (choix == 4) {
        snprintf(suffixe, sizeof(suffixe), "_grandes_tailles");
    }

    snprintf(nomCsvGlobal, sizeof(nomCsvGlobal), "recapitulatif_complet_TP4%s.csv", suffixe);
    snprintf(nomRapport, sizeof(nomRapport), "rapport_detaille_TP4%s.txt", suffixe);

    FILE *csvGlobal = ouvrirFichierResultat(nomCsvGlobal, "w");
    if (csvGlobal) {
        fprintf(csvGlobal, "Cas,Taille_N,TriBulle_ms,TriGnome_ms,TriRapide_ms,TriDistribution_ms,TriTas_ms\n");
        fflush(csvGlobal);
    }

    FILE *rapportTxt = ouvrirFichierResultat(nomRapport, "w");
    if (rapportTxt) {
        fprintf(rapportTxt, "============================================================================================\n");
        fprintf(rapportTxt, "RAPPORT DE MESURES EXPERIMENTALES - TP N04 : LES ALGORITHMES DE TRI (USTHB)\n");
        fprintf(rapportTxt, "============================================================================================\n\n");
        fprintf(rapportTxt, "%-10s | %-9s | %-12s | %-12s | %-12s | %-12s | %-12s\n",
                "Cas", "N", "TriBulle", "TriGnome", "TriRapide", "TriDistrib", "TriTas");
        fprintf(rapportTxt, "--------------------------------------------------------------------------------------------\n");
        fflush(rapportTxt);
    }

    const char *prefixes[] = {"tree", "inverse", "random"};
    const char *labels[]   = {"Trie", "Inverse", "Aleatoire"};
    const char *titres[]   = {
        "CAS 1 : TABLEAU DEJA TRIE (Meilleur cas - tree_N.txt)",
        "CAS 2 : TABLEAU TRIE INVERSE (Pire cas - inverse_N.txt)",
        "CAS 3 : TABLEAU ALEATOIRE (Cas moyen - random_N.txt)"
    };
    const char *basesCsv[]  = {
        "resultats_tree",
        "resultats_inverse",
        "resultats_random"
    };

    for (int p = 0; p < 3; p++) {
        printf("\n===================================================================================\n");
        printf("   %s\n", titres[p]);
        printf("===================================================================================\n");
        printf("%-9s | %-12s | %-12s | %-12s | %-12s | %-12s\n",
               "Taille N", "TriBulle", "TriGnome", "TriRapide", "TriDistrib", "TriTas");
        printf("-----------------------------------------------------------------------------------\n");

        char nomCsvCas[96];
        snprintf(nomCsvCas, sizeof(nomCsvCas), "%s%s.csv", basesCsv[p], suffixe);
        FILE *csvCas = ouvrirFichierResultat(nomCsvCas, "w");
        if (csvCas) {
            fprintf(csvCas, "Taille_N,TriBulle_ms,TriGnome_ms,TriRapide_ms,TriDistribution_ms,TriTas_ms\n");
            fflush(csvCas);
        }

        if (tailleUnique > 0) {
            executerCas(prefixes[p], labels[p], tailleUnique, modeComplet, csvCas, csvGlobal, rapportTxt);
        } else {
            for (int i = 0; i < NB_TAILLES; i++) {
                if (seulementGrandes && TAILLES_DISPONIBLES[i] <= SEUIL_QUADRATIQUE_RAPIDE) {
                    continue;
                }
                executerCas(prefixes[p], labels[p], TAILLES_DISPONIBLES[i], modeComplet, csvCas, csvGlobal, rapportTxt);
            }
        }

        if (csvCas) fclose(csvCas);
    }

    if (csvGlobal) fclose(csvGlobal);
    if (rapportTxt) fclose(rapportTxt);

    printf("\n===================================================================================\n");
    printf("   EXECUTION TERMINEE ! Fichiers generes dans 'TP4_algoDeTri/resultats/' :\n");
    printf("     - %s\n", nomCsvGlobal);
    printf("     - %s%s.csv / %s%s.csv / %s%s.csv\n", basesCsv[0], suffixe, basesCsv[1], suffixe, basesCsv[2], suffixe);
    printf("     - %s\n", nomRapport);
    printf("===================================================================================\n");

    return 0;
}
