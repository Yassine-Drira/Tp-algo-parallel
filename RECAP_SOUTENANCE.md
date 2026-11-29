# Récap Soutenance MPI — TP 02 (`Scatterv`/`Gatherv`) & TP 03 (`PMV`)

Guide visuel et opérationnel centré sur la **logique MPI**, les **paramètres exacts** et les **questions de soutenance**.

---

## 1. Vue d'ensemble des primitives MPI utilisées

| Fonction MPI | Rôle | Qui envoie / reçoit ? | Utilisée dans |
|---|---|---|---|
| `MPI_Init` / `MPI_Finalize` | Démarre / ferme l'environnement MPI | Tous les rangs | TP02, TP03 |
| `MPI_Comm_size` / `MPI_Comm_rank` | Lit $P$ (`size`) et l'ID du processus (`rank`) | Tous les rangs | TP02, TP03 |
| `MPI_Bcast` | Copie la **même** donnée du `root` vers tous | `root` $\to$ Tous | TP02 (`facteur`), TP03 (`N`, `X`) |
| `MPI_Scatterv` | Découpe un tableau en tranches **inégales** | `root` $\to$ Tous | TP02 (`A`), TP03 (`A` / `AT`) |
| `MPI_Gatherv` | Réassemble des tranches **inégales** sur `root` | Tous $\to$ `root` | TP02 (`res`), TP03 Cas 1 (`Y_par`) |
| `MPI_Reduce` | Agrège (ex. `MPI_SUM`) les valeurs de tous sur `root` | Tous $\to$ `root` | TP02 (`local_sum`), TP03 Cas 2 (`local_Y`) |
| `MPI_Barrier` / `MPI_Wtime` | Synchronise les rangs / chronomètre haute précision | Tous | TP03 (mesure `T_par` / `T_seq`) |

> **Règle d'or SPMD** : chaque ligne du code C est exécutée par **tous** les $P$ processus en même temps ; les collectives (`Bcast`, `Scatterv`, `Gatherv`, `Reduce`, `Barrier`) doivent être appelées par **tous** les rangs de `MPI_COMM_WORLD`, même si `sendbuf` / `recvbuf` vaut `NULL` sur `rank != 0`.

---

## 2. TP 02 — Collectives sur un Tableau ([tpScatter.c](02-tp-scatterv-gatherv/tpScatter.c))

### Flux MPI pas à pas

![Flux TP02](02-tp-scatterv-gatherv/visuals/scatterv_gatherv_flow.png)

```mermaid
sequenceDiagram
    participant R0 as "Rank 0 (Maitre)"
    participant Rk as "Rangs 0..P-1 (Tous)"
    Note over R0: "Alloue A[N], res[N], init A=[1..N]"
    Note over Rk: "Calcule counts[i] et displs[i]"
    R0->>Rk: "MPI_Scatterv(A, counts, displs -> local[local_n])"
    R0->>Rk: "MPI_Bcast(&facteur, 1, MPI_INT, 0)"
    Note over Rk: "local[i] *= facteur ; local_sum += local[i]"
    Rk->>R0: "MPI_Gatherv(local, local_n -> res, counts, displs)"
    Rk->>R0: "MPI_Reduce(&local_sum -> &global_sum, MPI_SUM, 0)"
```

### Équilibrage de charge (`counts` & `displs`) — Exemple concret : $N = 10, P = 4$

$$\text{base} = \lfloor 10/4 \rfloor = 2, \qquad \text{reste} = 10 \bmod 4 = 2$$

| Rang $i$ | Condition `i < reste` | `counts[i]` | `displs[i]` | Tranche reçue de `A` | Après `* 2` | `local_sum` |
|---:|:---:|---:|---:|---|---|---:|
| `0` | `0 < 2` (vrai $\to +1$) | `3` | `0` | `[1, 2, 3]` | `[2, 4, 6]` | `12` |
| `1` | `1 < 2` (vrai $\to +1$) | `3` | `3` | `[4, 5, 6]` | `[8, 10, 12]` | `30` |
| `2` | `2 < 2` (faux) | `2` | `6` | `[7, 8]` | `[14, 16]` | `30` |
| `3` | `3 < 2` (faux) | `2` | `8` | `[9, 10]` | `[18, 20]` | `38` |
| **Total** | | **10** | | | `res` = `[2..20]` | **`global_sum = 110`** |

### Décryptage des appels et paramètres dans `tpScatter.c`

