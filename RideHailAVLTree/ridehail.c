#include "ridehail.h"

static int booking_counter = 1;

static float dist2D(int x1, int y1, int x2, int y2)
{
    float dx = (float)(x1 - x2);
    float dy = (float)(y1 - y2);
    return sqrtf(dx * dx + dy * dy);
}


static int drvHeight(AVLNodeDriver *n){
    return n ? n->height : 0;
}

static int drvBf(AVLNodeDriver *n){
    return n ? drvHeight(n->left) - drvHeight(n->right) : 0;
}

static void drvUpdateHeight(AVLNodeDriver *n)
{
    int lh = drvHeight(n->left);
    int rh = drvHeight(n->right);
    n->height = 1 + (lh > rh ? lh : rh);
}

// LL rotation: right-rotate at y (bf=+2)
static AVLNodeDriver *drvRotateRight(AVLNodeDriver *y)
{
    AVLNodeDriver *x = y->left;
    AVLNodeDriver *B = x->right;
    x->right = y;
    y->left  = B;
    drvUpdateHeight(y);
    drvUpdateHeight(x);
    return x;
}

// RR rotation: left-rotate at x (bf=-2)
static AVLNodeDriver *drvRotateLeft(AVLNodeDriver *x)
{
    AVLNodeDriver *y = x->right;
    AVLNodeDriver *B = y->left;
    y->left  = x;
    x->right = B;
    drvUpdateHeight(x);
    drvUpdateHeight(y);
    return y;
}

// Rebalance after insert/delete; returns the (possibly new) subtree root
static AVLNodeDriver *drvBalance(AVLNodeDriver *n)
{
    drvUpdateHeight(n);
    int bf = drvBf(n);

    if (bf == 2) {
        // Left-heavy: LL or LR case
        if (drvBf(n->left) < 0)
            n->left = drvRotateLeft(n->left); // LR: double rotation
        return drvRotateRight(n);
    }
    if (bf == -2) {
        // Right-heavy: RR or RL case
        if (drvBf(n->right) > 0)
            n->right = drvRotateRight(n->right); // RL: double rotation
        return drvRotateLeft(n);
    }
    return n; // already balanced
}

static AVLNodeDriver *drvNewNode(Driver d)
{
    AVLNodeDriver *n = malloc(sizeof(AVLNodeDriver));
    if (!n) { fprintf(stderr, "Out of memory\n"); exit(1); }
    n->key    = d.id;
    n->data   = d;
    n->height = 1;
    n->left   = n->right = NULL;
    return n;
}

static AVLNodeDriver *drvInsert(AVLNodeDriver *node, Driver d)
{
    if (!node) return drvNewNode(d);
    if (d.id < node->key)       node->left  = drvInsert(node->left,  d);
    else if (d.id > node->key)  node->right = drvInsert(node->right, d);
    else                        node->data  = d; // update existing key
    return drvBalance(node);
}

void avlDriverInsert(DriverTree *t, Driver d)
{
    t->root = drvInsert(t->root, d);
}

Driver *avlDriverSearch(AVLNodeDriver *node, int id)
{
    if (!node) return NULL;
    if (id == node->key) return &node->data;
    if (id  < node->key) return avlDriverSearch(node->left,  id);
    return                      avlDriverSearch(node->right, id);
}

// In-order successor: leftmost node in the right subtree
static AVLNodeDriver *drvMinNode(AVLNodeDriver *n)
{
    while (n->left) n = n->left;
    return n;
}

static AVLNodeDriver *drvDelete(AVLNodeDriver *node, int id)
{
    if (!node) return NULL;

    if (id < node->key) {
        node->left  = drvDelete(node->left,  id);
    } else if (id > node->key) {
        node->right = drvDelete(node->right, id);
    } else {
        // Node to delete found
        if (!node->left || !node->right) {
            // Zero or one child: replace with the non-null child
            AVLNodeDriver *child = node->left ? node->left : node->right;
            free(node);
            return child;
        }
        // Two children: replace with in-order successor, then delete successor
        AVLNodeDriver *succ = drvMinNode(node->right);
        node->key   = succ->key;
        node->data  = succ->data;
        node->right = drvDelete(node->right, succ->key);
    }
    return drvBalance(node);
}

void avlDriverDelete(DriverTree *t, int id)
{
    t->root = drvDelete(t->root, id);
}

