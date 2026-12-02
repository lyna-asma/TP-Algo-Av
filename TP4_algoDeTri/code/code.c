#include <stdlib.h>
#include <stdio.h>

#include <stdio.h>
#include <stdlib.h>

void permuter(int *a, int *b)
{
    // *a est la valeur pointée par a
    int temp = *a;
    *a = *b;
    *b = temp;
}

void triGnome(int T[], int n)
{
    int i = 0;
    while (i < n - 1)
    {
        if (T[i] > T[i + 1])
        {
            // si ils sont pas dans le bon ordre permuter, puis reculer (ou avancer si on est déjà au début)
            permuter(&T[i], &T[i + 1]);
            i = (i == 0) ? 1 : i - 1;
            // &T[i] est l'adresse de T[i], donc un pointeur vers T[i]
        }
        else
        {
            i++;
        }
    }
}

void triBulle(int T[], int n)
{
    for (int i = n - 1; i > 0; i--)
    {
        for (int j = 1; j <= i; j++)
        {
            if (T[j - 1] > T[j])
            {
                permuter(&T[j - 1], &T[j]);
            }
        }
    }
}

int partitionner(int T[], int gauche, int droite)
{
    // de 1 on choisit le picot comme le dernier element du sous tableau
    // je dit sous tableau car : chque fois on choisit le picot apres le 1ere fois que c est fiat
    // ie : apres la premiere execution de partissionner()
    // la borne gauche et la borne droite sera plus la memee oour les 2 tabvleaux resultants de gauche et droite du pivot
    // la strategie c est:
    // de ne pas toucher a le pivot (T[droite])
    // parcourir le tableau avec j - a partir du 1er elemet du sous tableau ( gauche : pour le tab leau de gauche ca restera 0, pour le tableau droite ca changera a chaque fois )
    //                             - jusqu a le der element du sous tableau ( droite : pour le tableau de droite ca restera n-1  , pour le tableau de gauche ca changera a chaque fois)
    int pivot = T[droite];
    int i = gauche - 1;

    for (int j = gauche; j < droite; j++)
    {
        if (T[j] <= pivot)
        {
            i++;
            permuter(&T[i], &T[j]);
        }
    }
    // ici on est sur d avoir tous les l elements inferieur a le pivot place a gauche
    // et tous le rest a partir de i+1 jusqu a droite , qui n est tjr pas ouchee car le pivot l ocuupe
    // donc on est sure que : a partir de i+1 tous les lements sont supp
    // on place alors le pivot a cette position pour finir notre prtition
    // puis on retourne cette derniere comme resultat de la fonction

    permuter(&T[i + 1], &T[droite]);

    return i + 1;
}

void triRapide(int T[], int gauche, int droite)
{
    // ici c est la condition  d arret de recursite
    // c est que le sous tableau il a au moins 2 elements ie gauche < droite
    // des que gauche = droite donc y a un seul element pas besion de trie encore
    // ou alors gauche depasse droite ce qui faux et doit pas etre le cas
    if (gauche < droite)
    {
        int positionPivot = partitionner(T, gauche, droite);

        // appeler la fonction de partioner pour le sous tableau a gauche (dedie au element s inferieur au pivot)
        triRapide(T, gauche, positionPivot - 1);
        // appeler la fonction de partioner pour le tableau a droite (dedie au elements superiers au pivot)
        triRapide(T, positionPivot + 1, droite);
    }
}

int cle(int nombre, int position)
{
    while (position > 0)
    {
        nombre /= 10;
        position--;
    }
    return nombre % 10;
}

