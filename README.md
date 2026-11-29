# TP Programmation Parallèle — MPI

Dépôt organisé pour les cours et TP MPI, strictement conforme aux contraintes pédagogiques ([constraints-to-be-respected.txt](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/constraints-to-be-respected.txt)) : **uniquement les primitives étudiées en cours**, code C simple et lisible, vérifications réelles via `mpiexec`, visuels et explications détaillées.

---

## Structure du dépôt

| Dossier | Contenu | Documentation |
|---|---|---|
| `00-cours-et-installation/` | [Cours MPI.pdf](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/00-cours-et-installation/Cours%20MPI.pdf), [Installer MPI.pdf](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/00-cours-et-installation/Installer%20MPI.pdf), [hello_mpi.c](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/00-cours-et-installation/hello_mpi.c) | [EXPLICATION.md](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/00-cours-et-installation/EXPLICATION.md) |
| `01-ex-send-recv/` | [ExSendRecv.pdf](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/01-ex-send-recv/ExSendRecv.pdf), [ex_send_recv.c](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/01-ex-send-recv/ex_send_recv.c) | [EXPLICATION.md](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/01-ex-send-recv/EXPLICATION.md) |
| `02-tp-scatterv-gatherv/` | [TP - Enonce  - MPI scatterV et GatherV.pdf](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/02-tp-scatterv-gatherv/TP%20-%20Enonce%20%20-%20MPI%20scatterV%20et%20GatherV.pdf), [tpScatter.c](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/02-tp-scatterv-gatherv/tpScatter.c), `visuals/` | [EXPLICATION.md](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/02-tp-scatterv-gatherv/EXPLICATION.md) |
| `03-tp-pmv/` | [TP MPI PMV.pdf](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/03-tp-pmv/TP%20MPI%20PMV.pdf), [pmv_lignes.c](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/03-tp-pmv/cas1_lignes/pmv_lignes.c), [pmv_colonnes.c](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/03-tp-pmv/cas2_colonnes/pmv_colonnes.c), [benchmark.py](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/03-tp-pmv/benchmark.py), `results/` | [EXPLICATION.md](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/03-tp-pmv/EXPLICATION.md) |

---

## Compilation rapide sous Windows (MS-MPI)

### Avec `gcc` (MinGW-w64)
```powershell
gcc <source.c> -I "C:\Program Files (x86)\Microsoft SDKs\MPI\Include" -L "C:\Program Files (x86)\Microsoft SDKs\MPI\Lib\x64" -lmsmpi -o <prog.exe>
mpiexec -n 4 <prog.exe>
```

### Avec Visual Studio (`cl.exe` x64)
```cmd
"C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
cl /nologo /W3 /I "C:\Program Files (x86)\Microsoft SDKs\MPI\Include" <source.c> /Fe:<prog.exe> /link "C:\Program Files (x86)\Microsoft SDKs\MPI\Lib\x64\msmpi.lib"
mpiexec -n 4 <prog.exe>
```

---

## Compétences MPI & connaissances d'ingénieur à retenir

1. **Modèle mémoire distribuée (SPMD)** : aucun partage implicite entre processus ; toute donnée vient soit d'un calcul local, soit d'un échange MPI explicite.
2. **Point-à-point vs Collectives** : privilégier `MPI_Bcast`, `MPI_Scatterv`, `MPI_Gatherv`, `MPI_Reduce` dès que tout `MPI_COMM_WORLD` participe (plus clair, moins sujet aux interblocages, optimisé en arbre par MPI).
3. **Équilibrage des charges quelconque** : `base = N / P`, `reste = N % P`, `counts[i] = base + (i < reste ? 1 : 0)` fonctionne pour **tout** $N$ et **tout** $P$ (y compris $N < P$).
4. **Performance réelle (Loi d'Amdahl & localité)** : paralléliser ne garantit pas $S > 1$ si le coût de distribution des données (`Scatterv`) domine le temps de calcul ; toujours mesurer, tracer les courbes et comparer au séquentiel.