void avlDriverFree(AVLNodeDriver *node)
{
    if (!node) return;
    avlDriverFree(node->left);
    avlDriverFree(node->right);
    free(node);
}


// PASSENGER AVL TREE  (same AVL rules, keyed on passenger id)

static int pasHeight(AVLNodePassenger *n) { return n ? n->height : 0; }
static int pasBf(AVLNodePassenger *n)
{
    return n ? pasHeight(n->left) - pasHeight(n->right) : 0;
}
static void pasUpdateHeight(AVLNodePassenger *n)
{
    int lh = pasHeight(n->left), rh = pasHeight(n->right);
    n->height = 1 + (lh > rh ? lh : rh);
}

static AVLNodePassenger *pasRotateRight(AVLNodePassenger *y)
{
    AVLNodePassenger *x = y->left;
    AVLNodePassenger *B = x->right;
    x->right = y; y->left = B;
    pasUpdateHeight(y); pasUpdateHeight(x);
    return x;
}
static AVLNodePassenger *pasRotateLeft(AVLNodePassenger *x)
{
    AVLNodePassenger *y = x->right;
    AVLNodePassenger *B = y->left;
    y->left = x; x->right = B;
    pasUpdateHeight(x); pasUpdateHeight(y);
    return y;
}
static AVLNodePassenger *pasBalance(AVLNodePassenger *n)
{
    pasUpdateHeight(n);
    int bf = pasBf(n);
    if (bf == 2) {
        if (pasBf(n->left) < 0) n->left = pasRotateLeft(n->left);
        return pasRotateRight(n);
    }
    if (bf == -2) {
        if (pasBf(n->right) > 0) n->right = pasRotateRight(n->right);
        return pasRotateLeft(n);
    }
    return n;
}

static AVLNodePassenger *pasNewNode(Passenger p)
{
    AVLNodePassenger *n = malloc(sizeof(AVLNodePassenger));
    if (!n) { fprintf(stderr, "Out of memory\n"); exit(1); }
    n->key = p.id; n->data = p; n->height = 1;
    n->left = n->right = NULL;
    return n;
}
static AVLNodePassenger *pasInsert(AVLNodePassenger *node, Passenger p)
{
    if (!node) return pasNewNode(p);
    if (p.id < node->key)      node->left  = pasInsert(node->left,  p);
    else if (p.id > node->key) node->right = pasInsert(node->right, p);
    else                       node->data  = p;
    return pasBalance(node);
}
void avlPassengerInsert(PassengerTree *t, Passenger p)
{
    t->root = pasInsert(t->root, p);
}

Passenger *avlPassengerSearch(AVLNodePassenger *node, int id)
{
    if (!node) return NULL;
    if (id == node->key) return &node->data;
    if (id  < node->key) return avlPassengerSearch(node->left,  id);
    return                      avlPassengerSearch(node->right, id);
}

void avlPassengerFree(AVLNodePassenger *node)
{
    if (!node) return;
    avlPassengerFree(node->left);
    avlPassengerFree(node->right);
    free(node);
}


// BOOKING AVL TREE 

static int bokHeight(AVLNodeBooking *n) { return n ? n->height : 0; }
static int bokBf(AVLNodeBooking *n)
{
    return n ? bokHeight(n->left) - bokHeight(n->right) : 0;
}
static void bokUpdateHeight(AVLNodeBooking *n)
{
    int lh = bokHeight(n->left), rh = bokHeight(n->right);
    n->height = 1 + (lh > rh ? lh : rh);
}
static AVLNodeBooking *bokRotateRight(AVLNodeBooking *y)
{
    AVLNodeBooking *x = y->left, *B = x->right;
    x->right = y; y->left = B;
    bokUpdateHeight(y); bokUpdateHeight(x);
    return x;
}
static AVLNodeBooking *bokRotateLeft(AVLNodeBooking *x)
{
    AVLNodeBooking *y = x->right, *B = y->left;
    y->left = x; x->right = B;
    bokUpdateHeight(x); bokUpdateHeight(y);
    return y;
}
static AVLNodeBooking *bokBalance(AVLNodeBooking *n)
{
    bokUpdateHeight(n);
    int bf = bokBf(n);
    if (bf == 2) {
        if (bokBf(n->left) < 0) n->left = bokRotateLeft(n->left);
        return bokRotateRight(n);
    }
    if (bf == -2) {
        if (bokBf(n->right) > 0) n->right = bokRotateRight(n->right);
        return bokRotateLeft(n);
    }
    return n;
}