void triDistribution(int T[], int n)
{
    if (n <= 1)
        return;

    // We examine every element and keep the largest value.
    // Why?
    // Because we need to know how many digit positions we must process.
    int max = T[0];

    // BOUCLE 1 rech max

    for (int i = 1; i < n; i++)
    {
        if (T[i] > max)
        {
            max = T[i];
        }
    }

    // pour construire le résultat trié à chaque passage (unité, dizaine, etc.).
    int *sortie = malloc(n * sizeof(int));
    // Because malloc can fail.
    if (sortie == NULL)
        return;

    int position = 0;

    // BOUCLE PRINCIPALE
    do
    {
        // tableau count[] : declaration
        // c le tableau des occ des numeros possibles : count[0] <=> nbr d occureces de i
        // tq : i = 0..... 9
        // The initialization {0} sets every element to zero.
        int count[10] = {0};

        // tableau count[] : remplissage du tableau

        // BOUCLE 2 calcul de nbr d occurences

        for (int i = 0; i < n; i++)
        { // le cas des unites , position=0
            // on incremente le nombre d occ de chaque chiffre mathematique (0...9)
            // dans la position 0 initialement puis 1 (dizaines) et 2 (centaines) ....
            count[cle(T[i], position)]++;
        }

        // BOUCLE 3 calcul du cumul
        // tableau count[] : avec le cumul
        for (int i = 1; i < 10; i++)
        {
            // calcul du cumul
            //  on pourrait apres dire que pour chaque element du tableau coun[i] = val
            //  il ya / "val" elementsqui contienne un chiffre a la position de la base en question =< i / dans le tableau
            count[i] += count[i - 1];
        }

        // BOUCLE 4  remplssage du tableau sortie
        // tableau sortie[] : remplissage du tableau
        for (int i = n - 1; i >= 0; i--)
        {
            // pour chaque chiffre dans un element T[i] d'une certaine position de base position
            // chiffre recoit le retour donc recoit
            int chiffre = cle(T[i], position);
            // ici on doit savoir que , en C , ecrire sortie[i] <=> *sortie + i
            // tq : sortie est un poiteur donc *sortie est une adresse memoire
            // si *sortie= addresse 0x1110 => *sortie+i= 0x1110+i

            // le nouveau tableau ( tabelau des elements tries dans une base = position (tries par unites /dizaines /centaines .....))
            sortie[count[chiffre] - 1] = T[i];
            // decrementer le nombre d occ du l element dans T , car maintenet on l a dans le nouveau tableau
            count[chiffre]--;
        }

        // BOUCLE 5 affectation du 2eme tableau au 1er tableau T
        for (int i = 0; i < n; i++)
        {
            T[i] = sortie[i];
        }

        // changer la base maintenant
        position++;

        // BOUCLE 6 calculer 10 puis position on utilisant une boucle

        // ici on verifie esq on a pas atteint la position maximale
        // cele qu on a extrait a partir de la base max du nombre maximal du tableau
        int puissance = 1; // 10 puis 0
        for (int j = 0; j < position; j++)
        {
            puissance *= 10;
        }

        // on s arrete lorsque le 10 puis position depasse le maximum donc on est dans une base qu'aucun element du tableau possede
        if (puissance > max)
            break;

    } while (1);

    // liberer le tableau sortie pour la prochaine iteration et a la fin le resultat du tableau trie sera contenu dans le tableau T
    // The pointer variable still contains its old address,
    // but that address is no longer valid to access.
    free(sortie);
}

// Construction d un arbre binaire type : tas max
void entasser(int T[], int n, int i)
{
    // Etape 1 : contruire un arbre binaire <=> trouver les indices de chauqes neud et ses fils

    // neud parent i
    int max = i;
    // fils gauche du neud i
    int gauche = 2 * i + 1;
    // fils droite du neud i
    int droite = 2 * i + 2;

    // Etape 2 : rendre le tas MAX
    if (gauche < n && T[gauche] > T[max])
    {
        // si le fils gauche est plus grand que le parent , on l affecte a max = index du max
        max = gauche;
    }

    if (droite < n && T[droite] > T[max])
    {
        // si le fils doirte est plus grand que le parent , on l affecte a max = index du max
        max = droite;
    }

    if (max != i)
    {
        // si le max n est pas le parent apres toutes ces verifs
        // l un des fils est plus grand que lui et le 2eme fils aussi
        // docn plus grand des trous va etre place em position du parent , ie la position i
        // ie : il doit y avoir une permuation
        permuter(&T[i], &T[max]);
        entasser(T, n, max);
    }
}

void triTas(int T[], int n)
{

    // BOUCLE 1 : 
    for (int i = n / 2 - 1; i >= 0; i--)
    {
        // pour chaque niveau de l arbre on appele entasser pour choisr :
        // 1 le bon neud parent , 2 fils gauche , 3 fils droite 
        entasser(T, n, i);
    }

    // Extraction successive du maximum

    // i>0 :because when only one element remains, it is automatically sorted. There is nothing left to do.
    for (int i = n - 1; i > 0; i--)
    {
        permuter(&T[0], &T[i]);

        entasser(T, i, 0);
    }
}

void afficherTableau(int T[], int n)
{
    for (int i = 0; i < n; i++)
    {
        printf("%d ", T[i]);
    }
    printf("\n");
}

int main()
{

    int T[] = {7, 3, 9, 2, 5, 1, 8, 4};
    int n = sizeof(T) / sizeof(T[0]);

    int A[n], B[n], C[n], D[n], E[n];

    // Copier le tableau initial
    for (int i = 0; i < n; i++)
    {
        A[i] = T[i];
        B[i] = T[i];
        C[i] = T[i];
        D[i] = T[i];
        E[i] = T[i];
    }

    printf("Tableau initial : ");
    afficherTableau(T, n);

    triBulle(A, n);
    printf("Tri Bulle       : ");
    afficherTableau(A, n);

    triGnome(B, n);
    printf("Tri Gnome       : ");
    afficherTableau(B, n);

    triRapide(C, 0, n - 1);
    printf("Tri Rapide      : ");
    afficherTableau(C, n);

    triDistribution(D, n);
    printf("Tri Distribution: ");
    afficherTableau(D, n);

    triTas(E, n);
    printf("Tri Tas         : ");
    afficherTableau(E, n);

    return 0;
}
