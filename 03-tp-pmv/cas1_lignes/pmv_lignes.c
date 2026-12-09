#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char* argv[]) {
    int rank, size, N, i, j, offset = 0, ok = 1;
    int *A = NULL, *X, *local_A, *local_Y;
    int *Y_par = NULL, *Y_seq = NULL;
    int *sendcounts, *senddispls, *recvcounts, *recvdispls;
    int local_rows, base, reste;
    double t0, t1;
    double t_par = 0.0, t_seq = 0.0, speedup = 0.0;

    /* 1. Initialisation de l'environnement MPI */
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    /* 2. Lecture de N sur le maitre (rang 0) puis diffusion a tous */
    if (rank == 0) N = (argc > 1) ? atoi(argv[1]) : 1000;
    MPI_Bcast(&N, 1, MPI_INT, 0, MPI_COMM_WORLD);

    /* 3. Allocation de X sur tous les rangs ; initialisation de A et X sur le rang 0 */
    X = (int*)malloc(N * sizeof(int));
    if (rank == 0) {
        A = (int*)malloc((size_t)N * N * sizeof(int));
        Y_par = (int*)malloc(N * sizeof(int));
        Y_seq = (int*)malloc(N * sizeof(int));
        for (i = 0; i < N; i++) {
            X[i] = (i % 3) + 1;
            for (j = 0; j < N; j++) A[(size_t)i * N + j] = (i * 2 + j) % 5 + 1;
        }
    }

    /* 4. Decoupe equitable des N lignes entre les P processus (valable pour tout P) */
    sendcounts = (int*)malloc(size * sizeof(int));
    senddispls = (int*)malloc(size * sizeof(int));
    recvcounts = (int*)malloc(size * sizeof(int));
    recvdispls = (int*)malloc(size * sizeof(int));
    base = N / size;
    reste = N % size;
    for (i = 0; i < size; i++) {
        int rows = base + (i < reste ? 1 : 0);
        recvcounts[i] = rows;           /* Pour Gatherv sur Y (1 entier par ligne) */
        recvdispls[i] = offset;
        sendcounts[i] = rows * N;       /* Pour Scatterv sur A (N entiers par ligne) */
        senddispls[i] = offset * N;
        offset += rows;
    }

    local_rows = recvcounts[rank];
    /* Garde-fou (local_rows > 0 ? ... : 1) pour eviter malloc(0) si N < P */
    local_A = (int*)malloc((local_rows > 0 ? (size_t)local_rows * N : 1) * sizeof(int));
    local_Y = (int*)malloc((local_rows > 0 ? local_rows : 1) * sizeof(int));

    /* 5. Mesure du temps parallele (communication + calcul) */
    MPI_Barrier(MPI_COMM_WORLD);
    t0 = MPI_Wtime();

    /* Diffusion de tout le vecteur X et envoi des blocs de lignes de A */
    MPI_Bcast(X, N, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Scatterv(A, sendcounts, senddispls, MPI_INT, local_A, local_rows * N, MPI_INT, 0, MPI_COMM_WORLD);

    /* Calcul local des composantes de Y correspondant aux lignes recues */
    for (i = 0; i < local_rows; i++) {
        int sum = 0;
        for (j = 0; j < N; j++) sum += local_A[(size_t)i * N + j] * X[j];
        local_Y[i] = sum;
    }

    /* Rassemblement des tranches disjointes local_Y vers Y_par sur le rang 0 */
    MPI_Gatherv(local_Y, local_rows, MPI_INT, Y_par, recvcounts, recvdispls, MPI_INT, 0, MPI_COMM_WORLD);

    MPI_Barrier(MPI_COMM_WORLD);
    t1 = MPI_Wtime();

    /* 6. Calcul sequentiel de reference, verification et affichage sur le rang 0 */
    if (rank == 0) {
        t_par = t1 - t0;

        t0 = MPI_Wtime();
        for (i = 0; i < N; i++) {
            int sum = 0;
            for (j = 0; j < N; j++) sum += A[(size_t)i * N + j] * X[j];
            Y_seq[i] = sum;
        }
        t1 = MPI_Wtime();
        t_seq = t1 - t0;

        for (i = 0; i < N; i++) {
            if (Y_par[i] != Y_seq[i]) { ok = 0; break; }
        }
        if (t_par > 0.0) speedup = t_seq / t_par;

        printf("Cas 1 (Lignes) | N=%d | P=%d | T_seq=%.6f s | T_par=%.6f s | Speedup=%.3f | Verification=%s\n",
               N, size, t_seq, t_par, speedup, ok ? "OK" : "ERREUR");
        free(A);
        free(Y_par);
        free(Y_seq);
    }

    /* 7. Liberation memoire et arret de MPI */
    free(X);
    free(local_A);
    free(local_Y);
    free(sendcounts);
    free(senddispls);
    free(recvcounts);
    free(recvdispls);
    MPI_Finalize();
    return 0;
}

