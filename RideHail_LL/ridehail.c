#include "ridehail.h"

#define MAX_PAIRS 1000

static int booking_counter = 1;

static float distance(int x1, int y1, int x2, int y2)
{
    float dx = x1 - x2;
    float dy = y1 - y2;
    return sqrtf(dx * dx + dy * dy);
}


void addDriver(Driver **head, int id, char name[], int type, int x, int y)
{
    if (id <= 0) {
        printf("Invalid Driver ID.\n");
        return;
    }

    if (type != CAB && type != BIKE) {
        printf("Invalid vehicle type.\n");
        return;
    }

    Driver *curr = *head;
    while (curr) {
        if (curr->id == id) {
            printf("Driver ID already exists.\n");
            return;
        }
        curr = curr->next;
    }

    Driver *node = malloc(sizeof(Driver));
    if (!node) {
        printf("Memory allocation failed.\n");
        return;
    }

    node->id = id;
    strcpy(node->name, name);
    node->type = type;
    node->loc.x = x;
    node->loc.y = y;
    node->status = FREE;
    node->earnings = 0;
    node->next = NULL;

    if (*head == NULL) *head = node;
    else {
        Driver *t = *head;
        while (t->next) t = t->next;
        t->next = node;
    }

    printf("Driver added.\n");
}

Driver *findDriver(Driver *head, int id)
{
    while (head) {
        if (head->id == id) return head;
        head = head->next;
    }
    return NULL;
}

void deleteDriver(Driver **head, int id)
{
    if (!*head) {
        printf("No drivers available.\n");
        return;
    }

    Driver *prev = NULL, *curr = *head;

    while (curr && curr->id != id) {
        prev = curr;
        curr = curr->next;
    }

    if (!curr) {
        printf("Driver not found.\n");
        return;
    }

    if (curr->status == BOOKED) {
        printf("Driver on ride. Cannot delete.\n");
        return;
    }

    if (!prev) *head = curr->next;
    else prev->next = curr->next;

    free(curr);
    printf("Driver deleted.\n");
}

void updateDriverLocation(Driver *head, int id, int x, int y)
{
    Driver *d = findDriver(head, id);
    if (!d) {
        printf("Driver not found.\n");
        return;
    }

    d->loc.x = x;
    d->loc.y = y;
    printf("Location updated.\n");
}

void showAvailable(Driver *head)
{
    if (!head) {
        printf("No drivers.\n");
        return;
    }

    int count = 0;
    while (head) {
        if (head->status == FREE) {
            printf("%d %s %s (%d,%d)\n",
                   head->id, head->name,
                   head->type == CAB ? "Cab" : "Bike",
                   head->loc.x, head->loc.y);
            count++;
        }
        head = head->next;
    }

    if (!count) printf("All drivers busy.\n");
}

// PASSENGER 

void addPassenger(Passenger **head, int id, char name[], char mobile[])
{
    if (id <= 0) {
        printf("Invalid Passenger ID.\n");
        return;
    }

    Passenger *curr = *head;
    while (curr) {
        if (curr->id == id) {
            printf("Duplicate ID.\n");
            return;
        }
        if (strcmp(curr->mobile, mobile) == 0) {
            printf("Mobile exists.\n");
            return;
        }
        curr = curr->next;
    }

    Passenger *node = malloc(sizeof(Passenger));
    if (!node) {
        printf("Memory error.\n");
        return;
    }

    node->id = id;
    strcpy(node->name, name);
    strcpy(node->mobile, mobile);
    node->rides = 0;
    node->next = NULL;

    if (!*head) *head = node;
    else {
        Passenger *t = *head;
        while (t->next) t = t->next;
        t->next = node;
    }

    printf("Passenger with ID %d added.\n", id);
}

Passenger *findPassenger(Passenger *head, int id)
{
    while (head) {
        if (head->id == id) return head;
        head = head->next;
    }
    return NULL;
}


Driver *findNearest(Driver *head, int x, int y, int type)
{
    Driver *best = NULL;
    float best_d = RADIUS + 1;

    while (head) {
        if (head->status == FREE &&
            (type == ANY || head->type == type)) {

            float d = distance(x, y, head->loc.x, head->loc.y);
            if (d <= RADIUS && d < best_d) {
                best = head;
                best_d = d;
            }
        }
        head = head->next;
    }
    return best;
}

