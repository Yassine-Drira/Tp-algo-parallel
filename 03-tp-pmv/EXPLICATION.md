# TP MPI — Produit Matrice-Vecteur ($Y = A \times X$)

Référence : [TP MPI PMV.pdf](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/03-tp-pmv/TP%20MPI%20PMV.pdf)
- Cas 1 (blocs de lignes) : [pmv_lignes.c](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/03-tp-pmv/cas1_lignes/pmv_lignes.c)
- Cas 2 (blocs de colonnes) : [pmv_colonnes.c](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/03-tp-pmv/cas2_colonnes/pmv_colonnes.c)
- Script de benchmark : [benchmark.py](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/03-tp-pmv/benchmark.py) | Données CSV : [benchmark_results.csv](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/03-tp-pmv/results/benchmark_results.csv)

---

## 1. Principe comparatif : Cas 1 (Lignes) vs Cas 2 (Colonnes)

![Comparaison Cas 1 Lignes vs Cas 2 Colonnes](results/pmv_row_vs_col.png)

| Critère | Cas 1 : Blocs de lignes ([pmv_lignes.c](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/03-tp-pmv/cas1_lignes/pmv_lignes.c)) | Cas 2 : Blocs de colonnes ([pmv_colonnes.c](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/03-tp-pmv/cas2_colonnes/pmv_colonnes.c)) |
|---|---|---|
| **Distribution de $X$** | `MPI_Bcast(X, N, ...)` vers tous les rangs | `MPI_Bcast(X, N, ...)` vers tous les rangs |
| **Distribution de $A$** | `MPI_Scatterv(A, ...)` (`rows * N` entiers contigus en 1 appel) | `N` appels `MPI_Scatterv(A + i*N, ...)` (ligne par ligne, sans transposer) |
| **Calcul local** | `local_Y[i]` = produit scalaire ligne $i$ par $X$ | `local_Y[i]` = somme partielle sur `local_cols` colonnes de la ligne $i$ |
| **Assemblage de $Y$** | `MPI_Gatherv(local_Y, ...)` (tranches disjointes) | `MPI_Reduce(local_Y, Y_par, N, ..., MPI_SUM, 0)` |
| **Volume assemblé** | $N$ entiers au total (1 fois $Y$) | $P \times N$ entiers réduits vers rang 0 |
| **Validité pour tout $P$** | Oui ($\text{base} = N/P$, `+1` sur `reste` premiers rangs) | Oui ($\text{base} = N/P$, `+1` sur `reste` premiers rangs) |

```mermaid
flowchart LR
    subgraph Cas1["Cas 1 : Blocs de lignes"]
        A1["P0 : A (row-major) + X"] -->|"Bcast(X) + Scatterv(A)"| W1["Chaque rang : local_rows lignes"]
        W1 -->|"Calcul local_Y[local_rows]"| G1["MPI_Gatherv -> Y_par sur P0"]
    end
    subgraph Cas2["Cas 2 : Blocs de colonnes (sans transposition)"]
        A2["P0 : A (row-major) + X"] -->|"Bcast(X) + N x Scatterv(A+i*N)"| W2["Chaque rang : local_A[N x local_cols]"]
        W2 -->|"Somme partielle local_Y[N]"| R2["MPI_Reduce(MPI_SUM) -> Y_par sur P0"]
    end
```

### Pourquoi ne pas transposer $A$ dans le Cas 2 ?
- En C, une matrice 2D stockée par lignes (`row-major`) a ses **lignes** contiguës en mémoire, pas ses **colonnes**.
- Transposer $A$ en $A^T$ avant le chronomètre masquerait le coût réel d'une découpe par colonnes sur une matrice stockée par lignes.
- Sans transposition ni type dérivé hors cours, on distribue chaque ligne `i` via `MPI_Scatterv(A + i * N, col_counts, col_displs, ...)` : dans une même ligne, les `col_counts[r]` éléments d'un bloc de colonnes sont contigus.
- Cette approche simple montre honnêtement pourquoi le **Cas 1 (lignes)** est meilleur en C : 1 seul `MPI_Scatterv` + `MPI_Gatherv` ($N$ entiers) contre $N$ appels `MPI_Scatterv` + `MPI_Reduce` ($P \times N$ entiers).

