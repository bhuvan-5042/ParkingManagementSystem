#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CAPACITY 5
#define DATA_FILE "parking_data.txt"

typedef struct Vehicle {
    char number[20];
    char owner[40];
    char type[20];
    struct Vehicle *next;
} Vehicle;

typedef struct QueueNode {
    Vehicle data;
    struct QueueNode *next;
} QueueNode;

typedef struct {
    QueueNode *front;
    QueueNode *rear;
} Queue;

typedef struct StackNode {
    Vehicle data;
    struct StackNode *next;
} StackNode;

Vehicle *parkedHead = NULL;
Queue waitingQueue = {NULL, NULL};
StackNode *exitTop = NULL;
int parkedCount = 0;

void copyVehicle(Vehicle *dest, const Vehicle *src) {
    strcpy(dest->number, src->number);
    strcpy(dest->owner, src->owner);
    strcpy(dest->type, src->type);
    dest->next = NULL;
}

int isDuplicate(const char *number) {
    Vehicle *p = parkedHead;
    QueueNode *q = waitingQueue.front;

    while (p != NULL) {
        if (strcmp(p->number, number) == 0) return 1;
        p = p->next;
    }

    while (q != NULL) {
        if (strcmp(q->data.number, number) == 0) return 1;
        q = q->next;
    }

    return 0;
}

void enqueue(Vehicle v) {
    QueueNode *node = (QueueNode *)malloc(sizeof(QueueNode));

    if (node == NULL) {
        printf("Memory allocation failed.\n");
        return;
    }

    copyVehicle(&node->data, &v);
    node->next = NULL;

    if (waitingQueue.rear == NULL) {
        waitingQueue.front = waitingQueue.rear = node;
    } else {
        waitingQueue.rear->next = node;
        waitingQueue.rear = node;
    }
}

int dequeue(Vehicle *v) {
    if (waitingQueue.front == NULL) return 0;

    QueueNode *temp = waitingQueue.front;
    copyVehicle(v, &temp->data);
    waitingQueue.front = waitingQueue.front->next;

    if (waitingQueue.front == NULL) waitingQueue.rear = NULL;

    free(temp);
    return 1;
}

void pushExit(Vehicle v) {
    StackNode *node = (StackNode *)malloc(sizeof(StackNode));

    if (node == NULL) return;

    copyVehicle(&node->data, &v);
    node->next = exitTop;
    exitTop = node;
}

void addToParking(Vehicle v) {
    Vehicle *node = (Vehicle *)malloc(sizeof(Vehicle));

    if (node == NULL) {
        printf("Memory allocation failed.\n");
        return;
    }

    copyVehicle(node, &v);
    node->next = parkedHead;
    parkedHead = node;
    parkedCount++;
}

void saveData(void) {
    FILE *fp = fopen(DATA_FILE, "w");

    if (fp == NULL) {
        printf("Warning: unable to save records.\n");
        return;
    }

    Vehicle *p = parkedHead;

    while (p != NULL) {
        fprintf(fp, "P|%s|%s|%s\n", p->number, p->owner, p->type);
        p = p->next;
    }

    QueueNode *q = waitingQueue.front;

    while (q != NULL) {
        fprintf(fp, "Q|%s|%s|%s\n",
                q->data.number, q->data.owner, q->data.type);
        q = q->next;
    }

    fclose(fp);
}

void loadData(void) {
    FILE *fp = fopen(DATA_FILE, "r");
    char line[150], status;
    Vehicle v;

    if (fp == NULL) return;

    while (fgets(line, sizeof(line), fp) != NULL) {
        if (sscanf(line, "%c|%19[^|]|%39[^|]|%19[^\n]",
                   &status, v.number, v.owner, v.type) == 4) {
            v.next = NULL;

            if (status == 'P' && parkedCount < CAPACITY) {
                addToParking(v);
            } else if (status == 'Q') {
                enqueue(v);
            }
        }
    }

    fclose(fp);
}

void registerVehicle(void) {
    Vehicle v;

    printf("Vehicle number: ");
    scanf("%19s", v.number);

    printf("Owner name (no spaces): ");
    scanf("%39s", v.owner);

    printf("Vehicle type (Car/Bike): ");
    scanf("%19s", v.type);

    v.next = NULL;

    if (isDuplicate(v.number)) {
        printf("Vehicle number already exists.\n");
        return;
    }

    if (parkedCount < CAPACITY) {
        addToParking(v);
        printf("Vehicle parked successfully. Slot allocated.\n");
    } else {
        enqueue(v);
        printf("Parking full. Vehicle added to waiting queue.\n");
    }

    saveData();
}

