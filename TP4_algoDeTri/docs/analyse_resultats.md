# Rapport expérimental — algorithmes de tri (TP4)

## 1. Ordinateur utilisé et durée des essais

Les mesures ont été réalisées sur mon ordinateur portable :

| Composant | Caractéristique |
|---|---|
| Processeur | Intel Core i5-8365U, 1,60 GHz |
| Cœurs / processeurs logiques | 4 / 8 |
| Mémoire vive | 7,81 GiB |
| Système | Windows 11 Pro |

Le temps total pour exécuter les essais sur l'ensemble des données, de `N = 1 000` à `N = 2 048 000`, a été d'environ **12 à 14 heures**. Il s'agit du temps global observé pour les différentes exécutions, et non de la somme des seuls temps de tri inscrits dans les CSV.

Les résultats caractérisent cette machine et ces conditions d'exécution. Ils ne constituent pas une mesure universelle des performances des algorithmes.

## 2. Données et déroulement des tests

Les essais portent sur **48 fichiers** : 16 tailles et trois formes de tableau pour chaque taille.

- `tree` : tableau déjà trié;
- `inverse` : tableau trié en ordre inverse;
- `random` : tableau dans un ordre aléatoire.

Les données étaient déjà disponibles; mon travail consistait à lancer les algorithmes et à relever leurs temps.

### Exécution en deux étapes

1. **Mode 1 — tailles plus légères.** Les cinq algorithmes ont été exécutés jusqu'à `N = 100 000`. Pour les tailles supérieures, le tri à bulle et le tri gnome ont été ignorés, ainsi que le tri rapide sur les tableaux déjà trié et inversé. Le tri rapide sur les tableaux aléatoires, le tri par distribution et le tri par tas ont continué.
2. **Mode 4 — grandes tailles restantes.** J'ai ensuite lancé séparément les tailles supérieures à `100 000`, jusqu'à `2 048 000`. Les résultats ont été enregistrés dans des CSV distincts afin de conserver ceux du Mode 1.

Cette organisation permettait d'obtenir rapidement des mesures sur les tailles légères, puis de consacrer une exécution séparée aux mesures plus longues. Les temps détaillés par algorithme, taille et cas sont enregistrés dans les CSV.

Le chronomètre mesure l'appel au tri; le chargement du fichier, la copie du tableau et la vérification du résultat sont hors de cet intervalle. Les grands temps des tris quadratiques n'ont généralement été mesurés qu'une seule fois.

## 3. Graphiques et observations

Chaque graphique compare les cinq algorithmes pour une forme de tableau. Les deux axes sont logarithmiques et le temps est exprimé en millisecondes. Cette échelle permet de voir simultanément des temps qui varient de quelques microsecondes à plusieurs heures.

### Résultats à `N = 2 048 000`

| Cas | Tri à bulle | Tri gnome | Tri rapide | Tri distribution | Tri par tas |
|---|---:|---:|---:|---:|---:|
| Déjà trié | 37 min 34 s | 5,1 ms | 40 min 7 s | 121 ms | 123 ms |
| Inversé | 45 min 55 s | 5 h 30 min 41 s | 35 min 6 s | 115 ms | 122 ms |
| Aléatoire | 1 h 26 min 32 s | 1 h 38 min 9 s | 169 ms | 112 ms | 291 ms |

### Remarques sur les courbes

- **Tableau déjà trié :** le tri gnome est très rapide, car il avance sans devoir revenir en arrière. Le tri à bulle reste lent, car cette implémentation continue ses parcours même quand les éléments sont déjà dans l'ordre. Le tri rapide est également lent : son pivot est le dernier élément, ce qui produit des partitions très déséquilibrées sur cette entrée.
- **Tableau inversé :** c'est le cas le plus défavorable au tri gnome dans les mesures : environ **5 h 30** à `N = 2 048 000`. Le tri rapide rencontre lui aussi son mauvais cas à cause du pivot choisi. Les tris par distribution et par tas restent autour d'un dixième de seconde.
- **Tableau aléatoire :** les tris à bulle et gnome prennent encore plus d'une heure à la plus grande taille. Le tri rapide est beaucoup plus efficace sur cette entrée (**169 ms**), tandis que les tris par distribution et par tas restent sous **0,3 s**.

Les courbes illustrent ainsi que la forme des données influence fortement le tri gnome et le tri rapide avec cette implémentation. Les tris par distribution et par tas sont plus réguliers sur les trois cas; le tri par tas est toutefois plus lent sur le cas aléatoire que sur les deux tableaux ordonnés.

### Graphiques

#### Tableau déjà trié

![Comparaison des algorithmes sur un tableau déjà trié](./graphique_cas_trie.svg)

#### Tableau trié en ordre inverse

![Comparaison des algorithmes sur un tableau inversé](./graphique_cas_inverse.svg)

#### Tableau aléatoire

![Comparaison des algorithmes sur un tableau aléatoire](./graphique_cas_aleatoire.svg)

## Limites de l'expérience

- Les temps ont été relevés sur un seul ordinateur; ils peuvent varier selon le processeur, la mémoire, l'alimentation, la température et les autres activités du système.
- Les mesures des tris très longs ont peu de répétitions. Les petites valeurs en microsecondes sont également sensibles aux variations de mesure.
- Le tri rapide utilise le dernier élément comme pivot. Son comportement défavorable sur les tableaux triés et inversés est propre à ce choix d'implémentation et ne représente pas tous les tris rapides.

## Régénérer les graphiques

Depuis la racine du dépôt, exécuter :

```powershell
python .\TP4_algoDeTri\docs\generer_graphiques.py
```

Le script combine les résultats du Mode 1 pour `N <= 100 000` et ceux du Mode 4 pour les tailles supérieures, puis produit les trois graphiques SVG.