1. **`MPI_Scatterv(A, counts, displs, MPI_INT, local, local_n, MPI_INT, 0, MPI_COMM_WORLD)`**
   * `A` (`sendbuf`) : tableau source complet (significatif **uniquement** sur `rank == 0`, `NULL` ailleurs).
   * `counts` (`sendcounts`) : tableau de taille $P$, `counts[i]` = nombre d'éléments envoyés au rang `i`.
   * `displs` (`displs`) : décalage en **éléments** dans `A` où commence la tranche du rang `i`.
   * `MPI_INT` (`sendtype`) : type de chaque élément envoyé.
   * `local` (`recvbuf`) : buffer privé de réception sur chaque rang.
   * `local_n` (`recvcount`) : `counts[rank]`, nombre exact d'éléments reçus par **ce** rang.
   * `MPI_INT` (`recvtype`), `0` (`root`), `MPI_COMM_WORLD` (`comm`).

2. **`MPI_Bcast(&facteur, 1, MPI_INT, 0, MPI_COMM_WORLD)`**
   * `facteur` n'est lu depuis `argv[2]` que sur `rank == 0` ; `Bcast` écrase `&facteur` sur tous les autres rangs avec la valeur du rang `0`.

3. **`MPI_Gatherv(local, local_n, MPI_INT, res, counts, displs, MPI_INT, 0, MPI_COMM_WORLD)`**
   * Symétrique inverse de `Scatterv` : chaque rang envoie `local` (`local_n` entiers), le rang `0` range chaque tranche dans `res` à l'offset `displs[i]`.

4. **`MPI_Reduce(&local_sum, &global_sum, 1, MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD)`**
   * Additionne (`MPI_SUM`) les `1` entier `local_sum` de chaque rang et place la somme totale dans `global_sum` **uniquement sur `rank == 0`**.

---

## 3. TP 03 — Produit Matrice-Vecteur $Y = A \times X$

![Comparaison Cas 1 vs Cas 2](03-tp-pmv/results/pmv_row_vs_col.png)

### Étape commune avant le calcul (`rank == 0` $\to$ tous)

```c
if (rank == 0) N = (argc > 1) ? atoi(argv[1]) : 1000;
MPI_Bcast(&N, 1, MPI_INT, 0, MPI_COMM_WORLD);
```
* **Pourquoi `Bcast(&N)` ?** Seul le rang 0 lit la taille `N` (selon le patron maître), puis tous les rangs en ont besoin pour allouer `X[N]`, calculer `counts`/`displs` et dimensionner `local_A` / `local_AT` / `local_Y`.

---

### Cas 1 : Blocs de lignes ([pmv_lignes.c](03-tp-pmv/cas1_lignes/pmv_lignes.c))

```mermaid
flowchart LR
    R0["Rank 0 : A(NxN), X(N)"] -->|"MPI_Bcast(X, N)"| ALL["Tous : copie complete de X"]
    R0 -->|"MPI_Scatterv(A, rows*N)"| LOC["Chaque rang : local_A[local_rows x N]"]
    ALL --> COMP["local_Y[i] = sum_j local_A[i,j] * X[j]"]
    LOC --> COMP
    COMP -->|"MPI_Gatherv(local_Y, rows)"| Y["Rank 0 : Y_par[0..N-1]"]
```

* **Pourquoi deux paires `counts`/`displs` ?**
  * Pour `A` (`sendcounts[i] = rows * N`, `senddispls[i] = offset * N`) : chaque ligne contient `N` entiers contigus en mémoire (*row-major*).
  * Pour `Y` (`recvcounts[i] = rows`, `recvdispls[i] = offset`) : chaque ligne produit **1** scalaire dans `local_Y[local_rows]`.
* **Calcul local** : chaque rang calcule des **composantes finales disjointes** de $Y$ ; `MPI_Gatherv` les concatène dans `Y_par`.

---

### Cas 2 : Blocs de colonnes ([pmv_colonnes.c](03-tp-pmv/cas2_colonnes/pmv_colonnes.c))

```mermaid
flowchart LR
    R0["Rank 0 : transpose A -> AT(NxN)"] -->|"MPI_Scatterv(AT, cols*N)"| LOC["Chaque rang : local_AT[local_cols x N]"]
    R02["Rank 0 : X(N)"] -->|"MPI_Bcast(X, N)"| ALL["Tous : copie complete de X"]
    LOC --> COMP["local_Y[0..N-1] += col_j * X[col_start+j]"]
    ALL --> COMP
    COMP -->|"MPI_Reduce(local_Y -> Y_par, MPI_SUM, 0)"| Y["Rank 0 : Y_par = sum(local_Y)"]
```

