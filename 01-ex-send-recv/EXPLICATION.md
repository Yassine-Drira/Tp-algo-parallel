# Exercice : Communications Point-à-Point (`MPI_Send` / `MPI_Recv`)

Référence : [ExSendRecv.pdf](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/01-ex-send-recv/ExSendRecv.pdf) | Solution : [ex_send_recv.c](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/01-ex-send-recv/ex_send_recv.c)

---

## 1. Principe et diagramme de séquence

Le processus maître (`rank == 0`) envoie une chaîne de 50 `MPI_CHAR` aux processus `1` et `2` avec `MPI_Send`. Les processus `1` et `2` reçoivent ce message avec `MPI_Recv`. Les autres rangs (`rank >= 3`, s'il y en a) n'effectuent aucune communication. Si `size < 3`, tous les processus quittent proprement après `MPI_Finalize()`.

```mermaid
sequenceDiagram
    participant P0 as Processus 0 (Émetteur)
    participant P1 as Processus 1 (Récepteur)
    participant P2 as Processus 2 (Récepteur)
    participant P3 as Processus >= 3 (Inactif)

    Note over P0,P3: Vérification : size >= 3
    P0->>P1: MPI_Send(message, 50, MPI_CHAR, dest=1, tag=0)
    P0->>P2: MPI_Send(message, 50, MPI_CHAR, dest=2, tag=0)
    Note over P1: MPI_Recv(..., source=0, tag=0, MPI_STATUS_IGNORE)
    Note over P2: MPI_Recv(..., source=0, tag=0, MPI_STATUS_IGNORE)
    Note over P3: Aucune action
```

---

## 2. Corrections appliquées par rapport au snippet du PDF

1. **En-têtes restaurés** : `#include <mpi.h>` et `#include <stdio.h>` avaient été perdus lors de la mise en page du PDF.
2. **Correction du dépassement mémoire (`message[50]`)** : dans le PDF, `char message[50];` était déclaré au début du `main`, puis redéclaré localement dans `if (rank == 0)` en `char message[] = "Message MPI envoyé depuis le processus 0 ";` (moins de 50 octets), alors que `MPI_Send` envoyait 50 `MPI_CHAR`. Dans [ex_send_recv.c](file:///c:/Users/yassi/Desktop/02_Academic/TP-parallel-MPI/01-ex-send-recv/ex_send_recv.c), on utilise un seul tableau `char message[50] = "Message MPI envoye depuis le processus 0";` (initialisé à zéro sur les octets restants).

---

## 3. Compilation et exécution vérifiées

### Compilation
- **GCC** : `gcc ex_send_recv.c -I "C:\Program Files (x86)\Microsoft SDKs\MPI\Include" -L "C:\Program Files (x86)\Microsoft SDKs\MPI\Lib\x64" -lmsmpi -o ex_send_recv.exe`
- **MSVC** : `cl /nologo /W3 /I "C:\Program Files (x86)\Microsoft SDKs\MPI\Include" ex_send_recv.c /Fe:ex_send_recv.exe /link "C:\Program Files (x86)\Microsoft SDKs\MPI\Lib\x64\msmpi.lib"`

### Sorties réelles observées
- Avec `-n 2` (moins de 3 processus) :
```text
Ce programme necessite au moins 3 processus.
```
- Avec `-n 4` :
```text
Processus 1 a recu : Message MPI envoye depuis le processus 0
Processus 3 : aucune action dans ce programme.
Processus 2 a recu : Message MPI envoye depuis le processus 0
Processus 0 a envoye le message a 1.
Processus 0 a envoye le message a 2.
```

---

## 4. Ce que tu dois retenir & connaissances d'ingénieur

- **Correspondance d'enveloppe obligatoire** : un `MPI_Recv` ne correspond à un `MPI_Send` que si le quadruplet `(source, dest, tag, comm)` concorde et que le buffer de réception est au moins aussi grand que le message reçu.
- **Taille envoyée en octets/éléments** : passer `count = 50` sur un tableau de moins de 50 octets provoque une lecture hors limites (*buffer over-read*). Toujours faire correspondre la taille allouée au `count` envoyé.
- **Piège du deadlock (interblocage)** : si P0 et P1 appellent tous les deux `MPI_Send` l'un vers l'autre avant d'appeler `MPI_Recv`, les deux peuvent bloquer indéfiniment sur de gros messages. En pratique, on inverse l'ordre `Send`/`Recv` sur l'un des deux ou on utilise `MPI_Sendrecv` (Slide 14 du cours).
- **Sortie anticipée collective** : lorsque `size < 3`, **tous** les processus doivent entrer dans le `if (size < 3)` et appeler `MPI_Finalize()` — pas seulement le rang 0.

