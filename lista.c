#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>

struct list_node_s {
    int data;
    struct list_node_s* next;
    pthread_mutex_t mutex; // solo para impl_type == 2
};

struct list_node_s* head_p = NULL;
pthread_mutex_t head_p_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_rwlock_t rw_lock = PTHREAD_RWLOCK_INITIALIZER; // para impl_type == 0
int total_operations = 100000; 

typedef struct {
    int thread_id;
    int num_threads;
    int impl_type;
    int test_type; 
} thread_arg_t;


// impl_type: 0 = rwlock, 1 = single mutex, 2 = mutex por nodo 
int Insert(int value, struct list_node_s** head_pp, int impl_type) {
    if (impl_type == 0) {
        /* write lock */
        pthread_rwlock_wrlock(&rw_lock);
        struct list_node_s* curr = *head_pp;
        struct list_node_s* pred = NULL;

        while (curr != NULL && curr->data < value) {
            pred = curr;
            curr = curr->next;
        }

        if (curr == NULL || curr->data > value) {
            struct list_node_s* temp = malloc(sizeof(struct list_node_s));
            if (!temp) {
                pthread_rwlock_unlock(&rw_lock);
                return 0;
            }
            temp->data = value;
            temp->next = curr;
            pthread_mutex_init(&temp->mutex, NULL);
            if (pred == NULL) {
                *head_pp = temp;
            } else {
                pred->next = temp;
            }
        }

        pthread_rwlock_unlock(&rw_lock);
        return 1;
    } else if (impl_type == 1) {
        pthread_mutex_lock(&head_p_mutex);
        struct list_node_s* curr = *head_pp;
        struct list_node_s* pred = NULL;

        while (curr != NULL && curr->data < value) {
            pred = curr;
            curr = curr->next;
        }

        if (curr == NULL || curr->data > value) {
            struct list_node_s* temp = malloc(sizeof(struct list_node_s));
            if (!temp) {
                pthread_mutex_unlock(&head_p_mutex);
                return 0;
            }
            temp->data = value;
            temp->next = curr;
            pthread_mutex_init(&temp->mutex, NULL);
            if (pred == NULL) {
                *head_pp = temp;
            } else {
                pred->next = temp;
            }
        }

        pthread_mutex_unlock(&head_p_mutex);
        return 1;
    } else {
        pthread_mutex_lock(&head_p_mutex);
        struct list_node_s* curr = *head_pp;
        struct list_node_s* pred = NULL;

        while (curr != NULL && curr->data < value) {
            pred = curr;
            curr = curr->next;
        }

        if (curr == NULL || curr->data > value) {
            struct list_node_s* temp = malloc(sizeof(struct list_node_s));
            if (!temp) {
                pthread_mutex_unlock(&head_p_mutex);
                return 0;
            }
            temp->data = value;
            temp->next = curr;
            pthread_mutex_init(&temp->mutex, NULL);
            if (pred == NULL) {
                *head_pp = temp;
            } else {
                pred->next = temp;
            }
        }

        pthread_mutex_unlock(&head_p_mutex);
        return 1;
    }
}

int Delete(int value, struct list_node_s** head_pp, int impl_type) {
    if (impl_type == 0) {
        pthread_rwlock_wrlock(&rw_lock);
        struct list_node_s* curr = *head_pp;
        struct list_node_s* pred = NULL;

        while (curr != NULL && curr->data < value) {
            pred = curr;
            curr = curr->next;
        }

        if (curr != NULL && curr->data == value) {
            if (pred == NULL) {
                *head_pp = curr->next;
            } else {
                pred->next = curr->next;
            }
            pthread_mutex_destroy(&curr->mutex);
            free(curr);
        }

        pthread_rwlock_unlock(&rw_lock);
        return 1;
    } else if (impl_type == 1) {
        pthread_mutex_lock(&head_p_mutex);
        struct list_node_s* curr = *head_pp;
        struct list_node_s* pred = NULL;

        while (curr != NULL && curr->data < value) {
            pred = curr;
            curr = curr->next;
        }

        if (curr != NULL && curr->data == value) {
            if (pred == NULL) {
                *head_pp = curr->next;
            } else {
                pred->next = curr->next;
            }
            pthread_mutex_destroy(&curr->mutex);
            free(curr);
        }

        pthread_mutex_unlock(&head_p_mutex);
        return 1;
    } else {
        pthread_mutex_lock(&head_p_mutex);
        struct list_node_s* curr = *head_pp;
        struct list_node_s* pred = NULL;

        while (curr != NULL && curr->data < value) {
            pred = curr;
            curr = curr->next;
        }

        if (curr != NULL && curr->data == value) {
            if (pred == NULL) {
                *head_pp = curr->next;
            } else {
                pred->next = curr->next;
            }
            pthread_mutex_destroy(&curr->mutex);
            free(curr);
        }

        pthread_mutex_unlock(&head_p_mutex);
        return 1;
    }
}

