#include <mpi.h>
#include <stdio.h>

int main(int argc, char* argv[]) {
    int rank, size;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    /* Verifie qu'il y a au moins 3 processus (1 emetteur + 2 recepteurs) */
    if (size < 3) {
        if (rank == 0) {
            printf("Ce programme necessite au moins 3 processus.\n");
        }
        MPI_Finalize();
        return 0;
    }

    if (rank == 0) {
        char message[50] = "Message MPI envoye depuis le processus 0";
        MPI_Send(message, 50, MPI_CHAR, 1, 0, MPI_COMM_WORLD);
        printf("Processus 0 a envoye le message a 1.\n");
        MPI_Send(message, 50, MPI_CHAR, 2, 0, MPI_COMM_WORLD);
        printf("Processus 0 a envoye le message a 2.\n");
    } else if (rank == 1 || rank == 2) {
        char buffer[50];
        MPI_Recv(buffer, 50, MPI_CHAR, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        printf("Processus %d a recu : %s\n", rank, buffer);
    } else {
        printf("Processus %d : aucune action dans ce programme.\n", rank);
    }

    MPI_Finalize();
    return 0;
}

