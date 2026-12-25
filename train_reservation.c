#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>

#define TRAIN_COUNT 3
#define MAX_SEATS 5
#define NAME_LEN 60
#define LINE_LEN 256

typedef struct Booking {
    int pnr;
    int age;
    int seatNumber;
    char name[NAME_LEN];
    struct Booking *next;
} Booking;

typedef struct WaitNode {
    int pnr;
    int age;
    char name[NAME_LEN];
    struct WaitNode *next;
} WaitNode;

typedef struct {
    int number;
    char name[NAME_LEN];
    char source[NAME_LEN];
    char destination[NAME_LEN];
    int fare;
    int capacity;
    int bookedCount;
    int seatTaken[MAX_SEATS];
    Booking *bookings;
    WaitNode *waitFront;
    WaitNode *waitRear;
} Train;

static Train trains[TRAIN_COUNT] = {
    {.number = 1201, .name = "Howrah Rajdhani", .source = "Howrah", .destination = "New Delhi", .fare = 1850, .capacity = 3},
    {.number = 1202, .name = "Kolkata Mumbai Express", .source = "Kolkata", .destination = "Mumbai", .fare = 1450, .capacity = 3},
    {.number = 1234, .name = "Kolkata Chennai Mail", .source = "Kolkata", .destination = "Chennai", .fare = 1250, .capacity = 3}
};

static int nextPnr = 1001;

