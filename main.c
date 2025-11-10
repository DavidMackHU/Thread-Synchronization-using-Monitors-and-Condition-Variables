#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <stdlib.h>
#include <time.h>
#include "BENSCHILLIBOWL.h"

#define BENSCHILLIBOWL_SIZE 100
#define NUM_CUSTOMERS 10
#define NUM_COOKS 3
#define ORDERS_PER_CUSTOMER 3
#define EXPECTED_NUM_ORDERS (NUM_CUSTOMERS * ORDERS_PER_CUSTOMER)

BENSCHILLIBOWL *bcb;

/* ---------------------- Customer Thread ---------------------- */
void* BENSCHILLIBOWLCustomer(void* tid) {
    int customer_id = (int)(long) tid;

    for (int i = 0; i < ORDERS_PER_CUSTOMER; i++) {
        Order* o = malloc(sizeof(Order));
        if (!o) {
            fprintf(stderr, "Customer %d: malloc(Order) failed\n", customer_id);
            pthread_exit(NULL);
        }

        o->customer_id = customer_id;
        o->menu_item = PickRandomMenuItem();
        o->next = NULL;

        printf("🧍 Customer #%d placing order %d: %s\n",
               customer_id, i + 1, o->menu_item);

        AddOrder(bcb, o);
        usleep(5000 + rand() % 5000); // brief delay for realism
    }

    pthread_exit(NULL);
}

/* ------------------------ Cook Thread ------------------------ */
void* BENSCHILLIBOWLCook(void* tid) {
    int cook_id = (int)(long) tid;
    int orders_fulfilled = 0;

    while (1) {
        Order* o = GetOrder(bcb);
        if (o == NULL) break;

        printf("👨‍🍳 Cook #%d fulfilled order for Customer #%d: %s\n",
               cook_id, o->customer_id, o->menu_item);

        orders_fulfilled++;
        free(o);
        usleep(5000 + rand() % 8000); // simulate cooking time
    }

    printf("✅ Cook #%d done, fulfilled %d orders\n", cook_id, orders_fulfilled);
    pthread_exit(NULL);
}

/* ---------------------------- main --------------------------- */
int main() {
    srand((unsigned int)time(NULL));

    bcb = OpenRestaurant(BENSCHILLIBOWL_SIZE, EXPECTED_NUM_ORDERS);

    pthread_t customers[NUM_CUSTOMERS];
    pthread_t cooks[NUM_COOKS];

    for (long i = 0; i < NUM_CUSTOMERS; i++) {
        pthread_create(&customers[i], NULL, BENSCHILLIBOWLCustomer, (void*)i);
    }

    for (long i = 0; i < NUM_COOKS; i++) {
        pthread_create(&cooks[i], NULL, BENSCHILLIBOWLCook, (void*)i);
    }

    for (int i = 0; i < NUM_CUSTOMERS; i++) {
        pthread_join(customers[i], NULL);
    }

    CloseRestaurant(bcb);

    for (int i = 0; i < NUM_COOKS; i++) {
        pthread_join(cooks[i], NULL);
    }

    return 0;
}
