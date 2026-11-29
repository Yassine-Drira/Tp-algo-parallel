#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char* argv[]) {
    int rank, size, N, facteur = 2, i;
    int *A = NULL, *res = NULL, *local = NULL;
    int *counts, *displs;
    int base, reste, offset = 0, local_n;
    int local_sum = 0, global_sum = 0;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    N = (argc > 1) ? atoi(argv[1]) : 10;
    if (rank == 0) {
        if (argc > 2) facteur = atoi(argv[2]);
        A = (int*)malloc(N * sizeof(int));
        res = (int*)malloc(N * sizeof(int));
        for (i = 0; i < N; i++) A[i] = i + 1;
    }

    /* Equilibrage des charges : les 'reste' premiers processus recoivent +1 element */
    counts = (int*)malloc(size * sizeof(int));
    displs = (int*)malloc(size * sizeof(int));
    base = N / size;
    reste = N % size;
    for (i = 0; i < size; i++) {
        counts[i] = base + (i < reste ? 1 : 0);
        displs[i] = offset;
        offset += counts[i];
    }

    local_n = counts[rank];
    local = (int*)malloc((local_n > 0 ? local_n : 1) * sizeof(int));

    /* 1. Distribution du tableau A avec Scatterv */
    MPI_Scatterv(A, counts, displs, MPI_INT, local, local_n, MPI_INT, 0, MPI_COMM_WORLD);

    /* 2. Diffusion du facteur avec Bcast */
    MPI_Bcast(&facteur, 1, MPI_INT, 0, MPI_COMM_WORLD);

    /* 3. Traitement local : multiplication par facteur + somme locale */
    for (i = 0; i < local_n; i++) {
        local[i] *= facteur;
        local_sum += local[i];
    }

    /* 4. Rassemblement du resultat avec Gatherv */
    MPI_Gatherv(local, local_n, MPI_INT, res, counts, displs, MPI_INT, 0, MPI_COMM_WORLD);

    /* 5. Somme globale avec Reduce */
    MPI_Reduce(&local_sum, &global_sum, 1, MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        printf("N=%d | P=%d | facteur=%d\n", N, size, facteur);
        if (N <= 50) {
            printf("Resultat : [");
            for (i = 0; i < N; i++) printf("%d%s", res[i], (i < N - 1) ? ", " : "");
            printf("]\n");
        }
        printf("Somme globale : %d\n", global_sum);
        free(A);
        free(res);
    }

    free(counts);
    free(displs);
    free(local);
    MPI_Finalize();
    return 0;
}