void vehicleExit(void) {
    char number[20];
    Vehicle *current = parkedHead, *previous = NULL;

    printf("Enter vehicle number to exit: ");
    scanf("%19s", number);

    while (current != NULL && strcmp(current->number, number) != 0) {
        previous = current;
        current = current->next;
    }

    if (current == NULL) {
        printf("Vehicle not found in parking area.\n");
        return;
    }

    Vehicle exited;
    copyVehicle(&exited, current);

    if (previous == NULL) parkedHead = current->next;
    else previous->next = current->next;

    free(current);
    parkedCount--;

    pushExit(exited);
    printf("Vehicle %s exited successfully.\n", exited.number);

    Vehicle nextVehicle;

    if (dequeue(&nextVehicle)) {
        addToParking(nextVehicle);
        printf("Waiting vehicle %s moved into the parking area.\n",
               nextVehicle.number);
    }

    saveData();
}

void displayParked(void) {
    Vehicle *p = parkedHead;
    int slot = 1;

    printf("\n--- PARKED VEHICLES ---\n");

    if (p == NULL) {
        printf("No vehicles currently parked.\n");
        return;
    }

    printf("%-6s %-15s %-18s %-12s\n",
           "Slot", "Number", "Owner", "Type");

    while (p != NULL) {
        printf("%-6d %-15s %-18s %-12s\n",
               slot++, p->number, p->owner, p->type);
        p = p->next;
    }

    printf("Occupied slots: %d/%d\n", parkedCount, CAPACITY);
}

void displayWaiting(void) {
    QueueNode *q = waitingQueue.front;
    int position = 1;

    printf("\n--- WAITING QUEUE (FIFO) ---\n");

    if (q == NULL) {
        printf("No vehicles in waiting queue.\n");
        return;
    }

    while (q != NULL) {
        printf("%d. %s - %s (%s)\n", position++,
               q->data.number, q->data.owner, q->data.type);
        q = q->next;
    }
}

void displayRecentExits(void) {
    StackNode *s = exitTop;
    int count = 1;

    printf("\n--- RECENTLY EXITED VEHICLES (LIFO) ---\n");

    if (s == NULL) {
        printf("No exit records in this session.\n");
        return;
    }

    while (s != NULL) {
        printf("%d. %s - %s\n", count++, s->data.number,
               s->data.owner);
        s = s->next;
    }
}

void searchVehicle(void) {
    char number[20];
    Vehicle *p = parkedHead;
    QueueNode *q = waitingQueue.front;

    printf("Enter vehicle number to search: ");
    scanf("%19s", number);

    while (p != NULL) {
        if (strcmp(p->number, number) == 0) {
            printf("Vehicle found in parking area. Owner: %s, Type: %s\n",
                   p->owner, p->type);
            return;
        }

        p = p->next;
    }

    while (q != NULL) {
        if (strcmp(q->data.number, number) == 0) {
            printf("Vehicle found in waiting queue.\n");
            return;
        }

        q = q->next;
    }

    printf("Vehicle record not found.\n");
}

void freeMemory(void) {
    Vehicle *p;

    while (parkedHead != NULL) {
        p = parkedHead;
        parkedHead = parkedHead->next;
        free(p);
    }

    QueueNode *q;

    while (waitingQueue.front != NULL) {
        q = waitingQueue.front;
        waitingQueue.front = waitingQueue.front->next;
        free(q);
    }

    StackNode *s;

    while (exitTop != NULL) {
        s = exitTop;
        exitTop = exitTop->next;
        free(s);
    }
}

int main(void) {
    int choice;
    loadData();

    do {
        printf("\n====== PARKING MANAGEMENT SYSTEM ======\n");
        printf("1. Register / Park Vehicle\n");
        printf("2. Vehicle Exit\n");
        printf("3. Display Parked Vehicles\n");
        printf("4. Display Waiting Queue\n");
        printf("5. Display Recent Exits\n");
        printf("6. Search Vehicle\n");
        printf("7. Save and Exit\n");
        printf("Enter your choice: ");

        if (scanf("%d", &choice) != 1) {
            printf("Invalid input. Please enter a number.\n");
            while (getchar() != '\n');
            choice = 0;
            continue;
        }

        switch (choice) {
            case 1: registerVehicle(); break;
            case 2: vehicleExit(); break;
            case 3: displayParked(); break;
            case 4: displayWaiting(); break;
            case 5: displayRecentExits(); break;
            case 6: searchVehicle(); break;
            case 7:
                saveData();
                printf("Records saved. Thank you!\n");
                break;
            default:
                printf("Invalid choice. Select from 1 to 7.\n");
        }

    } while (choice != 7);

    freeMemory();
    return 0;
}