static AVLNodeBooking *bokNewNode(Booking b)
{
    AVLNodeBooking *n = malloc(sizeof(AVLNodeBooking));
    if (!n) { fprintf(stderr, "Out of memory\n"); exit(1); }
    n->key = b.bid; n->data = b; n->height = 1;
    n->left = n->right = NULL;
    return n;
}
static AVLNodeBooking *bokInsert(AVLNodeBooking *node, Booking b)
{
    if (!node) return bokNewNode(b);
    if (b.bid < node->key)      node->left  = bokInsert(node->left,  b);
    else if (b.bid > node->key) node->right = bokInsert(node->right, b);
    else                        node->data  = b;
    return bokBalance(node);
}
void avlBookingInsert(BookingTree *t, Booking b)
{
    t->root = bokInsert(t->root, b);
}

Booking *avlBookingSearch(AVLNodeBooking *node, int id)
{
    if (!node) return NULL;
    if (id == node->key) return &node->data;
    if (id  < node->key) return avlBookingSearch(node->left,  id);
    return                      avlBookingSearch(node->right, id);
}

void avlBookingFree(AVLNodeBooking *node)
{
    if (!node) return;
    avlBookingFree(node->left);
    avlBookingFree(node->right);
    free(node);
}


static void inorderDrivers(AVLNodeDriver *node,
                            void (*visit)(Driver *d, void *ctx), void *ctx)
{
    if (!node) return;
    inorderDrivers(node->left, visit, ctx);
    visit(&node->data, ctx);
    inorderDrivers(node->right, visit, ctx);
}

static void inorderBookings(AVLNodeBooking *node,
                             void (*visit)(Booking *b, void *ctx), void *ctx)
{
    if (!node) return;
    inorderBookings(node->left, visit, ctx);
    visit(&node->data, ctx);
    inorderBookings(node->right, visit, ctx);
}

static void inorderPassengers(AVLNodePassenger *node,
                               void (*visit)(Passenger *p, void *ctx), void *ctx)
{
    if (!node) return;
    inorderPassengers(node->left, visit, ctx);
    visit(&node->data, ctx);
    inorderPassengers(node->right, visit, ctx);
}


static void cbShowAvailable(Driver *d, void *ctx)
{
    int *count = (int *)ctx;
    if (d->status == FREE) {
        printf("  [%d] %-20s %-4s (%d,%d)\n",
               d->id, d->name,
               d->type == CAB ? "Cab" : "Bike",
               d->loc.x, d->loc.y);
        (*count)++;
    }
}

typedef struct { int did; float total; } EarnCtx;
static void cbSumEarnings(Booking *b, void *ctx)
{
    EarnCtx *e = (EarnCtx *)ctx;
    if (b->did == e->did) e->total += b->fare;
}

static void cbPrintBooking(Booking *b, void *ctx)
{
    (void)ctx;
    char *status = (b->fare > 0) ? "DONE" : "ACTIVE";
    printf("  BID=%-4d DID=%-3d PID=%-3d Type=%-4s Dist=%.2f Fare=%.2f [%s]\n",
           b->bid, b->did, b->pid,
           b->type == CAB ? "Cab" : "Bike",
           b->dist, b->fare, status);
}

typedef struct {
    int     px, py;
    int     ptype;
    Driver *best;
    float   bestDist;
} NearestCtx;

static void cbFindNearest(Driver *d, void *ctx)
{
    NearestCtx *nc = (NearestCtx *)ctx;
    if (d->status != FREE) return;
    if (nc->ptype != ANY && d->type != nc->ptype) return;
    float dd = dist2D(nc->px, nc->py, d->loc.x, d->loc.y);
    if (dd <= RADIUS && dd < nc->bestDist) {
        nc->best     = d;
        nc->bestDist = dd;
    }
}

typedef struct { DriverTree *dt; BookingTree *bt;
                 Driver *top; float topEarn; } TopCtx;

static void cbFindTop(Driver *d, void *ctx)
{
    TopCtx  *tc = (TopCtx *)ctx;
    EarnCtx  ec = { d->id, 0.0f };
    inorderBookings(tc->bt->root, cbSumEarnings, &ec);
    if (ec.total > tc->topEarn) {
        tc->topEarn = ec.total;
        tc->top     = d;
    }
}

