#define _POSIX_C_SOURCE 199309L
#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include <time.h>

int m; // número de filas
int n; // número de columnas
int **A;
int *x; 
int *y; 
int thread_count;

void *pth_mar_vect(void *rank) {
    long my_rank = *(long*) rank;  
    int i, j;
    int local_m = m / thread_count;
    int my_first_row = my_rank * local_m;
    int my_last_row = (my_rank == thread_count - 1) ? (m - 1) : ((my_rank + 1) * local_m - 1);

    for (i = my_first_row; i <= my_last_row; i++) {
        for (j = 0; j < n; j++) {
            y[i] += A[i][j] * x[j];
        }
    }
    return NULL; 
}

void allocate_matrix(int rows, int cols) {
    A = (int**)malloc(rows * sizeof(int*));
    for (int i = 0; i < rows; i++) {
        A[i] = (int*)malloc(cols * sizeof(int));
        for (int j = 0; j < cols; j++) {
            A[i][j] = rand() % 100; 
        }
    }

    x = (int*)malloc(cols * sizeof(int));
    for (int i = 0; i < cols; i++) {
        x[i] = rand() % 100; 
    }

    y = (int*)calloc(rows, sizeof(int)); 
}

void free_matrix(int rows) {
    for (int i = 0; i < rows; i++) {
        free(A[i]);
    }
    free(A);
    free(x);
    free(y);
}

double run_test(int rows, int cols, int threads) {
    m = rows;
    n = cols;
    thread_count = threads;
    
    pthread_t* thread_handles = malloc(thread_count * sizeof(pthread_t));
    long* thread_ranks = malloc(thread_count * sizeof(long)); 
    
    allocate_matrix(rows, cols);
    
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);
    
    for (long thread = 0; thread < thread_count; thread++) {
        thread_ranks[thread] = thread;  
        pthread_create(&thread_handles[thread], NULL, pth_mar_vect, &thread_ranks[thread]); 
    }
    
    for (long thread = 0; thread < thread_count; thread++) {
        pthread_join(thread_handles[thread], NULL);
    }
    
    clock_gettime(CLOCK_MONOTONIC, &end);
    double elapsed = (end.tv_sec - start.tv_sec) + 
                     (end.tv_nsec - start.tv_nsec) / 1e9;
    
    free_matrix(rows);
    free(thread_handles);
    free(thread_ranks);  // Cambio: liberar memoria del array de ranks
    
    return elapsed;
}

int main() {
    // Configuraciones de prueba basadas en la tabla
    struct {
        int rows;
        int cols;
        char* name;
    } configs[] = {
        {8000000, 8, "8,000,000 * 8"},
        {8000, 8000, "8000 * 8000"},
        {8, 8000000, "8 * 8,000,000"}
    };
    
    int thread_counts[] = {1, 2, 4};
    int num_configs = sizeof(configs) / sizeof(configs[0]);
    int num_thread_counts = sizeof(thread_counts) / sizeof(thread_counts[0]);
    
    double times[num_configs][num_thread_counts];
    double efficiencies[num_configs][num_thread_counts];

    printf("Running tests...\n\n");

    // Ejecutar todas las pruebas
    for (int config = 0; config < num_configs; config++) {
        //printf("Testing %s matrix...\n", configs[config].name);
        
        for (int t = 0; t < num_thread_counts; t++) {
            int threads = thread_counts[t];
            //printf("  %d thread(s)... ", threads);
            fflush(stdout);
            
            times[config][t] = run_test(configs[config].rows, configs[config].cols, threads);
            
            // Calcular eficiencia
            if (threads == 1) {
                efficiencies[config][t] = 1.000;
            } else {
                efficiencies[config][t] = times[config][0] / (times[config][t] * threads);
            }
            
            //printf("%.3f seconds (Efficiency: %.3f)\n", times[config][t], efficiencies[config][t]);
        }
        //printf("\n");
    }
    
    
    printf("                     Matrix Dimension\n");
    printf("        | 8,000,000 * 8  | 8000 * 8000   | 8 * 8,000,000 |\n");
    printf("Threads |  Time   Eff.   |  Time   Eff.  |  Time   Eff.  |\n");
    printf("--------|----------------|---------------|---------------|\n");
    
    for (int t = 0; t < num_thread_counts; t++) {
        printf("   %d    |", thread_counts[t]);
        for (int config = 0; config < num_configs; config++) {
            printf(" %6.3f %5.3f |", times[config][t], efficiencies[config][t]);
        }
        printf("\n");
    }
    printf("\n");
    
    return 0;
}