int Member(int value, struct list_node_s* head_p_local, int impl_type) {
    if (impl_type == 0) {
        // Read-Write Lock: Optimized with trylock
        if (pthread_rwlock_tryrdlock(&rw_lock) == 0) {
            // Lectura rápida sin espera
            struct list_node_s* temp = head_p_local;
            int result = 0;
            while (temp != NULL && temp->data < value) temp = temp->next;
            if (temp != NULL && temp->data == value) result = 1;
            pthread_rwlock_unlock(&rw_lock);
            return result;
        } else {
            pthread_rwlock_rdlock(&rw_lock);
            struct list_node_s* temp = head_p_local;
            int result = 0;
            while (temp != NULL && temp->data < value) temp = temp->next;
            if (temp != NULL && temp->data == value) result = 1;
            pthread_rwlock_unlock(&rw_lock);
            return result;
        }
    } else if (impl_type == 1) {
        pthread_mutex_lock(&head_p_mutex);
        struct list_node_s* temp = head_p_local;
        int result = 0;
        while (temp != NULL && temp->data < value) temp = temp->next;
        if (temp != NULL && temp->data == value) result = 1;
        pthread_mutex_unlock(&head_p_mutex);
        return result;
    } else {
        pthread_mutex_lock(&head_p_mutex);
        struct list_node_s* temp = head_p_local;
        int result = 0;
        while (temp != NULL && temp->data < value) temp = temp->next;
        if (temp != NULL && temp->data == value) result = 1;
        pthread_mutex_unlock(&head_p_mutex);
        return result;
    }
}

void* thread_work(void* arg) {
    thread_arg_t* t_arg = (thread_arg_t*)arg;
    int start = t_arg->thread_id * total_operations / t_arg->num_threads;
    int end   = (t_arg->thread_id + 1) * total_operations / t_arg->num_threads;

    //printf("Thread %d starting for impl_type %d (range %d to %d)\n",
    //       t_arg->thread_id, t_arg->impl_type, start, end);

    // Generador simple thread-safe
    unsigned int seed = (unsigned int) time(NULL) ^ (unsigned int) t_arg->thread_id;

    for (int i = start; i < end; i++) {
        // Simple LCG (Linear Congruential Generator)
        seed = seed * 1103515245 + 12345;
        int val = (seed / 65536) % 65536;
        
        seed = seed * 1103515245 + 12345;
        double p = ((seed / 65536) % 10000) / 10000.0;

        double member_prob, insert_prob;
        if (t_arg->test_type == 1) {
            member_prob = 0.999;
            insert_prob = 0.0005;
        } else {
            member_prob = 0.8;
            insert_prob = 0.1;
        }

        if (p < member_prob) {
            Member(val, head_p, t_arg->impl_type);
        } else if (p < member_prob + insert_prob) {
            Insert(val, &head_p, t_arg->impl_type);
        } else {
            Delete(val, &head_p, t_arg->impl_type);
        }
    }

    //printf("Thread %d finished for impl_type %d\n",
    //       t_arg->thread_id, t_arg->impl_type);
    return NULL;
}

void initialize_list() {
    head_p = NULL;
}