typedef struct {
    int pd[MAX_PAIRS], pp[MAX_PAIRS], cnt[MAX_PAIRS];
    int size;
} PairCtx;

static void cbCountPairs(Booking *b, void *ctx)
{
    PairCtx *pc = (PairCtx *)ctx;
    for (int i = 0; i < pc->size; i++) {
        if (pc->pd[i] == b->did && pc->pp[i] == b->pid) {
            pc->cnt[i]++;
            return;
        }
    }
    if (pc->size < MAX_PAIRS) {
        pc->pd[pc->size]  = b->did;
        pc->pp[pc->size]  = b->pid;
        pc->cnt[pc->size] = 1;
        pc->size++;
    }
}

static void cbWriteDriver(Driver *d, void *ctx)
{
    FILE *fp = (FILE *)ctx;
    fprintf(fp, "%d %s %d %d %d\n",
            d->id, d->name, d->type, d->loc.x, d->loc.y);
}

static void cbWriteBooking(Booking *b, void *ctx)
{
    FILE *fp = (FILE *)ctx;
    fprintf(fp, "%d %d %d %d %.2f\n",
            b->bid, b->did, b->pid, b->type, b->dist);
}

typedef struct { int lo, hi; int found; } RangeCtx;
static void cbRangePassenger(Passenger *p, void *ctx)
{
    RangeCtx *rc = (RangeCtx *)ctx;
    if (p->id >= rc->lo && p->id <= rc->hi) {
        printf("  [%d] %-20s %s  Rides=%d\n",
               p->id, p->name, p->mobile, p->rides);
        rc->found++;
    }
}

// APPLICATION LOGIC

void addDriver(DriverTree *dt, int id, char name[], int type, int x, int y)
{
    if (id <= 0) { printf("Invalid Driver ID.\n"); return; }
    if (type != CAB && type != BIKE) { printf("Invalid vehicle type.\n"); return; }

    if (avlDriverSearch(dt->root, id)) {
        printf("Driver ID %d already exists.\n", id);
        return;
    }

    Driver d;
    d.id       = id;
    d.type     = type;
    d.loc.x    = x;
    d.loc.y    = y;
    d.status   = FREE;
    d.earnings = 0.0f;
    strncpy(d.name, name, NAME_LEN - 1);
    d.name[NAME_LEN - 1] = '\0';

    avlDriverInsert(dt, d);
    printf("Driver %s (ID=%d) added.\n", name, id);
}

void deleteDriver(DriverTree *dt, int id)
{
    Driver *d = avlDriverSearch(dt->root, id);
    if (!d) { printf("Driver ID %d not found.\n", id); return; }

    if (d->status == BOOKED) {
        printf("Driver %s is on an active ride. Cannot delete.\n", d->name);
        return;
    }
    avlDriverDelete(dt, id);
    printf("Driver %d deleted.\n", id);
}

void updateDriverLocation(DriverTree *dt, int id, int x, int y)
{
    // avlDriverSearch returns a live pointer into the node; write-through updates in-place
    Driver *d = avlDriverSearch(dt->root, id);
    if (!d) { printf("Driver %d not found.\n", id); return; }
    d->loc.x = x;
    d->loc.y = y;
    printf("Driver %d location updated to (%d,%d).\n", id, x, y);
}

void showAvailable(DriverTree *dt)
{
    int count = 0;
    printf("\n── Available Vehicles ──\n");
    inorderDrivers(dt->root, cbShowAvailable, &count);
    if (!count) printf("  All drivers are busy.\n");
}

void addPassenger(PassengerTree *pt, int id, char name[], char mobile[])
{
    if (id <= 0) { printf("Invalid Passenger ID.\n"); return; }
    if (avlPassengerSearch(pt->root, id)) {
        printf("Passenger ID %d already exists.\n", id);
        return;
    }

    Passenger p;
    p.id    = id;
    p.rides = 0;
    strncpy(p.name,   name,   NAME_LEN   - 1); p.name[NAME_LEN-1]   = '\0';
    strncpy(p.mobile, mobile, MOBILE_LEN - 1); p.mobile[MOBILE_LEN-1] = '\0';

    avlPassengerInsert(pt, p);
    printf("Passenger %s (ID=%d) added.\n", name, id);
}

Driver *findNearestDriver(DriverTree *dt, int x, int y, int type)
{
    // AVL is sorted by ID, not location, so a full O(n) traversal is needed
    NearestCtx nc = { x, y, type, NULL, RADIUS + 1 };
    inorderDrivers(dt->root, cbFindNearest, &nc);
    return nc.best;
}