static int readInt(const char *prompt) {
    char line[LINE_LEN];
    char *end;
    long value;
    for (;;) {
        printf("%s", prompt);
        if (!fgets(line, sizeof(line), stdin)) {
            printf("\nInput ended. Exiting.\n");
            exit(0);
        }
        errno = 0;
        value = strtol(line, &end, 10);
        while (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n') end++;
        if (end == line || *end != '\0' || errno == ERANGE || value < INT_MIN || value > INT_MAX) {
            printf("Invalid input. Please enter a whole number.\n");
            continue;
        }
        return (int)value;
    }
}

static void readText(const char *prompt, char *destination, size_t size) {
    size_t length;
    for (;;) {
        printf("%s", prompt);
        if (!fgets(destination, (int)size, stdin)) {
            printf("\nInput ended. Exiting.\n");
            exit(0);
        }
        length = strlen(destination);
        if (length > 0 && destination[length - 1] == '\n') destination[length - 1] = '\0';
        else {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {}
        }
        if (destination[0] != '\0') return;
        printf("This field cannot be empty. Please try again.\n");
    }
}

static Train *findTrain(int trainNumber) {
    int x;
    for (x = 0; x < TRAIN_COUNT; x++) {
        if (trains[x].number == trainNumber) return &trains[x];
    }
    return NULL;
}

static int findFreeSeat(const Train *train) {
    int x;
    for (x = 0; x < train->capacity; x++) {
        if (!train->seatTaken[x]) return x + 1;
    }
    return 0;
}

static void addBooking(Train *train, Booking *booking) {
    booking->next = train->bookings;
    train->bookings = booking;
    train->seatTaken[booking->seatNumber - 1] = 1;
    train->bookedCount++;
}

static Booking *createBooking(int pnr, const char *name, int age, int seatNumber) {
    Booking *booking = (Booking *)malloc(sizeof(Booking));
    if (!booking) return NULL;
    booking->pnr = pnr;
    booking->age = age;
    booking->seatNumber = seatNumber;
    snprintf(booking->name, sizeof(booking->name), "%s", name);
    booking->next = NULL;
    return booking;
}

static void enqueueWaitlist(Train *train, int pnr, const char *name, int age) {
    WaitNode *node = (WaitNode *)malloc(sizeof(WaitNode));
    if (!node) {
        printf("Memory allocation failed. The request could not be added.\n");
        return;
    }
    node->pnr = pnr;
    node->age = age;
    snprintf(node->name, sizeof(node->name), "%s", name);
    node->next = NULL;
    if (train->waitRear == NULL) train->waitFront = train->waitRear = node;
    else {
        train->waitRear->next = node;
        train->waitRear = node;
    }
    printf("No seats are available. PNR %d has been added to the waiting list.\n", pnr);
}

static void showTrains(void) {
    int x;
    printf("\n%-8s %-26s %-14s %-14s %-8s %-8s\n", "Train", "Train name", "From", "To", "Fare", "Seats");
    printf("-----------------------------------------------------------------------------------------\n");
    for (x = 0; x < TRAIN_COUNT; x++) {
        Train *t = &trains[x];
        printf("%-8d %-26s %-14s %-14s Rs.%-5d %d/%d\n", t->number, t->name, t->source, t->destination,
               t->fare, t->capacity - t->bookedCount, t->capacity);
    }
}

static void bookTicket(void) {
    int trainNumber, age, pnr, seat;
    char name[NAME_LEN];
    Train *train;
    Booking *booking;

    showTrains();
    trainNumber = readInt("Enter train number: ");
    train = findTrain(trainNumber);
    if (!train) {
        printf("Train number not found. Please choose a listed train.\n");
        return;
    }
    readText("Passenger name: ", name, sizeof(name));
    age = readInt("Passenger age: ");
    if (age < 1 || age > 120) {
        printf("Please enter an age between 1 and 120. Booking cancelled.\n");
        return;
    }

    pnr = nextPnr++;
    seat = findFreeSeat(train);
    if (seat == 0) {
        enqueueWaitlist(train, pnr, name, age);
        return;
    }
    booking = createBooking(pnr, name, age, seat);
    if (!booking) {
        printf("Memory allocation failed. Booking could not be completed.\n");
        return;
    }
    addBooking(train, booking);
    printf("\nBOOKING CONFIRMED\nPNR: %d\nPassenger: %s\nTrain: %d - %s\nSeat: %d\nFare: Rs.%d\n",
           pnr, name, train->number, train->name, seat, train->fare);
}

static int removeWaitlisted(Train *train, int pnr) {
    WaitNode *current = train->waitFront;
    WaitNode *previous = NULL;
    while (current) {
        if (current->pnr == pnr) {
            if (previous) previous->next = current->next;
            else train->waitFront = current->next;
            if (train->waitRear == current) train->waitRear = previous;
            free(current);
            return 1;
        }
        previous = current;
        current = current->next;
    }
    return 0;
}

static void promoteNextWaitlisted(Train *train) {
    WaitNode *waiter;
    Booking *booking;
    int seat;
    if (!train->waitFront) return;

    waiter = train->waitFront;
    seat = findFreeSeat(train);
    if (seat == 0) return;
    booking = createBooking(waiter->pnr, waiter->name, waiter->age, seat);
    if (!booking) {
        printf("Warning: a waiting passenger could not be promoted because memory allocation failed.\n");
        return;
    }
    train->waitFront = waiter->next;
    if (!train->waitFront) train->waitRear = NULL;
    addBooking(train, booking);
    printf("Waiting-list promotion: %s (PNR %d) is now confirmed with seat %d on train %d.\n",
           waiter->name, waiter->pnr, seat, train->number);
    free(waiter);
}

static void cancelReservation(void) {
    int pnr, x;
    printf("\nEnter the PNR to cancel. This can be a confirmed or waiting-list PNR.\n");
    pnr = readInt("PNR: ");
    for (x = 0; x < TRAIN_COUNT; x++) {
        Train *train = &trains[x];
        Booking *current = train->bookings;
        Booking *previous = NULL;
        while (current) {
            if (current->pnr == pnr) {
                int releasedSeat = current->seatNumber;
                if (previous) previous->next = current->next;
                else train->bookings = current->next;
                train->seatTaken[releasedSeat - 1] = 0;
                train->bookedCount--;
                printf("Confirmed booking PNR %d cancelled. Seat %d released on train %d.\n", pnr, releasedSeat, train->number);
                free(current);
                promoteNextWaitlisted(train);
                return;
            }
            previous = current;
            current = current->next;
        }
        if (removeWaitlisted(train, pnr)) {
            printf("Waiting-list request PNR %d cancelled on train %d.\n", pnr, train->number);
            return;
        }
    }
    printf("No active reservation or waiting-list request was found for PNR %d.\n", pnr);
}

static void showReservations(void) {
    int x, found = 0;
    printf("\nCONFIRMED RESERVATIONS\n");
    printf("%-8s %-22s %-6s %-8s %-8s\n", "PNR", "Passenger", "Age", "Train", "Seat");
    printf("--------------------------------------------------------------\n");
    for (x = 0; x < TRAIN_COUNT; x++) {
        Booking *current = trains[x].bookings;
        while (current) {
            found = 1;
            printf("%-8d %-22s %-6d %-8d %-8d\n", current->pnr, current->name, current->age,
                   trains[x].number, current->seatNumber);
            current = current->next;
        }
    }
    if (!found) printf("No confirmed reservations yet.\n");
}

static void showWaitingLists(void) {
    int x;
    printf("\nWAITING LISTS (FIFO ORDER: FRONT TO REAR)\n");
    for (x = 0; x < TRAIN_COUNT; x++) {
        WaitNode *current = trains[x].waitFront;
        printf("Train %d - %s: ", trains[x].number, trains[x].name);
        if (!current) {
            printf("empty\n");
            continue;
        }
        while (current) {
            printf("[%d, %s]", current->pnr, current->name);
            if (current->next) printf(" -> ");
            current = current->next;
        }
        printf("\n");
    }
}

static void freeAllMemory(void) {
    int x;
    for (x = 0; x < TRAIN_COUNT; x++) {
        Booking *booking = trains[x].bookings;
        WaitNode *waiter = trains[x].waitFront;
        while (booking) {
            Booking *next = booking->next;
            free(booking);
            booking = next;
        }
        while (waiter) {
            WaitNode *next = waiter->next;
            free(waiter);
            waiter = next;
        }
        trains[x].bookings = NULL;
        trains[x].waitFront = trains[x].waitRear = NULL;
    }
}

int main(void) {
    int choice;
    printf("====================================================\n");
    printf("          TRAIN RESERVATION SYSTEM\n");
    printf("  DSA Mini Project: Arrays, Linked Lists and Queues\n");
    printf("====================================================\n");
    for (;;) {
        printf("\nMAIN MENU\n");
        printf("1. View trains and seat availability\n");
        printf("2. Book a ticket\n");
        printf("3. Cancel a reservation / waiting-list request\n");
        printf("4. View confirmed reservations\n");
        printf("5. View waiting lists\n");
        printf("6. Exit\n");
        choice = readInt("Choose an option: ");
        switch (choice) {
            case 1: showTrains(); break;
            case 2: bookTicket(); break;
            case 3: cancelReservation(); break;
            case 4: showReservations(); break;
            case 5: showWaitingLists(); break;
            case 6:
                freeAllMemory();
                printf("Thank you for using the Train Reservation System.\n");
                return 0;
            default: printf("Invalid menu option. Choose a number from 1 to 6.\n");
        }
    }
}