---

## 2. Compilation et vérification

### Compilation
- **Cas 1 (GCC)** : `gcc pmv_lignes.c -I "C:\Program Files (x86)\Microsoft SDKs\MPI\Include" -L "C:\Program Files (x86)\Microsoft SDKs\MPI\Lib\x64" -lmsmpi -o pmv_lignes.exe`
- **Cas 2 (GCC)** : `gcc pmv_colonnes.c -I "C:\Program Files (x86)\Microsoft SDKs\MPI\Include" -L "C:\Program Files (x86)\Microsoft SDKs\MPI\Lib\x64" -lmsmpi -o pmv_colonnes.exe`
- **MSVC** : `cl /nologo /W3 /I "C:\Program Files (x86)\Microsoft SDKs\MPI\Include" <fichier.c> /Fe:<fichier.exe> /link "C:\Program Files (x86)\Microsoft SDKs\MPI\Lib\x64\msmpi.lib"`

### Vérifications fonctionnelles (cas limites $P \nmid N$ et $N < P$)
```text
mpiexec -n 3 pmv_lignes.exe 10   -> Cas 1 (Lignes)   | N=10 | P=3 | ... | Verification=OK
mpiexec -n 3 pmv_colonnes.exe 10 -> Cas 2 (Colonnes) | N=10 | P=3 | ... | Verification=OK
mpiexec -n 4 pmv_lignes.exe 17   -> Cas 1 (Lignes)   | N=17 | P=4 | ... | Verification=OK
mpiexec -n 4 pmv_colonnes.exe 17 -> Cas 2 (Colonnes) | N=17 | P=4 | ... | Verification=OK
mpiexec -n 5 pmv_lignes.exe 3    -> Cas 1 (Lignes)   | N=3  | P=5 | ... | Verification=OK
mpiexec -n 5 pmv_colonnes.exe 3  -> Cas 2 (Colonnes) | N=3  | P=5 | ... | Verification=OK
```

---

## 3. Courbes d'accélération mesurées (données réelles)

Mesures obtenues sur cette machine (Intel Core i7-13650HX, MS-MPI, médiane de 3 exécutions par point avec `clock()` et `MPI_Barrier`, source : [benchmark_results.csv](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/03-tp-pmv/results/benchmark_results.csv)).

### A. Accélération en fonction de $N$ ($P = 4$ fixé)

![Accélération en fonction de N](results/speedup_vs_N.png)

| $N$ | Cas 1 $T_{seq}$ (s) | Cas 1 $T_{par}$ (s) | Cas 1 Speedup | Cas 2 $T_{seq}$ (s) | Cas 2 $T_{par}$ (s) | Cas 2 Speedup |
|---:|---:|---:|---:|---:|---:|---:|
| 2000 | 0.003 | 0.005 | 0.600 | 0.004 | 0.005 | 0.800 |
| 4000 | 0.015 | 0.018 | 0.833 | 0.014 | 0.019 | 0.737 |
| 6000 | 0.034 | 0.039 | 0.872 | 0.033 | 0.043 | 0.767 |
| 8000 | 0.058 | 0.070 | 0.829 | 0.061 | 0.074 | 0.824 |
| 10000 | 0.090 | 0.107 | 0.841 | 0.097 | 0.116 | 0.836 |
| 12000 | 0.136 | 0.159 | 0.855 | 0.136 | 0.164 | 0.829 |

### B. Accélération en fonction de $P$ ($N = 10000$ fixé)

![Accélération en fonction de P](results/speedup_vs_P.png)