int requestRide(DriverTree *dt, PassengerTree *pt, BookingTree *bt,
                int pid, int x, int y, int type)
{
    if (!dt->root) { printf("No drivers in system.\n"); return -1; }

    Passenger *p = avlPassengerSearch(pt->root, pid);
    if (!p) { printf("Passenger ID %d not found.\n", pid); return -1; }

    Driver *d = findNearestDriver(dt, x, y, type);
    if (!d) {
        printf("No available driver within %.1f km radius.\n", RADIUS);
        return -1;
    }

    Booking b;
    b.bid  = booking_counter++;
    b.did  = d->id;
    b.pid  = pid;
    b.type = d->type;
    b.dist = 0.0f;
    b.fare = 0.0f;
    b.time = b.bid; // bid used as a monotonic timestamp

    avlBookingInsert(bt, b);
    d->status = BOOKED;

    printf("\n✔ Ride booked!\n");
    printf("  Booking ID : %d\n", b.bid);
    printf("  Passenger  : %s\n", p->name);
    printf("  Driver     : %s (%s)\n", d->name, d->type == CAB ? "Cab" : "Bike");
    printf("  Driver loc : (%d,%d)\n", d->loc.x, d->loc.y);
    return b.bid;
}

void completeRide(DriverTree *dt, PassengerTree *pt, BookingTree *bt,
                  int bid, float dist)
{
    if (dist <= 0) { printf("Distance must be > 0.\n"); return; }

    Booking *b = avlBookingSearch(bt->root, bid);
    if (!b) { printf("Booking ID %d not found.\n", bid); return; }

    // Idempotency guard: reject double-completion
    if (b->fare > 0) { printf("Booking %d already completed.\n", bid); return; }

    Driver    *d = avlDriverSearch(dt->root, b->did);
    Passenger *p = avlPassengerSearch(pt->root, b->pid);
    if (!d || !p) { printf("Data inconsistency: driver or passenger missing.\n"); return; }

    float fare = dist * (b->type == CAB ? CAB_RATE : BIKE_RATE);

    // Update booking, driver and passenger records in-place via live pointers
    b->dist      = dist;
    b->fare      = fare;
    d->status    = FREE;
    d->earnings += fare;
    p->rides++;

    printf("\n✔ Ride %d completed.\n", bid);
    printf("  Distance : %.2f km\n", dist);
    printf("  Fare     : Rs %.2f\n", fare);
}

void showBookings(BookingTree *bt)
{
    if (!bt->root) { printf("No bookings.\n"); return; }
    printf("\n── Booking History ──\n");
    inorderBookings(bt->root, cbPrintBooking, NULL);
}

float calculateEarnings(BookingTree *bt, int did)
{
    EarnCtx ec = { did, 0.0f };
    inorderBookings(bt->root, cbSumEarnings, &ec);
    return ec.total;
}

void driverEarnings(DriverTree *dt, BookingTree *bt, int id)
{
    Driver *d = avlDriverSearch(dt->root, id);
    if (!d) { printf("Driver %d not found.\n", id); return; }
    float earn = calculateEarnings(bt, id);
    printf("  %s (ID=%d) – Total Earnings: Rs %.2f\n", d->name, id, earn);
}

void showTopDrivers(DriverTree *dt, BookingTree *bt)
{
    if (!dt->root) { printf("No drivers.\n"); return; }
    TopCtx tc = { dt, bt, NULL, -1.0f };
    inorderDrivers(dt->root, cbFindTop, &tc);
    printf("\n── Top Driver ──\n");
    if (tc.top)
        printf("  %s (ID=%d) – Rs %.2f\n", tc.top->name, tc.top->id, tc.topEarn);
    else
        printf("  No completed rides yet.\n");
}

void showFrequentPairs(DriverTree *dt, PassengerTree *pt, BookingTree *bt)
{
    PairCtx pc;
    pc.size = 0;
    inorderBookings(bt->root, cbCountPairs, &pc);
    if (!pc.size) { printf("No booking data.\n"); return; }

    int max = 0;
    for (int i = 1; i < pc.size; i++)
        if (pc.cnt[i] > pc.cnt[max]) max = i;

    Driver    *d = avlDriverSearch(dt->root, pc.pd[max]);
    Passenger *p = avlPassengerSearch(pt->root, pc.pp[max]);

    printf("\n── Most Frequent Pair ──\n");
    printf("  Passenger: %-20s | Driver: %-20s | Rides: %d\n",
           p ? p->name : "?", d ? d->name : "?", pc.cnt[max]);
}