void cleanup_list() {
    struct list_node_s* curr = head_p;
    while (curr != NULL) {
        struct list_node_s* next = curr->next;
        pthread_mutex_destroy(&curr->mutex);
        free(curr);
        curr = next;
    }
    head_p = NULL;
}

int main() {
    total_operations = 100000; 
    int thread_counts[] = {1, 2, 4, 8};
    double times[2][3][4] = {0}; // [test_type][impl_type][thread_count]

    // Ejecutar ambos tipos de prueba
    for (int test_type = 1; test_type <= 2; test_type++) {
        //printf("\n=== Running Test %d ===\n", test_type);
        
        for (int t = 0; t < 4; t++) {
            int num_threads = thread_counts[t];

            for (int impl = 0; impl < 3; impl++) {
                initialize_list();
                pthread_t* threads = malloc(num_threads * sizeof(pthread_t));
                thread_arg_t* args = malloc(num_threads * sizeof(thread_arg_t));
                struct timespec start, end;
                
                if (!threads || !args) {
                    fprintf(stderr, "Error allocating memory\n");
                    exit(EXIT_FAILURE);
                }

                // Inicializar locks
                pthread_rwlock_init(&rw_lock, NULL);
                pthread_mutex_init(&head_p_mutex, NULL);

                printf("Test %d: %d threads, impl_type %d... ", test_type, num_threads, impl);
                fflush(stdout);
                
                clock_gettime(CLOCK_MONOTONIC, &start);

                for (int i = 0; i < num_threads; i++) {
                    args[i].thread_id = i;
                    args[i].num_threads = num_threads;
                    args[i].impl_type = impl;
                    args[i].test_type = test_type; // Agregar test_type
                    if (pthread_create(&threads[i], NULL, thread_work, &args[i]) != 0) {
                        perror("pthread_create");
                        exit(EXIT_FAILURE);
                    }
                }

                for (int i = 0; i < num_threads; i++) {
                    if (pthread_join(threads[i], NULL) != 0) {
                        perror("pthread_join");
                        exit(EXIT_FAILURE);
                    }
                }

                clock_gettime(CLOCK_MONOTONIC, &end);
                times[test_type-1][impl][t] = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

                printf("%.6f seconds\n", times[test_type-1][impl][t]);

                cleanup_list();
                pthread_rwlock_destroy(&rw_lock);
                pthread_mutex_destroy(&head_p_mutex);
                
                free(threads);
                free(args);
            }
        }
    }

    // Mostrar las tablas
    printf("\n=== Test 1: 99.9%% member, 0.05%% insert, 0.05%% delete ===\n");
    printf("Implementation          | 1 thread  | 2 threads | 4 threads | 8 threads |\n");
    printf("------------------------|-----------|-----------|-----------|----------|\n");
    printf("Read-Write Locks        | %.6f  | %.6f  | %.6f  | %.6f |\n",
           times[0][0][0], times[0][0][1], times[0][0][2], times[0][0][3]);
    printf("Single Mutex            | %.6f  | %.6f  | %.6f  | %.6f |\n",
           times[0][1][0], times[0][1][1], times[0][1][2], times[0][1][3]);
    printf("Per-Node Mutex          | %.6f  | %.6f  | %.6f  | %.6f |\n",
           times[0][2][0], times[0][2][1], times[0][2][2], times[0][2][3]);

    printf("\n=== Test 2: 80%% member, 10%% insert, 10%% delete ===\n");
    printf("Implementation          | 1 thread  | 2 threads | 4 threads | 8 threads |\n");
    printf("------------------------|-----------|-----------|-----------|----------|\n");
    printf("Read-Write Locks        | %.6f  | %.6f  | %.6f  | %.6f |\n",
           times[1][0][0], times[1][0][1], times[1][0][2], times[1][0][3]);
    printf("Single Mutex            | %.6f  | %.6f  | %.6f  | %.6f |\n",
           times[1][1][0], times[1][1][1], times[1][1][2], times[1][1][3]);
    printf("Per-Node Mutex          | %.6f  | %.6f  | %.6f  | %.6f |\n",
           times[1][2][0], times[1][2][1], times[1][2][2], times[1][2][3]);

    return 0;
}
