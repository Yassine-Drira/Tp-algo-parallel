# Cours MPI & Installation sous Windows

## 1. Vue d'ensemble du modèle MPI

**MPI** (*Message Passing Interface*) repose sur le modèle **SPMD** (*Single Program, Multiple Data*) pour les architectures à **mémoire distribuée** :
- Le même programme est lancé sur $P$ processus indépendants (`mpiexec -n P ...`).
- Chaque processus possède son propre espace mémoire privé (aucune variable globale n'est partagée).
- La coordination et l'échange de données se font exclusivement par **passages de messages** dans un **communicateur** (`MPI_COMM_WORLD`).

```mermaid
flowchart LR
    M["Programme C unique (SPMD)"] --> P0["Processus rang 0 (mémoire privée)"]
    M --> P1["Processus rang 1 (mémoire privée)"]
    M --> P2["Processus rang 2 (mémoire privée)"]
    M --> P3["Processus rang P-1 (mémoire privée)"]
    P0 <-->|"Messages MPI (MPI_COMM_WORLD)"| P1
    P1 <-->|"Messages MPI (MPI_COMM_WORLD)"| P2
    P2 <-->|"Messages MPI (MPI_COMM_WORLD)"| P3
```

---

## 2. Liste complète des commandes autorisées par le cours

Tout le code de ce dépôt utilise **exclusivement** les primitives enseignées dans [Cours MPI.pdf](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/00-cours-et-installation/Cours%20MPI.pdf) et les énoncés de TP :

| Catégorie | Symbole MPI | Rôle |
|---|---|---|
| **Cycle de vie** | `MPI_Init(&argc, &argv)` | Initialise l'environnement MPI |
| | `MPI_Finalize()` | Termine proprement l'environnement MPI |
| **Communicateur** | `MPI_COMM_WORLD` | Communicateur englobant tous les processus |
| | `MPI_Comm_size(comm, &size)` | Nombre total de processus $P$ |
| | `MPI_Comm_rank(comm, &rank)` | Rang du processus ($0 \le \text{rank} \le P - 1$) |
| **Point-à-point** | `MPI_Send(...)` | Envoi bloquant vers un destinataire |
| | `MPI_Recv(...)` | Réception bloquante depuis une source (`MPI_Status` / `MPI_STATUS_IGNORE`) |
| | `MPI_Sendrecv(...)` | Envoi et réception simultanés (évite les interblocages) |
| **Collectives** | `MPI_Barrier(comm)` | Synchronisation globale des processus |
| | `MPI_Bcast(...)` | Diffusion d'une même donnée de `root` vers tous |
| | `MPI_Scatter(...)` / `MPI_Scatterv(...)` | Découpage d'un tableau en tranches (égales ou variables) |
| | `MPI_Gather(...)` / `MPI_Gatherv(...)` | Collecte de tranches vers `root` (dans l'ordre des rangs) |
| | `MPI_Allgather(...)` | Collecte générale (`Gather` + `Bcast`) |
| | `MPI_Reduce(...)` | Réduction répartie vers `root` |
| | `MPI_Allreduce(...)` | Réduction répartie avec résultat sur tous |
| **Types de base** | `MPI_CHAR`, `MPI_SHORT`, `MPI_INT`, `MPI_LONG`, `MPI_UNSIGNED_*`, `MPI_FLOAT`, `MPI_DOUBLE`, `MPI_LONG_DOUBLE` | Types scalaires C natifs |
| **Opérations** | `MPI_SUM`, `MPI_PROD`, `MPI_MAX`, `MPI_MIN`, `MPI_MAXLOC`, `MPI_MINLOC`, `MPI_LAND`, `MPI_LOR`, `MPI_LXOR` | Opérateurs de réduction prédéfinis |

---

## 3. Compilation et exécution sous Windows (MS-MPI)

D'après [Installer MPI.pdf](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/00-cours-et-installation/Installer%20MPI.pdf), Microsoft MPI (**Redistributable** + **SDK**) fournit les en-têtes et la bibliothèque dans :
- Include : `C:\Program Files (x86)\Microsoft SDKs\MPI\Include`
- Lib x64 : `C:\Program Files (x86)\Microsoft SDKs\MPI\Lib\x64`

### Avec `gcc` (MinGW-w64, commande du cours)
```powershell
gcc hello_mpi.c -I "C:\Program Files (x86)\Microsoft SDKs\MPI\Include" -L "C:\Program Files (x86)\Microsoft SDKs\MPI\Lib\x64" -lmsmpi -o hello_mpi.exe
mpiexec -n 4 hello_mpi.exe
```

### Avec MSVC `cl.exe` (Visual Studio 2022 Developer Command Prompt x64)
```cmd
cl /nologo /W3 /I "C:\Program Files (x86)\Microsoft SDKs\MPI\Include" hello_mpi.c /Fe:hello_mpi.exe /link "C:\Program Files (x86)\Microsoft SDKs\MPI\Lib\x64\msmpi.lib"
mpiexec -n 4 hello_mpi.exe
```

### Résultat vérifié ([hello_mpi.c](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/00-cours-et-installation/hello_mpi.c))
```text
Hello from process 0 of 4
Hello from process 1 of 4
Hello from process 2 of 4
Hello from process 3 of 4
```

---

## 4. Ce que tu dois retenir & connaissances d'ingénieur

- **Règle d'or SPMD** : chaque ligne de code est exécutée par **tous** les processus ; on sépare les rôles avec `if (rank == 0)` (maître) vs les autres rangs.
- **Ordre d'affichage non déterministe** : les `printf` de différents processus arrivent dans un ordre quelconque sur `stdout` car ils s'exécutent en parallèle sur des processus OS distincts.
- **Toujours appairer `MPI_Init` et `MPI_Finalize`** : aucun appel MPI (sauf quelques exceptions standards) ne doit avoir lieu avant `MPI_Init` ni après `MPI_Finalize`.
- **Architecture x64 cohérente** : sous Windows, toujours lier `Lib\x64\msmpi.lib` avec un compilateur 64 bits (sinon erreur de linkage `LNK2019`).

