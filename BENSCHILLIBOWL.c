#include "BENSCHILLIBOWL.h"

#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include <time.h>

/* --------------------------------------------------------------------------
   GLOBAL MENU DEFINITIONS
   -------------------------------------------------------------------------- */
MenuItem BENSCHILLIBOWLMenu[] = { 
    "BensChilli", 
    "BensHalfSmoke", 
    "BensHotDog", 
    "BensChilliCheeseFries", 
    "BensShake",
    "BensHotCakes",
    "BensCake",
    "BensHamburger",
    "BensVeggieBurger",
    "BensOnionRings",
};
int BENSCHILLIBOWLMenuLength = 10;

/* Global restaurant pointer declared in main.c */
extern BENSCHILLIBOWL* bcb;

/* --------------------------------------------------------------------------
   HELPER FUNCTION DECLARATIONS
   -------------------------------------------------------------------------- */
bool IsEmpty(BENSCHILLIBOWL* bcb);
bool IsFull(BENSCHILLIBOWL* bcb);
void AddOrderToBack(Order **orders, Order *order);

/* --------------------------------------------------------------------------
   PICK RANDOM MENU ITEM
   -------------------------------------------------------------------------- */
MenuItem PickRandomMenuItem() {
    int idx = rand() % BENSCHILLIBOWLMenuLength;
    return BENSCHILLIBOWLMenu[idx];
}

/* --------------------------------------------------------------------------
   OPEN RESTAURANT
   -------------------------------------------------------------------------- */
BENSCHILLIBOWL* OpenRestaurant(int max_size, int expected_num_orders) {
    BENSCHILLIBOWL* r = malloc(sizeof(BENSCHILLIBOWL));
    if (r == NULL) {
        perror("Failed to allocate restaurant");
        exit(1);
    }

    r->orders = NULL;
    r->current_size = 0;
    r->max_size = max_size;
    r->next_order_number = 1;
    r->orders_handled = 0;
    r->expected_num_orders = expected_num_orders;

    pthread_mutex_init(&(r->mutex), NULL);
    pthread_cond_init(&(r->can_add_orders), NULL);
    pthread_cond_init(&(r->can_get_orders), NULL);

    printf("Restaurant is open!\n");
    return r;
}

/* --------------------------------------------------------------------------
   CLOSE RESTAURANT
   Waits for all orders to be handled before cleaning up.
   -------------------------------------------------------------------------- */
void CloseRestaurant(BENSCHILLIBOWL* bcb) {
    pthread_mutex_lock(&bcb->mutex);

    while (bcb->orders_handled < bcb->expected_num_orders) {
        pthread_cond_wait(&bcb->can_get_orders, &bcb->mutex);
    }

    pthread_mutex_unlock(&bcb->mutex);

    printf("Restaurant is closed!\n");

    pthread_mutex_destroy(&(bcb->mutex));
    pthread_cond_destroy(&(bcb->can_add_orders));
    pthread_cond_destroy(&(bcb->can_get_orders));

    free(bcb);
}

/* --------------------------------------------------------------------------
   ADD ORDER
   Adds an order to the back of the queue. Blocks if queue is full.
   -------------------------------------------------------------------------- */
int AddOrder(BENSCHILLIBOWL* bcb, Order* order) {
    pthread_mutex_lock(&bcb->mutex);

    while (IsFull(bcb)) {
        pthread_cond_wait(&bcb->can_add_orders, &bcb->mutex);
    }

    AddOrderToBack(&(bcb->orders), order);
    bcb->current_size++;
    bcb->next_order_number++;

    // Signal a cook that there’s work
    pthread_cond_signal(&bcb->can_get_orders);
    pthread_mutex_unlock(&bcb->mutex);

    return 0;
}

/* --------------------------------------------------------------------------
   GET ORDER
   Removes an order from the front of the queue. Returns NULL when finished.
   -------------------------------------------------------------------------- */
Order *GetOrder(BENSCHILLIBOWL* bcb) {
    pthread_mutex_lock(&bcb->mutex);

    while (IsEmpty(bcb) && bcb->orders_handled < bcb->expected_num_orders) {
        pthread_cond_wait(&bcb->can_get_orders, &bcb->mutex);
    }

    if (IsEmpty(bcb)) {
        pthread_mutex_unlock(&bcb->mutex);
        return NULL; 
    }

    Order *o = bcb->orders;
    bcb->orders = o->next;
    bcb->current_size--;
    bcb->orders_handled++;

    // Let customers know space freed up
    pthread_cond_signal(&bcb->can_add_orders);
    pthread_cond_broadcast(&bcb->can_get_orders);

    pthread_mutex_unlock(&bcb->mutex);
    return o;
}

/* --------------------------------------------------------------------------
   IS EMPTY
   -------------------------------------------------------------------------- */
bool IsEmpty(BENSCHILLIBOWL* bcb) {
    return bcb->current_size == 0;
}

/* --------------------------------------------------------------------------
   IS FULL
   -------------------------------------------------------------------------- */
bool IsFull(BENSCHILLIBOWL* bcb) {
    return bcb->current_size == bcb->max_size;
}

/* --------------------------------------------------------------------------
   ADD ORDER TO BACK
   Adds an order node to the end of a singly linked list queue.
   -------------------------------------------------------------------------- */
void AddOrderToBack(Order **orders, Order *order) {
    order->next = NULL;

    if (*orders == NULL) {
        *orders = order;
        return;
    }

    Order* temp = *orders;
    while (temp->next != NULL) {
        temp = temp->next;
    }
    temp->next = order;
}
