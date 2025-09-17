#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <cvector>

void swap(int *a, int *b) {
    int tmp = *a;
    *a = *b;
    *b = tmp;
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (argc != 2) {
        if (rank == 0)
            printf("Uso: mpirun -np <p> ./even <N>\n");
        MPI_Finalize();
        return 0;
    }

    int N = atoi(argv[1]);  // tamaño total del array
    int *arr = NULL;

    int local_n = N / size;
    int *local = (int*)malloc(local_n * sizeof(int));

    if (rank == 0) {
        arr = (int*)malloc(N * sizeof(int));
        srand(time(NULL));

        for (int i = 0; i < N; i++)
            arr[i] = rand() % 100000;  // valores aleatorios entre 0 y 99999

        printf("Array inicial:\n");
        //for (int i = 0; i < N; i++) //printf("%d ", arr[i]);
//        printf("\n");
    }

    // sincronizar antes de medir tiempo
    MPI_Barrier(MPI_COMM_WORLD);
    double start = MPI_Wtime();

    // repartir el array a todos los procesos
    MPI_Scatter(arr, local_n, MPI_INT, local, local_n, MPI_INT, 0, MPI_COMM_WORLD);

    // Odd-Even Sort paralelo
    for (int phase = 0; phase < N; phase++) {
        // ordenar localmente el bloque
        for (int i = 0; i < local_n - 1; i++) {
            if (local[i] > local[i+1]) swap(&local[i], &local[i+1]);
        }

        int partner;
        if (phase % 2 == 0) { // even phase
            partner = (rank % 2 == 0) ? rank + 1 : rank - 1;
        } else { // odd phase
            partner = (rank % 2 == 0) ? rank - 1 : rank + 1;
        }

        if (partner >= 0 && partner < size) {
            int *recv = (int*)malloc(local_n * sizeof(int));
            MPI_Sendrecv(local, local_n, MPI_INT, partner, 0,
                         recv, local_n, MPI_INT, partner, 0,
                         MPI_COMM_WORLD, MPI_STATUS_IGNORE);

            // combinar bloques
            int *combined = (int*)malloc(2*local_n * sizeof(int));
            for (int i = 0; i < local_n; i++) combined[i] = local[i];
            for (int i = 0; i < local_n; i++) combined[local_n + i] = recv[i];

            // ordenar combinado (burbuja simple)
            for (int i = 0; i < 2*local_n - 1; i++) {
                for (int j = i+1; j < 2*local_n; j++) {
                    if (combined[i] > combined[j]) swap(&combined[i], &combined[j]);
                }
            }

            // repartir mitad correspondiente
            if (rank < partner) {
                for (int i = 0; i < local_n; i++) local[i] = combined[i];
            } else {
                for (int i = 0; i < local_n; i++) local[i] = combined[i + local_n];
            }

            free(recv);
            free(combined);
        }
    }

    // recolectar array final
    MPI_Gather(local, local_n, MPI_INT, arr, local_n, MPI_INT, 0, MPI_COMM_WORLD);

    // sincronizar y medir tiempo final
    MPI_Barrier(MPI_COMM_WORLD);
    double end = MPI_Wtime();

    if (rank == 0) {
        printf("\nArray ordenado:\n");
        //for (int i = 0; i < N; i++) //printf("%d ", arr[i]);
//        printf("\n");

        printf("\nTiempo total de ejecucion: %f segundos\n", end - start);

        free(arr);
    }

    free(local);
    MPI_Finalize();
    return 0;
}