int requestRide(Driver *dh, Passenger *ph, Booking **bh,
                int pid, int x, int y, int type)
{
    if (!dh) {
        printf("No drivers.\n");
        return -1;
    }

    Passenger *p = findPassenger(ph, pid);
    if (!p) {
        printf("Passenger not found.\n");
        return -1;
    }

    Driver *d = findNearest(dh, x, y, type);
    if (!d) {
        printf("No nearby driver.\n");
        return -1;
    }

    Booking *b = malloc(sizeof(Booking));
    if (!b) {
        printf("Memory error.\n");
        return -1;
    }

    b->bid = booking_counter++;
    b->did = d->id;
    b->pid = pid;
    b->type = d->type;
    b->dist = 0;
    b->fare = 0;
    b->time = b->bid;
    b->next = NULL;

    if (!*bh) *bh = b;
    else {
        Booking *t = *bh;
        while (t->next) t = t->next;
        t->next = b;
    }

    d->status = BOOKED;

    printf("Ride booked ID=%d\n", b->bid);
    printf("Passenger: %s\n", p->name);
    printf("Driver: %s (%s)\n", d->name, d->type == CAB ? "Cab" : "Bike");
    return b->bid;
}

void completeRide(Driver *dh, Passenger *ph, Booking *bh, int bid, float dist)
{
    if (dist <= 0) {
        printf("Invalid distance.\n");
        return;
    }

    while (bh && bh->bid != bid) bh = bh->next;

    if (!bh) {
        printf("Booking not found.\n");
        return;
    }

    if (bh->fare > 0) {
        printf("Already completed.\n");
        return;
    }

    Driver *d = findDriver(dh, bh->did);
    Passenger *p = findPassenger(ph, bh->pid);

    if (!d || !p) {
        printf("Data error.\n");
        return;
    }

    float rate = (bh->type == CAB) ? CAB_RATE : BIKE_RATE;
    float fare = dist * rate;

    bh->dist = dist;
    bh->fare = fare;

    d->earnings += fare;
    d->status = FREE;
    p->rides++;

    printf("Ride done. Fare=%.2f\n", fare);
}

void showBookings(Booking *head)
{
    if (!head) {
        printf("No bookings.\n");
        return;
    }

    while (head) {
        printf("%d %d %d %.2f %.2f\n",
               head->bid, head->did, head->pid,
               head->dist, head->fare);
        head = head->next;
    }
}

float calculateEarnings(Driver *dh, Booking *bh, int id)
{
    float total = 0;
    while (bh) {
        if (bh->did == id) total += bh->fare;
        bh = bh->next;
    }
    return total;
}

void showTopDrivers(Driver *dh, Booking *bh)
{
    if (!dh) {
        printf("No drivers.\n");
        return;
    }

    Driver *top = dh;
    float max = calculateEarnings(dh, bh, dh->id);

    dh = dh->next;

    while (dh) {
        float e = calculateEarnings(top, bh, dh->id);
        if (e > max) {
            max = e;
            top = dh;
        }
        dh = dh->next;
    }

    printf("Top Driver: %s %.2f\n", top->name, max);
}

void showFrequentPairs(Driver *dh, Passenger *ph, Booking *bh)
{
    int pd[MAX_PAIRS], pp[MAX_PAIRS], cnt[MAX_PAIRS];
    int size = 0;

    while (bh) {
        int found = -1;

        for (int i = 0; i < size; i++) {
            if (pd[i] == bh->did && pp[i] == bh->pid) {
                found = i;
                break;
            }
        }

        if (found != -1) cnt[found]++;
        else {
            if (size >= MAX_PAIRS) {
                printf("Too many pairs.\n");
                return;
            }
            pd[size] = bh->did;
            pp[size] = bh->pid;
            cnt[size] = 1;
            size++;
        }

        bh = bh->next;
    }

    if (!size) {
        printf("No data.\n");
        return;
    }

    int max = 0;
    for (int i = 1; i < size; i++)
        if (cnt[i] > cnt[max]) max = i;

    Driver *d = findDriver(dh, pd[max]);
    Passenger *p = findPassenger(ph, pp[max]);

    printf("Frequent Pair: %s & %s (%d rides)\n",
           p ? p->name : "?",
           d ? d->name : "?",
           cnt[max]);
}