* **Pourquoi transposer `A` en `AT` sur le rang 0 ?**
  * En C (*row-major*), une colonne `A[*][j]` est **non contiguë** en mémoire (saut de `N` entiers).
  * Stocker `AT[j * N + i] = A[i * N + j]` rend chaque bloc de `cols` colonnes **contigu** (`cols * N` entiers), ce qui permet un seul `MPI_Scatterv` sans type dérivé MPI (`MPI_Type_vector` hors cours) et rend la boucle interne séquentielle en cache.
* **Pourquoi `calloc(N, sizeof(int))` et `MPI_Reduce` ?**
  * Chaque rang ne possède que quelques colonnes : il calcule un **vecteur partiel complet de taille $N$** (`local_Y[0..N-1]`), initialisé à `0` par `calloc`.
  * Chaque rang contribue à **toutes** les lignes de $Y$ : il faut donc **additionner** les vecteurs partiels via `MPI_Reduce(local_Y, Y_par, N, MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD)` (et non `Gatherv`).

---

### Comparaison synthétique & résultats mesurés (`MPI_Wtime`)

| Critère | Cas 1 (Lignes) | Cas 2 (Colonnes) |
|---|---|---|
| Contiguïté en C | Native (*row-major*) | Via transposition `AT` sur `rank 0` |
| Mémoire sur `rank 0` | `A` ($N^2$) | `A` + `AT` ($2 N^2$) |
| Distribution | `Bcast(X)` + `Scatterv(A)` | `Bcast(X)` + `Scatterv(AT)` |
| Assemblage | `MPI_Gatherv` ($N$ entiers au total) | `MPI_Reduce(MPI_SUM)` ($P \times N$ entiers réduits) |
| Chronométrage | `MPI_Barrier` + `MPI_Wtime()` | `MPI_Barrier` + `MPI_Wtime()` |

![Speedup selon N](03-tp-pmv/results/speedup_vs_N.png)
![Speedup selon P](03-tp-pmv/results/speedup_vs_P.png)

* **Pourquoi `Speedup < 1` (`0.28`–`0.39`) ?** `T_par` inclut `MPI_Scatterv(A)` ($N^2$ entiers transférés depuis `rank 0`) pour seulement $N^2$ opérations (ratio calcul/communication $O(1)$). Sur une seule machine, la copie IPC + bande passante RAM domine (Loi d'Amdahl) : `Cas1` reste légèrement devant `Cas2` car `Gatherv` transfère $N$ entiers contre $P \times N$ pour `Reduce`.

---

## 4. Questions probables du prof en soutenance (Réponses courtes)

1. **Pourquoi `MPI_Scatterv` / `MPI_Gatherv` au lieu de `MPI_Scatter` / `MPI_Gather` ?**
   `Scatter`/`Gather` imposent des tranches **identiques** ($P \mid N$). Les versions `v` (*vector*) prennent `counts[]` et `displs[]`, ce qui marche pour **tout $N$ et tout $P$** (y compris $P \nmid N$ et $N < P$).
2. **Que se passe-t-il si $N < P$ (ex. $N=3, P=5$) ?**
   Les rangs $0, 1, 2$ ont `counts = 1`, les rangs $3, 4$ ont `counts = 0`. On alloue `(local_n > 0 ? local_n : 1)` pour éviter `malloc(0)` $\to$ `NULL`, tout en passant `count = 0` à MPI.
3. **Pourquoi `A = NULL` sur les rangs `!= 0` ne fait pas planter `MPI_Scatterv` ?**
   Selon la norme MPI, `sendbuf`, `sendcounts` et `displs` dans `Scatterv` (et `recvbuf`, `recvcounts`, `displs` dans `Gatherv`) ne sont lus **que** par le processus `root` (`0`).
4. **Comment fonctionne `MPI_Reduce` sur les vecteurs dans le Cas 2 ?**
   Avec `count = N`, `MPI_Reduce` effectue la somme **élément par élément** : `Y_par[i] = sum_{rank=0..P-1} local_Y[i]` pour chaque $i \in [0, N-1]$.
5. **Pourquoi encadrer `MPI_Wtime()` par `MPI_Barrier(MPI_COMM_WORLD)` ?**
   Sans `MPI_Barrier`, un rang rapide peut démarrer ou finir son chrono avant les autres ; la barrière garantit que `t1 - t0` sur le rang 0 mesure la durée parallèle globale jusqu'au dernier processus.
6. **Comment vérifiez-vous que le calcul parallèle est juste ?**
   Le rang 0 exécute aussi le produit séquentiel `Y_seq` et vérifie `Y_par[i] == Y_seq[i]` pour tout `i` (`Verification=OK`).