| $P$ | Cas 1 $T_{seq}$ (s) | Cas 1 $T_{par}$ (s) | Cas 1 Speedup | Cas 2 $T_{seq}$ (s) | Cas 2 $T_{par}$ (s) | Cas 2 Speedup |
|---:|---:|---:|---:|---:|---:|---:|
| 1 | 0.089 | 0.171 | 0.520 | 0.097 | 0.197 | 0.492 |
| 2 | 0.091 | 0.131 | 0.695 | 0.096 | 0.142 | 0.676 |
| 3 | 0.090 | 0.115 | 0.783 | 0.091 | 0.128 | 0.711 |
| 4 | 0.093 | 0.108 | 0.861 | 0.097 | 0.121 | 0.802 |
| 6 | 0.095 | 0.107 | 0.888 | 0.095 | 0.107 | 0.888 |
| 8 | 0.094 | 0.103 | 0.913 | 0.094 | 0.105 | 0.895 |

### Analyse honnête des résultats (pourquoi $S < 1$ sur une seule machine ?)
1. **Ratio calcul / communication défavorable pour PMV** : le produit matrice-vecteur effectue $O(N^2)$ opérations pour $O(N^2)$ données envoyées via `MPI_Scatterv(A)`! Chaque entier transféré ne subit qu'une multiplication et une addition (intensité arithmétique très faible, opération *memory-bound* / *communication-bound*).
2. **Coût du `Scatterv` complet depuis le rang 0** : à $P = 1$ ($N=10000$, soit $400\text{ Mo}$ pour `A`), $T_{par} \approx 0.17\text{ s}$ contre $T_{seq} \approx 0.09\text{ s}$ uniquement à cause de la copie mémoire/MPI dans `Scatterv`. Quand $P$ passe de $1$ à $8$, $T_{par}$ baisse nettement ($0.171\text{ s} \to 0.103\text{ s}$), montrant que le **calcul** parallélisé accélère bien, mais la **distribution** d'une matrice de $400\text{ Mo}$ reste le goulot d'étranglement sur un seul nœud (Loi d'Amdahl + bande passante mémoire partagée).
3. **Cas 1 légèrement devant Cas 2** : `MPI_Gatherv` ne collecte que $N$ entiers au total, tandis que `MPI_Reduce` doit réduire et additionner $P$ vecteurs de taille $N$.

> **Note sur la mesure du temps** : comme `MPI_Wtime()` ne figure pas dans les slides du cours, on utilise `clock()` (`<time.h>`) encadré par `MPI_Barrier(MPI_COMM_WORLD)`. Sur Windows, `clock()` mesure le temps écoulé à la milliseconde (`CLOCKS_PER_SEC == 1000`), d'où le choix de $N \ge 2000$ ($N=10000$ pour la courbe en $P$) afin d'avoir des durées significatives (> 90 ms).

---

## 4. Ce que tu dois retenir & connaissances d'ingénieur

- **Complexité vs Volume de communication** : un algorithme en $O(N^2)$ comme $A \times X$ qui distribue $N^2$ données depuis un maître a un ratio calcul/communication constant en $O(1)$ ; c'est pourquoi en vrai HPC on génère souvent les blocs localement (ou on réutilise $A$ sur plusieurs itérations) au lieu de la distribuer à chaque fois.
- **Loi d'Amdahl en pratique** : dès qu'une étape séquentielle ou de communication centrale (`Scatterv` depuis `rank 0`) prend autant de temps que le calcul séquentiel, le speedup plafond s'effondre même quand $P$ augmente.
- **Contiguïté mémoire** : en C, `row-major` favorise la partition par lignes (`1` seul `Scatterv`) ; pour une partition par colonnes sans transposition ni types dérivés MPI, on doit appeler `Scatterv` ligne par ligne (`N` appels), ce qui rend le Cas 2 nettement plus coûteux en latence de communication.
- **Toujours vérifier contre le séquentiel** : comparer `Y_par[i] == Y_seq[i]` sur des cas non divisibles ($N=10, P=3$ ; $N=17, P=4$) et $N < P$ ($N=3, P=5$) attrape immédiatement les erreurs de `counts`/`displs` ou d'initialisation de `local_Y` à `0`.