void rangeSearchPassengers(PassengerTree *pt, int p_id1, int p_id2)
{
    if (p_id1 > p_id2) { printf("Invalid range: p_id1 must be <= p_id2.\n"); return; }
    RangeCtx rc = { p_id1, p_id2, 0 };
    printf("\n── Passengers with ID in [%d, %d] ──\n", p_id1, p_id2);
    inorderPassengers(pt->root, cbRangePassenger, &rc);
    if (!rc.found) printf("  None found.\n");
}

// FILE I/O

void loadDrivers(DriverTree *dt, const char *file)
{
    FILE *fp = fopen(file, "r");
    if (!fp) { printf("Driver file '%s' not found.\n", file); return; }
    char line[256];
    int  id, type, x, y;
    char name[NAME_LEN];
    while (fgets(line, sizeof(line), fp)) {
        if (line[0] == '#' || line[0] == '\n') continue;
        if (sscanf(line, "%d %49s %d %d %d", &id, name, &type, &x, &y) != 5) continue;
        addDriver(dt, id, name, type, x, y);
    }
    fclose(fp);
}

void loadPassengers(PassengerTree *pt, const char *file)
{
    FILE *fp = fopen(file, "r");
    if (!fp) { printf("Passenger file '%s' not found.\n", file); return; }
    char line[256];
    int  id;
    char name[NAME_LEN], mobile[MOBILE_LEN];
    while (fgets(line, sizeof(line), fp)) {
        if (line[0] == '#' || line[0] == '\n') continue;
        if (sscanf(line, "%d %49s %14s", &id, name, mobile) != 3) continue;
        addPassenger(pt, id, name, mobile);
    }
    fclose(fp);
}

void loadBookings(DriverTree *dt, PassengerTree *pt,
                  BookingTree *bt, const char *file)
{
    FILE *fp = fopen(file, "r");
    if (!fp) { printf("Booking file '%s' not found.\n", file); return; }
    char  line[256];
    int   bid, did, pid, type;
    float dist;
    while (fgets(line, sizeof(line), fp)) {
        if (line[0] == '#' || line[0] == '\n') continue;
        if (sscanf(line, "%d %d %d %d %f", &bid, &did, &pid, &type, &dist) != 5) continue;

        Booking b;
        b.bid  = bid; b.did = did; b.pid = pid; b.type = type;
        b.dist = dist;
        b.fare = dist * (type == CAB ? CAB_RATE : BIKE_RATE);
        b.time = bid;
        avlBookingInsert(bt, b);

        // Keep counter above highest loaded bid so new IDs never collide
        if (bid >= booking_counter) booking_counter = bid + 1;

        Driver    *d = avlDriverSearch(dt->root, did);
        Passenger *p = avlPassengerSearch(pt->root, pid);
        if (d && dist > 0) d->earnings += b.fare;
        if (p && dist > 0) p->rides++;
    }
    fclose(fp);
}

void saveDriverToFile(Driver *d, const char *file)
{
    FILE *fp = fopen(file, "a");
    if (!fp) return;
    fprintf(fp, "%d %s %d %d %d\n", d->id, d->name, d->type, d->loc.x, d->loc.y);
    fclose(fp);
}

void savePassengerToFile(Passenger *p, const char *file)
{
    FILE *fp = fopen(file, "a");
    if (!fp) return;
    fprintf(fp, "%d %s %s\n", p->id, p->name, p->mobile);
    fclose(fp);
}

void rewriteDriversToFile(DriverTree *dt, const char *file)
{
    FILE *fp = fopen(file, "w");
    if (!fp) { printf("Cannot open '%s'.\n", file); return; }
    fprintf(fp, "# --- Drivers ---\n");
    inorderDrivers(dt->root, cbWriteDriver, fp);
    fclose(fp);
}

void saveBookings(BookingTree *bt, const char *file)
{
    FILE *fp = fopen(file, "w");
    if (!fp) { printf("Cannot open '%s'.\n", file); return; }
    fprintf(fp, "# booking_id  d_ID  p_ID  type  distance\n");
    inorderBookings(bt->root, cbWriteBooking, fp);
    fclose(fp);
}
