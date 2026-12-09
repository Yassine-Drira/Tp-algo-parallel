#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char* argv[]) {
    int rank, size, N, i, j, offset = 0, ok = 1;
    int *A = NULL, *X, *local_A, *local_Y;
    int *Y_par = NULL, *Y_seq = NULL;
    int *col_counts, *col_displs;
    int local_cols, col_start, base, reste;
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
            for (j = 0; j < N; j++) {
                A[(size_t)i * N + j] = (i * 2 + j) % 5 + 1;
            }
        }
    }

    /* 4. Decoupe equitable des N colonnes entre les P processus (valable pour tout P) */
    col_counts = (int*)malloc(size * sizeof(int));
    col_displs = (int*)malloc(size * sizeof(int));
    base = N / size;
    reste = N % size;
    for (i = 0; i < size; i++) {
        col_counts[i] = base + (i < reste ? 1 : 0);
        col_displs[i] = offset;
        offset += col_counts[i];
    }

    col_start = col_displs[rank];
    local_cols = col_counts[rank];
    /* Garde-fou (local_cols > 0 ? ... : 1) pour eviter malloc(0) si N < P */
    local_A = (int*)malloc((local_cols > 0 ? (size_t)N * local_cols : 1) * sizeof(int));
    local_Y = (int*)malloc(N * sizeof(int));

    /* 5. Mesure du temps parallele (communication + calcul) */
    MPI_Barrier(MPI_COMM_WORLD);
    t0 = MPI_Wtime();

    /* Diffusion de tout le vecteur X a chaque processus */
    MPI_Bcast(X, N, MPI_INT, 0, MPI_COMM_WORLD);

    /* Distribution des colonnes de A sans transposition : 1 Scatterv par ligne */
    for (i = 0; i < N; i++) {
        int *sendrow = (rank == 0) ? (A + (size_t)i * N) : NULL;
        MPI_Scatterv(sendrow, col_counts, col_displs, MPI_INT,
                     local_A + (size_t)i * local_cols, local_cols, MPI_INT, 0, MPI_COMM_WORLD);
    }

    /* Calcul du vecteur resultat partiel local_Y[0..N-1] sur les colonnes locales */
    for (i = 0; i < N; i++) {
        int sum = 0;
        for (j = 0; j < local_cols; j++) {
            sum += local_A[(size_t)i * local_cols + j] * X[col_start + j];
        }
        local_Y[i] = sum;
    }

    /* Somme des vecteurs partiels de tous les rangs vers Y_par sur le rang 0 */
    MPI_Reduce(local_Y, Y_par, N, MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD);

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

        printf("Cas 2 (Colonnes) | N=%d | P=%d | T_seq=%.6f s | T_par=%.6f s | Speedup=%.3f | Verification=%s\n",
               N, size, t_seq, t_par, speedup, ok ? "OK" : "ERREUR");
        free(A);
        free(Y_par);
        free(Y_seq);
    }

    /* 7. Liberation memoire et arret de MPI */
    free(X);
    free(local_A);
    free(local_Y);
    free(col_counts);
    free(col_displs);
    MPI_Finalize();
    return 0;
}

