/*
 * File: student_ta.c
 * Last name: Le, Colasante
 * Student number: 300417781, 300427831
 * Description: This program simulates a teaching assistant helping students during
 * office hours using POSIX threads, mutex locks, and semaphores. Student threads
 * either wait for help, wake the TA, or return later if no chairs are available.
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>
#include <stdbool.h>

int number_of_chairs = 3;

// We are limiting the number of help sessions to avoid infinite loops.
int max_help_sessions = 3;

int num_students;
int waiting_students = 0;
int *waiting_queue;
int next_available_seat = 0;
int next_help = 0;
bool all_students_done = false;

pthread_mutex_t mutex;
sem_t students_sem;
sem_t *student_ready;
sem_t *help_done;

void random_sleep_time(unsigned int *random_seed, int max_seconds) {
    sleep((rand_r(random_seed) % max_seconds) + 1);
}

void *ta_thread(void *arg) {
    // Used for generating random sleep times
    unsigned int random_seed = time(NULL);

    while(true) {
        sem_wait(&students_sem);
        pthread_mutex_lock(&mutex);
        
        // Check if all students are done and there are no waiting students
        if (all_students_done && waiting_students == 0) {
            pthread_mutex_unlock(&mutex);
            break;
        }

        // This takes the next student from the waiting queue
        int student_id = waiting_queue[next_help];
        next_help = (next_help + 1) % number_of_chairs;
        waiting_students--;

        printf("TA starts helping Student %d.\n", student_id);
        printf("Waiting students left: %d\n",waiting_students);

        pthread_mutex_unlock(&mutex);

        // Signal the student that the TA is ready to help
        sem_post(&student_ready[student_id]);

        // Simulate helping the student by sleeping for a random amount of time
        random_sleep_time(&random_seed, 3);

        printf("TA finished helping Student %d.\n",student_id);

        sem_post(&help_done[student_id]);
    }

    printf("TA goes home. Office hours are over.\n");
    return NULL;
}

void *student_thread(void *arg) {
    int student_id = *(int *)arg;
    // Used for generating random sleep times
    unsigned int random_seed = time(NULL) + student_id;

    int help_received = 0;

    while (help_received < max_help_sessions) {
        printf("Student %d is programming.\n",student_id);
        // Simulate the student programming for a random amount of time
        random_sleep_time(&random_seed, 5);

        printf("Student %d needs help from the TA.\n", student_id);

        pthread_mutex_lock(&mutex);

        if (waiting_students < number_of_chairs) {
            // Add the student to the waiting queue
            waiting_queue[next_available_seat] = student_id;
            next_available_seat = (next_available_seat + 1) % number_of_chairs;
            waiting_students++;

            printf("Student %d sits in the hallway. Waiting students: %d\n",student_id, waiting_students);

            // Alert the TA that a student is waiting for help
            sem_post(&students_sem);

            pthread_mutex_unlock(&mutex);
            
            sem_wait(&student_ready[student_id]);

            printf("Student %d is getting help.\n", student_id);

            sem_wait(&help_done[student_id]);

            printf("Student %d leaves the TA office.\n",student_id);

            help_received++;
        } else {
            printf("Student %d found no empty chairs and will come back later.\n",student_id);
            pthread_mutex_unlock(&mutex);
        }
    }

    printf("Student %d is done for the day.\n", student_id);
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 2 || atoi(argv[1]) <= 0) {
        printf("Please run the program like this: ./student_ta 5\n");
        return 1;
    }

    num_students = atoi(argv[1]);

    pthread_t ta;
    pthread_t students[num_students];
    int student_ids[num_students];
    int hallway_chairs[number_of_chairs];
    sem_t ready_semaphores[num_students];
    sem_t done_semaphores[num_students];

    waiting_queue = hallway_chairs;
    student_ready = ready_semaphores;
    help_done = done_semaphores;

    pthread_mutex_init(&mutex, NULL);

    sem_init(&students_sem, 0, 0);

    // Initialize semaphores for each student
    for (int i = 0; i < num_students; i++) {
        sem_init(&student_ready[i], 0, 0);
        sem_init(&help_done[i], 0, 0);
    }

    // Create TA thread
    pthread_create(&ta, NULL, ta_thread, NULL);

    // Create student threads
    for (int i = 0; i < num_students; i++) {
        student_ids[i] = i;
        pthread_create(&students[i], NULL, student_thread, &student_ids[i]);
    }

    // Wait until all student threads have finished
    for (int i = 0; i < num_students; i++) {
        pthread_join(students[i], NULL);
    }

    pthread_mutex_lock(&mutex);
    all_students_done = true;
    pthread_mutex_unlock(&mutex);

    // Alert the TA that all students are done
    sem_post(&students_sem);

    // Wait for the TA thread to finish
    pthread_join(ta, NULL);

    // Remove semaphores and mutexes
    pthread_mutex_destroy(&mutex);
    sem_destroy(&students_sem);

    for (int i = 0; i < num_students; i++) {
        sem_destroy(&student_ready[i]);
        sem_destroy(&help_done[i]);
    }

    return 0;
}
