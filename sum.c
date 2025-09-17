#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#define N 10 // Tamaño de la matriz (N x N)

int main(int argc, char** argv) {
    int rank, size;
    MPI_Init(&argc, &argv); 
    MPI_Comm_rank(MPI_COMM_WORLD, &rank); // Rango del proceso
    MPI_Comm_size(MPI_COMM_WORLD, &size); // Número total de procesos

    int rows_per_proc = N / size;
    int remainder = N % size;

    int *A = NULL, *B = NULL, *C = NULL;
    if (rank == 0) {
        A = (int*) malloc(N * N * sizeof(int));
        B = (int*) malloc(N * N * sizeof(int));
        C = (int*) malloc(N * N * sizeof(int));
        for (int i = 0; i < N * N; i++) A[i] = i + 1;
        for (int i = 0; i < N * N; i++) B[i] = 100 - i;
    }

    int local_rows = rows_per_proc + (rank < remainder ? 1 : 0);
    int* local_A = (int*) malloc(local_rows * N * sizeof(int));
    int* local_B = (int*) malloc(N * N * sizeof(int));
    int* local_C = (int*) malloc(local_rows * N * sizeof(int));

    MPI_Request reqs[2 * size];
    MPI_Status stats[2 * size];

    // Distribución de datos usando MPI_Isend/MPI_Irecv
    if (rank == 0) {
        int offset = 0;
        for (int i = 0; i < size; i++) {
            int rows = rows_per_proc + (i < remainder ? 1 : 0);
            if (i == 0) {
                for (int j = 0; j < rows * N; j++)
                    local_A[j] = A[j];
                for (int j = 0; j < N * N; j++)
                    local_B[j] = B[j];
            } else {
                MPI_Isend(A + offset, rows * N, MPI_INT, i, 0, MPI_COMM_WORLD, &reqs[2*i]);
                MPI_Isend(B, N * N, MPI_INT, i, 1, MPI_COMM_WORLD, &reqs[2*i+1]);
            }
            offset += rows * N;
        }
        // Espera a que todos los envíos terminen
        MPI_Waitall(2 * (size - 1), reqs + 2, stats + 2);
    } else {
        MPI_Irecv(local_A, local_rows * N, MPI_INT, 0, 0, MPI_COMM_WORLD, &reqs[0]);
        MPI_Irecv(local_B, N * N, MPI_INT, 0, 1, MPI_COMM_WORLD, &reqs[1]);
        MPI_Waitall(2, reqs, stats);
    }

    // Mostrar los datos recibidos antes de multiplicar
    printf("Proceso %d recibe filas de A:\n", rank);
    for (int i = 0; i < local_rows; i++) {
        printf("Fila %d: ", i);
        for (int j = 0; j < N; j++) {
            printf("%d ", local_A[i * N + j]);
        }
        printf("\n");
    }
    printf("Proceso %d recibe matriz B:\n", rank);
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            printf("%d ", local_B[i * N + j]);
        }
        printf("\n");
    }
    fflush(stdout); // Depuracion

    MPI_Barrier(MPI_COMM_WORLD); // Espera a todos los procesos
    double start_time = MPI_Wtime();

    // Multiplicación de matrices
    for (int i = 0; i < local_rows; i++) {
        for (int j = 0; j < N; j++) {
            int sum = 0;
            for (int k = 0; k < N; k++) {
                sum += local_A[i * N + k] * local_B[k * N + j];
            }
            local_C[i * N + j] = sum;
        }
    }

    if (rank == 0) {
        int offset = local_rows * N;
        MPI_Request* recv_reqs = (MPI_Request*) malloc((size - 1) * sizeof(MPI_Request));
        for (int i = 1; i < size; i++) {
            int rows = rows_per_proc + (i < remainder ? 1 : 0);
            MPI_Irecv(C + offset, rows * N, MPI_INT, i, 2, MPI_COMM_WORLD, &recv_reqs[i - 1]);
            offset += rows * N;
        }
        for (int i = 0; i < local_rows * N; i++)
            C[i] = local_C[i];
        MPI_Waitall(size - 1, recv_reqs, MPI_STATUSES_IGNORE);

        double end_time = MPI_Wtime();
        printf("Matriz C (resultado):\n");
        for (int i = 0; i < 5; i++) {
            for (int j = 0; j < 5; j++) {
                printf("%d ", C[i * N + j]);
            }
            printf("\n");
        }
        printf("Tiempo total de multiplicación: %f segundos\n", end_time - start_time);
        free(A); free(B); free(C);
        free(recv_reqs);
    } else {
        MPI_Request send_req;
        MPI_Isend(local_C, local_rows * N, MPI_INT, 0, 2, MPI_COMM_WORLD, &send_req);
        MPI_Wait(&send_req, MPI_STATUS_IGNORE);
    }

    free(local_A); free(local_B); free(local_C);

    MPI_Finalize();
    return 0;
}
