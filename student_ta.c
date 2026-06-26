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

#define NUMBER_OF_CHAIRS 3
#define MAX_HELP_SESSIONS 3

int num_students;

// Shared waiting room data
int waiting_students = 0;
int waiting_queue[NUMBER_OF_CHAIRS];
int next_seat = 0;
int next_help = 0;

// Used to stop the TA thread at the end
int all_students_done = 0;

// Mutex lock protects shared variables
pthread_mutex_t mutex;

// Semaphores
sem_t students_sem;      // Counts students waiting for help
sem_t *student_ready;    // TA signals specific student to come in
sem_t *help_done;        // TA signals specific student that help is finished

// We're using random sleep to simulate students programming or the TA helping for a random amount of time 
void random_sleep(unsigned int *seed, int max_seconds) {
    int sleep_time = (rand_r(seed) % max_seconds) + 1;
    sleep(sleep_time);
}

void *ta_thread(void *arg) {
    unsigned int seed = time(NULL);

    while (1) {
        // TA sleeps here if no students are waiting
        sem_wait(&students_sem);

        pthread_mutex_lock(&mutex);

        // If all students are finished and nobody is waiting, TA can stop
        if (all_students_done && waiting_students == 0) {
            pthread_mutex_unlock(&mutex);
            break;
        }

        // Take the next waiting student from the queue
        int student_id = waiting_queue[next_help];
        next_help = (next_help + 1) % NUMBER_OF_CHAIRS;
        waiting_students--;

        printf("TA starts helping Student %d. Waiting students left: %d\n",
               student_id, waiting_students);

        pthread_mutex_unlock(&mutex);

        // Tell this student to enter the office
        sem_post(&student_ready[student_id]);

        // Simulate helping the student
        random_sleep(&seed, 3);

        printf("TA finished helping Student %d.\n", student_id);

        // Tell the student that help is finished
        sem_post(&help_done[student_id]);
    }

    printf("TA goes home. Office hours are over.\n");
    return NULL;
}

void *student_thread(void *arg) {
    int student_id = *(int *)arg;
    unsigned int seed = time(NULL) + student_id;

    int help_received = 0;

    while (help_received < MAX_HELP_SESSIONS) {
        // Student programs for a random amount of time
        printf("Student %d is programming.\n", student_id);
        random_sleep(&seed, 5);

        printf("Student %d needs help from the TA.\n", student_id);

        pthread_mutex_lock(&mutex);

        if (waiting_students < NUMBER_OF_CHAIRS) {
            // Student takes a hallway chair
            waiting_queue[next_seat] = student_id;
            next_seat = (next_seat + 1) % NUMBER_OF_CHAIRS;
            waiting_students++;

            printf("Student %d sits in the hallway. Waiting students: %d\n",
                   student_id, waiting_students);

            // Wake up the TA or notify TA that a student is waiting
            sem_post(&students_sem);

            pthread_mutex_unlock(&mutex);

            // Wait until TA calls this student into the office
            sem_wait(&student_ready[student_id]);

            printf("Student %d is getting help.\n", student_id);

            // Wait until TA finishes helping
            sem_wait(&help_done[student_id]);

            printf("Student %d leaves the TA office.\n", student_id);

            help_received++;
        } else {
            // No chairs are available
            printf("Student %d found no empty chairs and will come back later.\n",
                   student_id);

            pthread_mutex_unlock(&mutex);
        }
    }

    printf("Student %d is done for the day.\n", student_id);
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Usage: %s <number_of_students>\n", argv[0]);
        return 1;
    }

    num_students = atoi(argv[1]);

    if (num_students <= 0) {
        printf("Please enter a valid number of students.\n");
        return 1;
    }

    pthread_t ta;
    pthread_t *students = malloc(num_students * sizeof(pthread_t));
    int *student_ids = malloc(num_students * sizeof(int));

    student_ready = malloc(num_students * sizeof(sem_t));
    help_done = malloc(num_students * sizeof(sem_t));

    pthread_mutex_init(&mutex, NULL);

    sem_init(&students_sem, 0, 0);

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

    // Wait for all students to finish
    for (int i = 0; i < num_students; i++) {
        pthread_join(students[i], NULL);
    }

    // Tell TA that all students are done
    pthread_mutex_lock(&mutex);
    all_students_done = 1;
    pthread_mutex_unlock(&mutex);

    // Wake TA in case TA is sleeping
    sem_post(&students_sem);

    // Wait for TA to finish
    pthread_join(ta, NULL);

    // Clean up
    pthread_mutex_destroy(&mutex);
    sem_destroy(&students_sem);

    for (int i = 0; i < num_students; i++) {
        sem_destroy(&student_ready[i]);
        sem_destroy(&help_done[i]);
    }

    free(students);
    free(student_ids);
    free(student_ready);
    free(help_done);

    return 0;
}