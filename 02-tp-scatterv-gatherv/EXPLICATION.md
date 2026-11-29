# TP MPI — Communications Collectives sur un Grand Tableau (`Scatterv` & `Gatherv`)

Référence : [TP - Enonce  - MPI scatterV et GatherV.pdf](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/02-tp-scatterv-gatherv/TP%20-%20Enonce%20%20-%20MPI%20scatterV%20et%20GatherV.pdf) | Solution : [tpScatter.c](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/02-tp-scatterv-gatherv/tpScatter.c)

---

## 1. Architecture des 5 étapes collectives

![Flux TP Scatterv et Gatherv](visuals/scatterv_gatherv_flow.png)

```mermaid
flowchart TB
    R0["Rank 0 : A = [1..N], facteur"] -->|"1. MPI_Scatterv(counts, displs)"| W["Chaque rang : local[local_n]"]
    R0 -->|"2. MPI_Bcast(&facteur, 1)"| W
    W -->|"3. Traitement local"| L["local[i] *= facteur ; local_sum += local[i]"]
    L -->|"4. MPI_Gatherv(counts, displs)"| RES["Rank 0 : res[0..N-1]"]
    L -->|"5. MPI_Reduce(MPI_SUM)"| SUM["Rank 0 : global_sum"]
```

---

## 2. Équilibrage des charges (et correction d'une coquille de l'énoncé)

Pour répartir $N$ éléments sur $P$ processus de façon équilibrée lorsque $N$ n'est pas divisible par $P$ :

$$\text{base} = \lfloor N / P \rfloor, \qquad \text{reste} = N \bmod P$$

$$\text{counts}[i] = \begin{cases} \text{base} + 1 & \text{si } i < \text{reste} \\ \text{base} & \text{si } i \ge \text{reste} \end{cases}, \qquad \text{displs}[i] = \sum_{k=0}^{i-1} \text{counts}[k]$$

> **Note sur l'énoncé PDF** : la phrase *"les `reste` premiers process reçoivent `(N/p + reste)` éléments"* contient une coquille (`+ reste` au lieu de `+ 1`). Avec `+ reste`, pour $N=10, P=4$ ($\text{base}=2, \text{reste}=2$), la somme des tranches ferait $(2+2) + (2+2) + 2 + 2 = 12 \neq 10$ ! En ajoutant `+ 1` aux `reste` premiers processus, on obtient `counts = [3, 3, 2, 2]` et `displs = [0, 3, 6, 8]`, dont la somme vaut bien $3 + 3 + 2 + 2 = 10$.

---

## 3. Compilation et exécution vérifiées

### Compilation
- **GCC** : `gcc tpScatter.c -I "C:\Program Files (x86)\Microsoft SDKs\MPI\Include" -L "C:\Program Files (x86)\Microsoft SDKs\MPI\Lib\x64" -lmsmpi -o tpScatter.exe`
- **MSVC** : `cl /nologo /W3 /I "C:\Program Files (x86)\Microsoft SDKs\MPI\Include" tpScatter.c /Fe:tpScatter.exe /link "C:\Program Files (x86)\Microsoft SDKs\MPI\Lib\x64\msmpi.lib"`

### Sorties réelles observées
- `mpiexec -n 4 tpScatter.exe 10` (facteur par défaut = `2`) :
```text
N=10 | P=4 | facteur=2
Resultat : [2, 4, 6, 8, 10, 12, 14, 16, 18, 20]
Somme globale : 110
```
- `mpiexec -n 4 tpScatter.exe 10 4` :
```text
N=10 | P=4 | facteur=4
Resultat : [4, 8, 12, 16, 20, 24, 28, 32, 36, 40]
Somme globale : 220
```
- Cas limite $N < P$ (`mpiexec -n 5 tpScatter.exe 3 2`) :
```text
N=3 | P=5 | facteur=2
Resultat : [2, 4, 6]
Somme globale : 12
```

---

## 4. Ce que tu dois retenir & connaissances d'ingénieur

- **`MPI_Scatter` vs `MPI_Scatterv`** : `MPI_Scatter` exige que $N$ soit un multiple exact de $P$. Dès que $N \bmod P \neq 0$, il faut utiliser `MPI_Scatterv` (et `MPI_Gatherv`) avec les tableaux `counts` et `displs`.
- **Sécurité d'allocation quand $N < P$** : certains rangs reçoivent `local_n = 0` éléments (`malloc(0)` peut renvoyer `NULL` selon l'implémentation C). Allouer `local_n > 0 ? local_n : 1` garantit un pointeur valide tout en passant `count = 0` à MPI.
- **Équilibrage à 1 élément près** : la différence maximale de charge entre deux processus est au plus de $1$ élément, minimisant le temps d'attente à la barrière implicite de `Gatherv` et `Reduce`.
- **Collectives = tous les rangs doivent appeler** : même si `A` et `res` ne sont alloués que sur le rang 0 (`NULL` ailleurs), **tous** les processus du communicateur doivent appeler `MPI_Scatterv`, `MPI_Bcast`, `MPI_Gatherv` et `MPI_Reduce` dans le même ordre.