void freeDrivers(Driver **head)
{
    while (*head) {
        Driver *t = *head;
        *head = (*head)->next;
        free(t);
    }
}

void freePassengers(Passenger **head)
{
    while (*head) {
        Passenger *t = *head;
        *head = (*head)->next;
        free(t);
    }
}

void freeBookings(Booking **head)
{
    while (*head) {
        Booking *t = *head;
        *head = (*head)->next;
        free(t);
    }
}

void rewriteDriversToFile(Driver *head, const char *file)
{
    FILE *fp = fopen(file, "w");  // overwrite mode
    if (!fp) {
        printf("Error opening file.\n");
        return;
    }

    while (head) {
        fprintf(fp, "%d %s %d %d %d\n",
                head->id, head->name,
                head->type,
                head->loc.x, head->loc.y);
        head = head->next;
    }

    fclose(fp);
}

void loadDrivers(Driver **head, const char *file)
{
    FILE *fp = fopen(file, "r");
    if (!fp) {
        printf("No driver file found.\n");
        return;
    }

    int id, type, x, y;
    char name[NAME_LEN];
    char line[256];

    while (fgets(line, sizeof(line), fp)) {

        
        if (sscanf(line, "%d %49s %d %d %d", &id, name, &type, &x, &y) != 5) {
            continue;
        }

        if (findDriver(*head, id)) {
            printf("Duplicate Driver ID %d skipped.\n", id);
            continue;
        }

        addDriver(head, id, name, type, x, y);
    }

    fclose(fp);
}

void loadPassengers(Passenger **head, const char *file)
{
    FILE *fp = fopen(file, "r");
    if (!fp) {
        printf("No passenger file found.\n");
        return;
    }

    int id;
    char name[NAME_LEN], mobile[MOBILE_LEN];
    char line[256];

    while (fgets(line, sizeof(line), fp)) {
        if (sscanf(line, "%d %49s %9s", &id, name, mobile) != 3) {
            continue;
        }
        addPassenger(head, id, name, mobile);
    }

    fclose(fp);
}

void loadBookings(Driver *dh, Passenger *ph, Booking **bh, const char *file)
{
    FILE *fp = fopen(file, "r");
    if (!fp) {
        printf("No booking file found.\n");
        return;
    }

    int bid, did, pid, type;
    float dist;

    while (fscanf(fp, "%d %d %d %d %f", &bid, &did, &pid, &type, &dist) == 5) {

        Booking *b = malloc(sizeof(Booking));
        if (!b) break;

        b->bid = bid;
        b->did = did;
        b->pid = pid;
        b->type = type;
        b->dist = dist;
        b->fare = dist * (type == CAB ? CAB_RATE : BIKE_RATE);
        b->time = bid;
        b->next = NULL;

        if (*bh == NULL) *bh = b;
        else {
            Booking *t = *bh;
            while (t->next) t = t->next;
            t->next = b;
        }

        Driver *d = findDriver(dh, did);
        Passenger *p = findPassenger(ph, pid);

        if (d) d->earnings += b->fare;
        if (p) p->rides++;
    }

    fclose(fp);
}

void saveDriverToFile(Driver *d, const char *file)
{
    FILE *fp = fopen(file, "a");
    if (!fp) return;


    fprintf(fp, "\n%d %s %d %d %d",
            d->id, d->name, d->type, d->loc.x, d->loc.y);

    fclose(fp);
}

void savePassengerToFile(Passenger *p, const char *file)
{
    FILE *fp = fopen(file, "a");
    if (!fp) return;

    fprintf(fp, "%d %s %s\n",
            p->id, p->name, p->mobile);

    fclose(fp);
}

void saveBookings(Booking *bh, const char *file)
{
    FILE *fp = fopen(file, "w");
    if (!fp) return;

    fprintf(fp, "# booking_id  d_ID  p_ID  type  distance\n");

    while (bh) {
        fprintf(fp, "%d %d %d %d %.2f\n",
                bh->bid, bh->did, bh->pid, bh->type, bh->dist);
        bh = bh->next;
    }

    fclose(fp);
}