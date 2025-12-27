#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

typedef struct Node {
    long data;
    struct Node* next;
} Node;


typedef struct LinkedList {
    Node* head;          
    int max_size;        
    int current_size;    
} LinkedList;

Node* createNode(int value) {
    Node* newNode = (Node*)malloc(sizeof(Node));
    if (!newNode) {
        perror("Failed to allocate node");
        exit(1);
    }
    newNode->data = value;
    newNode->next = NULL;
    return newNode;
}

LinkedList* createLinkedList(int max_size) {
    LinkedList* list = (LinkedList*)malloc(sizeof(LinkedList));
    
    if (list == NULL) {
        perror("Failed to allocate LinkedList structure");
        exit(1);
    }

    list->head = NULL;
    list->max_size = max_size;
    list->current_size = 0;

    return list;
}

// Returns 1 on success, 0 on failure (list full)
int append(LinkedList* list, int value) {
    if (list->current_size >= list->max_size) {
        printf("Error: List is full! Cannot add %d.\n", value);
        return 0;
    }

    Node* newNode = createNode(value);

    if (list->head == NULL) {
        list->head = newNode;
    } else {
        Node* current = list->head;
        while (current->next != NULL) {
            current = current->next;
        }
        current->next = newNode;
    }

    list->current_size++;
    return 1; 
}

// Returns -1 (or handles error) if list is empty.
int removeHead(LinkedList* list) {
    if (list->head == NULL) {
        printf("Error: Try to remove head from empty list\n");
        return -1; 
    }

    Node* tempNode = list->head;       
    int value = tempNode->data;        

    list->head = tempNode->next;      
    free(tempNode);                    
    list->current_size--;              
    
    return value;
}

long sumList(LinkedList* list) {
    long sum = 0;
    Node* current = list->head;
    
    while (current != NULL) {
        sum += current->data;
        current = current->next;
    }
    
    return sum;
}

void freeLinkedList(LinkedList* list) {
    Node* current = list->head;
    Node* temp;

    while (current != NULL) {
        temp = current;
        current = current->next;
        free(temp);
    }

    free(list);
    //printf("List memory freed.\n");
}

typedef struct QueueOS {
    LinkedList* list;          
    pthread_mutex_t lock;      
    pthread_cond_t not_full;   
    pthread_cond_t not_empty;  
} QueueOS;

void queueos_init(struct QueueOS* q, int max) {
    q->list = createLinkedList(max);

    if (pthread_mutex_init(&q->lock, NULL) != 0) {
        perror("Mutex init failed");
        exit(1);
    }

    if (pthread_cond_init(&q->not_full, NULL) != 0 || 
        pthread_cond_init(&q->not_empty, NULL) != 0) {
        perror("Cond var init failed");
        exit(1);
    }
}

void queueos_destroy(struct QueueOS* q) {
    pthread_mutex_destroy(&q->lock);
    pthread_cond_destroy(&q->not_full);
    pthread_cond_destroy(&q->not_empty);

    freeLinkedList(q->list);
}

void queueos_enqueue(struct QueueOS* q, long val) {
    pthread_mutex_lock(&q->lock);

    while (q->list->current_size >= q->list->max_size) {
        pthread_cond_wait(&q->not_full, &q->lock);
    }

    append(q->list, val);
    pthread_cond_signal(&q->not_empty);
    pthread_mutex_unlock(&q->lock);
}

long queueos_dequeue(struct QueueOS* q) {
    pthread_mutex_lock(&q->lock);

    while (q->list->current_size == 0) {
        pthread_cond_wait(&q->not_empty, &q->lock);
    }

    long returnVal = removeHead(q->list);
    pthread_cond_signal(&q->not_full);
    pthread_mutex_unlock(&q->lock);

    return returnVal;
}

int queueos_size(struct QueueOS* q) {
    pthread_mutex_lock(&q->lock);
    int size = q->list->current_size;
    pthread_mutex_unlock(&q->lock);

    return size;
}

long queueos_sum(struct QueueOS* q) {
    pthread_mutex_lock(&q->lock);
    long total = sumList(q->list);
    pthread_mutex_unlock(&q->lock);

    return total;
}
