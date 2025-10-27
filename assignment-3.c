#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <stdbool.h>

// define the Sudoku grid dimensions
#define N 9

// global sudoku board (read-only for threads after initialization)
int sudoku_board[N][N];

// global array to store results from each thread (1 for valid, 0 for invalid)
int thread_results[27];

// struct to pass arguments to each thread
typedef struct {
    int id;
    int row_start;
    int col_start;
    char type[10];
    int index;
} thread_params;

// function to check a 3x3 subgrid
void *check_subgrid(void *param) {
    thread_params *data = (thread_params *)param;
    bool seen[N + 1] = {false}; // tracks digits 1-9
    int r_start = data->row_start;
    int c_start = data->col_start;

    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            int num = sudoku_board[r_start + i][c_start + j];
            if (num < 1 || num > 9 || seen[num]) {
                thread_results[data->id] = 0; // invalid
                printf("Thread # %d (%s %d) is INVALID\n", data->id + 1, data->type, data->index);
                pthread_exit(NULL);
            }
            seen[num] = true;
        }
    }
    thread_results[data->id] = 1; // valid
    printf("Thread # %d (%s %d) is valid\n", data->id + 1, data->type, data->index);
    pthread_exit(NULL);
}

// function to check a single row
void *check_row(void *param) {
    thread_params *data = (thread_params *)param;
    bool seen[N + 1] = {false};
    int r = data->row_start; // the row index to check

    for (int j = 0; j < N; j++) {
        int num = sudoku_board[r][j];
        if (num < 1 || num > 9 || seen[num]) {
            thread_results[data->id] = 0; // invalid
            printf("Thread # %d (%s %d) is INVALID\n", data->id + 1, data->type, data->index);
            pthread_exit(NULL);
        }
        seen[num] = true;
    }
    thread_results[data->id] = 1; // valid
    printf("Thread # %d (%s %d) is valid\n", data->id + 1, data->type, data->index);
    pthread_exit(NULL);
}

// function to check a single column
void *check_column(void *param) {
    thread_params *data = (thread_params *)param;
    bool seen[N + 1] = {false};
    int c = data->col_start; // the column index to check

    for (int i = 0; i < N; i++) {
        int num = sudoku_board[i][c];
        if (num < 1 || num > 9 || seen[num]) {
            thread_results[data->id] = 0; // invalid
            printf("Thread # %d (%s %d) is INVALID\n", data->id + 1, data->type, data->index);
            pthread_exit(NULL);
        }
        seen[num] = true;
    }
    thread_results[data->id] = 1; // valid
    printf("Thread # %d (%s %d) is valid\n", data->id + 1, data->type, data->index);
    pthread_exit(NULL);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <sudoku_file.txt>\n", argv[0]);
        return EXIT_FAILURE;
    }

    FILE *file = fopen(argv[1], "r");
    if (file == NULL) {
        perror("Error opening file");
        return EXIT_FAILURE;
    }

    // read the sudoku grid from the file
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            if (fscanf(file, "%d", &sudoku_board[i][j]) != 1) {
                fprintf(stderr, "Error reading Sudoku grid from file. Make sure it's 9x9 integers.\n");
                fclose(file);
                return EXIT_FAILURE;
            }
        }
    }
    fclose(file);

    pthread_t threads[27];
    thread_params *params[27];
    int thread_idx = 0;

    // create threads for subgrids (Threads 1-9)
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            params[thread_idx] = (thread_params *)malloc(sizeof(thread_params));
            if (params[thread_idx] == NULL) {
                perror("Failed to allocate memory for thread parameters");
                // clean up previously allocated memory/threads
                return EXIT_FAILURE;
            }
            params[thread_idx]->id = thread_idx;
            params[thread_idx]->row_start = i * 3;
            params[thread_idx]->col_start = j * 3;
            sprintf(params[thread_idx]->type, "subgrid");
            params[thread_idx]->index = (i * 3) + j + 1;

            if (pthread_create(&threads[thread_idx], NULL, check_subgrid, (void *)params[thread_idx]) != 0) {
                perror("Failed to create subgrid thread");
                return EXIT_FAILURE;
            }
            thread_idx++;
        }
    }

    // create threads for rows (Threads 10-18)
    for (int i = 0; i < N; i++) {
        params[thread_idx] = (thread_params *)malloc(sizeof(thread_params));
        if (params[thread_idx] == NULL) {
            perror("Failed to allocate memory for thread parameters");
            return EXIT_FAILURE;
        }
        params[thread_idx]->id = thread_idx;
        params[thread_idx]->row_start = i;
        params[thread_idx]->col_start = 0;
        sprintf(params[thread_idx]->type, "row");
        params[thread_idx]->index = i + 1;

        if (pthread_create(&threads[thread_idx], NULL, check_row, (void *)params[thread_idx]) != 0) {
            perror("Failed to create row thread");
            return EXIT_FAILURE;
        }
        thread_idx++;
    }

    // create threads for columns (Threads 19-27)
    for (int i = 0; i < N; i++) {
        params[thread_idx] = (thread_params *)malloc(sizeof(thread_params));
        if (params[thread_idx] == NULL) {
            perror("Failed to allocate memory for thread parameters");
            return EXIT_FAILURE;
        }
        params[thread_idx]->id = thread_idx;
        params[thread_idx]->row_start = 0;
        params[thread_idx]->col_start = i;
        sprintf(params[thread_idx]->type, "column");
        params[thread_idx]->index = i + 1;

        if (pthread_create(&threads[thread_idx], NULL, check_column, (void *)params[thread_idx]) != 0) {
            perror("Failed to create column thread");
            return EXIT_FAILURE;
        }
        thread_idx++;
    }

    // join all threads and free allocated memory for parameters
    bool overall_valid = true;
    for (int i = 0; i < 27; i++) {
        pthread_join(threads[i], NULL);
        if (thread_results[i] == 0) {
            overall_valid = false;
        }
        free(params[i]); // free memory allocated for thread_params
    }

    // parent process (28th thread) prints final result
    if (overall_valid) {
        printf("%s contains a valid solution\n", argv[1]);
    } else {
        printf("%s contains an INVALID solution\n", argv[1]);
    }

    return EXIT_SUCCESS;
}