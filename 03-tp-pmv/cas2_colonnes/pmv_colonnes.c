#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char* argv[]) {
    int rank, size, N, i, j, offset = 0, ok = 1;
    int *A = NULL, *AT = NULL, *X, *local_AT, *local_Y;
    int *Y_par = NULL, *Y_seq = NULL;
    int *sendcounts, *senddispls, *col_displs;
    int local_cols, col_start, base, reste;
    double t0, t1;
    double t_par = 0.0, t_seq = 0.0, speedup = 0.0;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (rank == 0) N = (argc > 1) ? atoi(argv[1]) : 1000;
    MPI_Bcast(&N, 1, MPI_INT, 0, MPI_COMM_WORLD);

    X = (int*)malloc(N * sizeof(int));
    if (rank == 0) {
        A = (int*)malloc((size_t)N * N * sizeof(int));
        AT = (int*)malloc((size_t)N * N * sizeof(int));
        Y_par = (int*)malloc(N * sizeof(int));
        Y_seq = (int*)malloc(N * sizeof(int));
        for (i = 0; i < N; i++) {
            X[i] = (i % 3) + 1;
            for (j = 0; j < N; j++) {
                int val = (i * 2 + j) % 5 + 1;
                A[(size_t)i * N + j] = val;
                AT[(size_t)j * N + i] = val; /* Colonnes contiguës pour Scatterv */
            }
        }
    }

    /* Repartition en blocs de colonnes contigus pour tout P */
    sendcounts = (int*)malloc(size * sizeof(int));
    senddispls = (int*)malloc(size * sizeof(int));
    col_displs = (int*)malloc(size * sizeof(int));
    base = N / size;
    reste = N % size;
    for (i = 0; i < size; i++) {
        int cols = base + (i < reste ? 1 : 0);
        col_displs[i] = offset;
        sendcounts[i] = cols * N;
        senddispls[i] = offset * N;
        offset += cols;
    }

    col_start = col_displs[rank];
    local_cols = sendcounts[rank] / N;
    local_AT = (int*)malloc((local_cols > 0 ? (size_t)local_cols * N : 1) * sizeof(int));
    local_Y = (int*)calloc(N, sizeof(int));

    MPI_Barrier(MPI_COMM_WORLD);
    t0 = MPI_Wtime();

    MPI_Bcast(X, N, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Scatterv(AT, sendcounts, senddispls, MPI_INT, local_AT, local_cols * N, MPI_INT, 0, MPI_COMM_WORLD);

    for (j = 0; j < local_cols; j++) {
        int xj = X[col_start + j];
        for (i = 0; i < N; i++) local_Y[i] += local_AT[(size_t)j * N + i] * xj;
    }

    MPI_Reduce(local_Y, Y_par, N, MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD);

    MPI_Barrier(MPI_COMM_WORLD);
    t1 = MPI_Wtime();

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
        free(AT);
        free(Y_par);
        free(Y_seq);
    }

    free(X);
    free(local_AT);
    free(local_Y);
    free(sendcounts);
    free(senddispls);
    free(col_displs);
    MPI_Finalize();
    return 0;
}

