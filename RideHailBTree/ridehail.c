#include "ridehail.h"

static int booking_counter = 1;

// Euclidean distance between two grid points
static float dist2D(int x1, int y1, int x2, int y2)
{
    float dx = (float)(x1 - x2);
    float dy = (float)(y1 - y2);
    return sqrtf(dx * dx + dy * dy);
}


static BTreeNodeDriver *newDriverNode(int leaf)
{
    BTreeNodeDriver *node = calloc(1, sizeof(BTreeNodeDriver));
    if (!node) { fprintf(stderr, "Out of memory\n"); exit(1); }
    node->leaf = leaf;
    node->n    = 0;
    return node;
}

static void btDriverSplitChild(BTreeNodeDriver *parent, int i,
                                BTreeNodeDriver *fullChild)
{
    int median = BTREE_MIN_KEYS; // ceil(M/2)-1 = index of the median key

    BTreeNodeDriver *right = newDriverNode(fullChild->leaf);
    right->n = (BTREE_MAX_KEYS - 1) - median;

    for (int j = 0; j < right->n; j++) {
        right->keys[j] = fullChild->keys[j + median + 1];
        right->data[j] = fullChild->data[j + median + 1];
    }
    if (!fullChild->leaf) {
        for (int j = 0; j <= right->n; j++)
            right->children[j] = fullChild->children[j + median + 1];
    }

    fullChild->n = median; // left node keeps keys [0 .. median-1]

    // Shift parent's children right to make room for the new right child
    for (int j = parent->n; j >= i + 1; j--)
        parent->children[j + 1] = parent->children[j];
    parent->children[i + 1] = right;

    // Promote the median key of fullChild up into parent
    for (int j = parent->n - 1; j >= i; j--) {
        parent->keys[j + 1] = parent->keys[j];
        parent->data[j + 1] = parent->data[j];
    }
    parent->keys[i] = fullChild->keys[median];
    parent->data[i] = fullChild->data[median];
    parent->n++;
}

// Insert into a node that is guaranteed NOT full (n < M-1)
static void btDriverInsertNonFull(BTreeNodeDriver *node, Driver d)
{
    int i = node->n - 1;

    if (node->leaf) {
        // Shift keys right to find the sorted insertion position
        while (i >= 0 && d.id < node->keys[i]) {
            node->keys[i + 1] = node->keys[i];
            node->data[i + 1] = node->data[i];
            i--;
        }
        node->keys[i + 1] = d.id;
        node->data[i + 1] = d;
        node->n++;
    } else {
        while (i >= 0 && d.id < node->keys[i]) i--;
        i++;
        // If the child we'd descend into is full, split it first
        if (node->children[i]->n == BTREE_MAX_KEYS) {
            btDriverSplitChild(node, i, node->children[i]);
            // After split, median promoted to node->keys[i]; pick correct child
            if (d.id > node->keys[i]) i++;
        }
        btDriverInsertNonFull(node->children[i], d);
    }
}

void btDriverInsert(DriverTree *tree, Driver d)
{
    BTreeNodeDriver *root = tree->root;

    if (root == NULL) {
        root = newDriverNode(1);
        root->keys[0] = d.id;
        root->data[0] = d;
        root->n = 1;
        tree->root = root;
        return;
    }

    if (root->n == BTREE_MAX_KEYS) {
        // Root is full: create a new root, split old root, tree grows taller
        BTreeNodeDriver *newRoot = newDriverNode(0);
        newRoot->children[0] = root;
        btDriverSplitChild(newRoot, 0, root);
        tree->root = newRoot;
        btDriverInsertNonFull(newRoot, d);
    } else {
        btDriverInsertNonFull(root, d);
    }
}

Driver *btDriverSearch(BTreeNodeDriver *node, int id)
{
    if (!node) return NULL;
    int i = 0;
    while (i < node->n && id > node->keys[i]) i++;
    if (i < node->n && id == node->keys[i]) return &node->data[i];
    if (node->leaf) return NULL;
    return btDriverSearch(node->children[i], id);
}

// Largest key in the left subtree of node->keys[idx] (in-order predecessor)
static Driver btDriverGetPredecessor(BTreeNodeDriver *node, int idx)
{
    BTreeNodeDriver *cur = node->children[idx];
    while (!cur->leaf) cur = cur->children[cur->n];
    return cur->data[cur->n - 1];
}

// Smallest key in the right subtree of node->keys[idx] (in-order successor)
static Driver btDriverGetSuccessor(BTreeNodeDriver *node, int idx)
{
    BTreeNodeDriver *cur = node->children[idx + 1];
    while (!cur->leaf) cur = cur->children[0];
    return cur->data[0];
}

// Merge child[idx+1] into child[idx], pulling node->keys[idx] as the median.
// Used when both siblings are at the minimum key count (ceil(M/2)-1).
static void btDriverMerge(BTreeNodeDriver *node, int idx)
{
    BTreeNodeDriver *left  = node->children[idx];
    BTreeNodeDriver *right = node->children[idx + 1];
    int              lk    = left->n;

    // Pull parent's separator key down as the median of the merged node
    left->keys[lk] = node->keys[idx];
    left->data[lk] = node->data[idx];

    for (int i = 0; i < right->n; i++) {
        left->keys[lk + 1 + i] = right->keys[i];
        left->data[lk + 1 + i] = right->data[i];
    }
    if (!left->leaf) {
        for (int i = 0; i <= right->n; i++)
            left->children[lk + 1 + i] = right->children[i];
    }
    left->n = lk + 1 + right->n;

    // Remove separator key from parent and close the gap
    for (int i = idx + 1; i < node->n; i++) {
        node->keys[i - 1] = node->keys[i];
        node->data[i - 1] = node->data[i];
    }
    for (int i = idx + 2; i <= node->n; i++)
        node->children[i - 1] = node->children[i];
    node->n--;

    free(right);
}

static void btDriverFill(BTreeNodeDriver *node, int idx);

// Rotate a key from the left sibling through the parent into child[idx]
static void btDriverBorrowFromPrev(BTreeNodeDriver *node, int idx)
{
    BTreeNodeDriver *child   = node->children[idx];
    BTreeNodeDriver *sibling = node->children[idx - 1];

    for (int i = child->n - 1; i >= 0; i--) {
        child->keys[i + 1] = child->keys[i];
        child->data[i + 1] = child->data[i];
    }
    if (!child->leaf) {
        for (int i = child->n; i >= 0; i--)
            child->children[i + 1] = child->children[i];
    }
    child->keys[0] = node->keys[idx - 1];
    child->data[0] = node->data[idx - 1];
    if (!child->leaf)
        child->children[0] = sibling->children[sibling->n];

    node->keys[idx - 1] = sibling->keys[sibling->n - 1];
    node->data[idx - 1] = sibling->data[sibling->n - 1];
    child->n++;
    sibling->n--;
}

// Rotate a key from the right sibling through the parent into child[idx]
static void btDriverBorrowFromNext(BTreeNodeDriver *node, int idx)
{
    BTreeNodeDriver *child   = node->children[idx];
    BTreeNodeDriver *sibling = node->children[idx + 1];

    child->keys[child->n] = node->keys[idx];
    child->data[child->n] = node->data[idx];
    if (!child->leaf)
        child->children[child->n + 1] = sibling->children[0];

    node->keys[idx] = sibling->keys[0];
    node->data[idx] = sibling->data[0];

    for (int i = 1; i < sibling->n; i++) {
        sibling->keys[i - 1] = sibling->keys[i];
        sibling->data[i - 1] = sibling->data[i];
    }
    if (!sibling->leaf) {
        for (int i = 1; i <= sibling->n; i++)
            sibling->children[i - 1] = sibling->children[i];
    }
    child->n++;
    sibling->n--;
}

// Ensure child[idx] has more than BTREE_MIN_KEYS before descending into it
static void btDriverFill(BTreeNodeDriver *node, int idx)
{
    if (idx != 0 && node->children[idx - 1]->n > BTREE_MIN_KEYS)
        btDriverBorrowFromPrev(node, idx);
    else if (idx != node->n && node->children[idx + 1]->n > BTREE_MIN_KEYS)
        btDriverBorrowFromNext(node, idx);
    else {
        // Both siblings at minimum: merge; prefer left sibling
        if (idx != node->n)
            btDriverMerge(node, idx);
        else
            btDriverMerge(node, idx - 1);
    }
}

static void btDriverDeleteFromNode(BTreeNodeDriver *node, int id)
{
    int i = 0;
    while (i < node->n && id > node->keys[i]) i++;

    if (i < node->n && id == node->keys[i]) {
        if (node->leaf) {
            // Case 1: key in a leaf — shift left and shrink
            for (int j = i + 1; j < node->n; j++) {
                node->keys[j - 1] = node->keys[j];
                node->data[j - 1] = node->data[j];
            }
            node->n--;
        } else {
            // Case 2: key in internal node — replace with predecessor or successor,
            // then delete the replacement from the appropriate subtree
            if (node->children[i]->n > BTREE_MIN_KEYS) {
                Driver pred = btDriverGetPredecessor(node, i);
                node->keys[i] = pred.id;
                node->data[i] = pred;
                btDriverDeleteFromNode(node->children[i], pred.id);
            } else if (node->children[i + 1]->n > BTREE_MIN_KEYS) {
                Driver succ = btDriverGetSuccessor(node, i);
                node->keys[i] = succ.id;
                node->data[i] = succ;
                btDriverDeleteFromNode(node->children[i + 1], succ.id);
            } else {
                // Both children at minimum: merge, then delete from merged node
                btDriverMerge(node, i);
                btDriverDeleteFromNode(node->children[i], id);
            }
        }
    } else {
        if (node->leaf) {
            printf("Driver ID %d not found.\n", id);
            return;
        }
        // Case 3: key not here — ensure child[i] has > BTREE_MIN_KEYS before descending
        int isLast = (i == node->n);
        if (node->children[i]->n <= BTREE_MIN_KEYS)
            btDriverFill(node, i);

        // After a merge, the child we want may have shifted to i-1
        if (isLast && i > node->n)
            btDriverDeleteFromNode(node->children[i - 1], id);
        else
            btDriverDeleteFromNode(node->children[i], id);
    }
}

void btDriverDelete(DriverTree *tree, int id)
{
    if (!tree->root) { printf("No drivers.\n"); return; }

    btDriverDeleteFromNode(tree->root, id);

    // If root was emptied by a merge, its only child becomes the new root
    if (tree->root->n == 0) {
        BTreeNodeDriver *old = tree->root;
        tree->root = old->leaf ? NULL : old->children[0];
        free(old);
    }
}

void btDriverFree(BTreeNodeDriver *node)
{
    if (!node) return;
    if (!node->leaf)
        for (int i = 0; i <= node->n; i++)
            btDriverFree(node->children[i]);
    free(node);
}


// PASSENGER B-TREE  (same M-order rules as Driver B-tree)

static BTreeNodePassenger *newPassengerNode(int leaf)
{
    BTreeNodePassenger *node = calloc(1, sizeof(BTreeNodePassenger));
    if (!node) { fprintf(stderr, "Out of memory\n"); exit(1); }
    node->leaf = leaf;
    return node;
}

static void btPassengerSplitChild(BTreeNodePassenger *parent, int i,
                                   BTreeNodePassenger *full)
{
    int median = BTREE_MIN_KEYS;

    BTreeNodePassenger *right = newPassengerNode(full->leaf);
    right->n = (BTREE_MAX_KEYS - 1) - median;

    for (int j = 0; j < right->n; j++) {
        right->keys[j] = full->keys[j + median + 1];
        right->data[j] = full->data[j + median + 1];
    }
    if (!full->leaf)
        for (int j = 0; j <= right->n; j++)
            right->children[j] = full->children[j + median + 1];

    full->n = median;

    for (int j = parent->n; j >= i + 1; j--)
        parent->children[j + 1] = parent->children[j];
    parent->children[i + 1] = right;

    for (int j = parent->n - 1; j >= i; j--) {
        parent->keys[j + 1] = parent->keys[j];
        parent->data[j + 1] = parent->data[j];
    }
    parent->keys[i] = full->keys[median];
    parent->data[i] = full->data[median];
    parent->n++;
}

static void btPassengerInsertNonFull(BTreeNodePassenger *node, Passenger p)
{
    int i = node->n - 1;
    if (node->leaf) {
        while (i >= 0 && p.id < node->keys[i]) {
            node->keys[i + 1] = node->keys[i];
            node->data[i + 1] = node->data[i];
            i--;
        }
        node->keys[i + 1] = p.id;
        node->data[i + 1] = p;
        node->n++;
    } else {
        while (i >= 0 && p.id < node->keys[i]) i--;
        i++;
        if (node->children[i]->n == BTREE_MAX_KEYS) {
            btPassengerSplitChild(node, i, node->children[i]);
            if (p.id > node->keys[i]) i++;
        }
        btPassengerInsertNonFull(node->children[i], p);
    }
}

void btPassengerInsert(PassengerTree *tree, Passenger p)
{
    BTreeNodePassenger *root = tree->root;
    if (!root) {
        root = newPassengerNode(1);
        root->keys[0] = p.id;
        root->data[0] = p;
        root->n = 1;
        tree->root = root;
        return;
    }
    if (root->n == BTREE_MAX_KEYS) {
        BTreeNodePassenger *newRoot = newPassengerNode(0);
        newRoot->children[0] = root;
        btPassengerSplitChild(newRoot, 0, root);
        tree->root = newRoot;
        btPassengerInsertNonFull(newRoot, p);
    } else {
        btPassengerInsertNonFull(root, p);
    }
}

Passenger *btPassengerSearch(BTreeNodePassenger *node, int id)
{
    if (!node) return NULL;
    int i = 0;
    while (i < node->n && id > node->keys[i]) i++;
    if (i < node->n && id == node->keys[i]) return &node->data[i];
    if (node->leaf) return NULL;
    return btPassengerSearch(node->children[i], id);
}

void btPassengerFree(BTreeNodePassenger *node)
{
    if (!node) return;
    if (!node->leaf)
        for (int i = 0; i <= node->n; i++)
            btPassengerFree(node->children[i]);
    free(node);
}


// BOOKING B-TREE  (keyed on booking_id, same M-order rules)

static BTreeNodeBooking *newBookingNode(int leaf)
{
    BTreeNodeBooking *node = calloc(1, sizeof(BTreeNodeBooking));
    if (!node) { fprintf(stderr, "Out of memory\n"); exit(1); }
    node->leaf = leaf;
    return node;
}

static void btBookingSplitChild(BTreeNodeBooking *parent, int i,
                                 BTreeNodeBooking *full)
{
    int median = BTREE_MIN_KEYS;

    BTreeNodeBooking *right = newBookingNode(full->leaf);
    right->n = (BTREE_MAX_KEYS - 1) - median;

    for (int j = 0; j < right->n; j++) {
        right->keys[j] = full->keys[j + median + 1];
        right->data[j] = full->data[j + median + 1];
    }
    if (!full->leaf)
        for (int j = 0; j <= right->n; j++)
            right->children[j] = full->children[j + median + 1];

    full->n = median;

    for (int j = parent->n; j >= i + 1; j--)
        parent->children[j + 1] = parent->children[j];
    parent->children[i + 1] = right;

    for (int j = parent->n - 1; j >= i; j--) {
        parent->keys[j + 1] = parent->keys[j];
        parent->data[j + 1] = parent->data[j];
    }
    parent->keys[i] = full->keys[median];
    parent->data[i] = full->data[median];
    parent->n++;
}

static void btBookingInsertNonFull(BTreeNodeBooking *node, Booking b)
{
    int i = node->n - 1;
    if (node->leaf) {
        while (i >= 0 && b.bid < node->keys[i]) {
            node->keys[i + 1] = node->keys[i];
            node->data[i + 1] = node->data[i];
            i--;
        }
        node->keys[i + 1] = b.bid;
        node->data[i + 1] = b;
        node->n++;
    } else {
        while (i >= 0 && b.bid < node->keys[i]) i--;
        i++;
        if (node->children[i]->n == BTREE_MAX_KEYS) {
            btBookingSplitChild(node, i, node->children[i]);
            if (b.bid > node->keys[i]) i++;
        }
        btBookingInsertNonFull(node->children[i], b);
    }
}

void btBookingInsert(BookingTree *tree, Booking b)
{
    BTreeNodeBooking *root = tree->root;
    if (!root) {
        root = newBookingNode(1);
        root->keys[0] = b.bid;
        root->data[0] = b;
        root->n = 1;
        tree->root = root;
        return;
    }
    if (root->n == BTREE_MAX_KEYS) {
        BTreeNodeBooking *newRoot = newBookingNode(0);
        newRoot->children[0] = root;
        btBookingSplitChild(newRoot, 0, root);
        tree->root = newRoot;
        btBookingInsertNonFull(newRoot, b);
    } else {
        btBookingInsertNonFull(root, b);
    }
}

Booking *btBookingSearch(BTreeNodeBooking *node, int id)
{
    if (!node) return NULL;
    int i = 0;
    while (i < node->n && id > node->keys[i]) i++;
    if (i < node->n && id == node->keys[i]) return &node->data[i];
    if (node->leaf) return NULL;
    return btBookingSearch(node->children[i], id);
}

void btBookingFree(BTreeNodeBooking *node)
{
    if (!node) return;
    if (!node->leaf)
        for (int i = 0; i <= node->n; i++)
            btBookingFree(node->children[i]);
    free(node);
}


// IN-ORDER TRAVERSAL  (visits keys in ascending order for all three trees)

static void inorderDrivers(BTreeNodeDriver *node,
                            void (*visit)(Driver *d, void *ctx), void *ctx)
{
    if (!node) return;
    for (int i = 0; i < node->n; i++) {
        if (!node->leaf) inorderDrivers(node->children[i], visit, ctx);
        visit(&node->data[i], ctx);
    }
    if (!node->leaf) inorderDrivers(node->children[node->n], visit, ctx);
}

static void inorderBookings(BTreeNodeBooking *node,
                             void (*visit)(Booking *b, void *ctx), void *ctx)
{
    if (!node) return;
    for (int i = 0; i < node->n; i++) {
        if (!node->leaf) inorderBookings(node->children[i], visit, ctx);
        visit(&node->data[i], ctx);
    }
    if (!node->leaf) inorderBookings(node->children[node->n], visit, ctx);
}

static void inorderPassengers(BTreeNodePassenger *node,
                               void (*visit)(Passenger *p, void *ctx), void *ctx)
{
    if (!node) return;
    for (int i = 0; i < node->n; i++) {
        if (!node->leaf) inorderPassengers(node->children[i], visit, ctx);
        visit(&node->data[i], ctx);
    }
    if (!node->leaf) inorderPassengers(node->children[node->n], visit, ctx);
}

// CALLBACKS  (passed to inorder traversal functions)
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
    fprintf(fp, "%d %d %d %d %.2f %.2f\n",
            b->bid, b->did, b->pid, b->type, b->dist, b->fare);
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

    if (btDriverSearch(dt->root, id)) {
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

    btDriverInsert(dt, d);
    printf("Driver %s (ID=%d) added.\n", name, id);
}

void deleteDriver(DriverTree *dt, int id)
{
    Driver *d = btDriverSearch(dt->root, id);
    if (!d) { printf("Driver ID %d not found.\n", id); return; }

    if (d->status == BOOKED) {
        printf("Driver %s is on an active ride. Cannot delete.\n", d->name);
        return;
    }
    btDriverDelete(dt, id);
    printf("Driver %d deleted.\n", id);
}

void updateDriverLocation(DriverTree *dt, int id, int x, int y)
{
    // btDriverSearch returns a live pointer into the node, so writing
    // through it updates the record in-place without a re-insert
    Driver *d = btDriverSearch(dt->root, id);
    if (!d) { printf("Driver %d not found.\n", id); return; }
    d->loc.x = x;
    d->loc.y = y;
    printf("Driver %d location updated to (%d,%d).\n", id, x, y);
}

void showAvailable(DriverTree *dt)
{
    int count = 0;
    printf("\nAvailable Vehicles\n");
    inorderDrivers(dt->root, cbShowAvailable, &count);
    if (!count) printf("  All drivers are busy.\n");
}

void addPassenger(PassengerTree *pt, int id, char name[], char mobile[])
{
    if (id <= 0) { printf("Invalid Passenger ID.\n"); return; }
    if (btPassengerSearch(pt->root, id)) {
        printf("Passenger ID %d already exists.\n", id);
        return;
    }

    Passenger p;
    p.id    = id;
    p.rides = 0;
    strncpy(p.name,   name,   NAME_LEN   - 1); p.name[NAME_LEN-1]   = '\0';
    strncpy(p.mobile, mobile, MOBILE_LEN - 1); p.mobile[MOBILE_LEN-1] = '\0';

    btPassengerInsert(pt, p);
    printf("Passenger %s (ID=%d) added.\n", name, id);
}

Driver *findNearestDriver(DriverTree *dt, int x, int y, int type)
{
    // B-tree is sorted by ID, not location, so a full O(n) traversal is needed
    NearestCtx nc = { x, y, type, NULL, RADIUS + 1 };
    inorderDrivers(dt->root, cbFindNearest, &nc);
    return nc.best;
}

int requestRide(DriverTree *dt, PassengerTree *pt, BookingTree *bt,
                int pid, int x, int y, int type)
{
    if (!dt->root) { printf("No drivers in system.\n"); return -1; }

    Passenger *p = btPassengerSearch(pt->root, pid);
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

    btBookingInsert(bt, b);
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

    Booking *b = btBookingSearch(bt->root, bid);
    if (!b) { printf("Booking ID %d not found.\n", bid); return; }

    // Idempotency guard: reject double-completion
    if (b->fare > 0) { printf("Booking %d already completed.\n", bid); return; }

    Driver    *d = btDriverSearch(dt->root, b->did);
    Passenger *p = btPassengerSearch(pt->root, b->pid);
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
    printf("\nBooking History\n");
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
    Driver *d = btDriverSearch(dt->root, id);
    if (!d) { printf("Driver %d not found.\n", id); return; }
    float earn = calculateEarnings(bt, id);
    printf("  %s (ID=%d), Total Earnings: Rs %.2f\n", d->name, id, earn);
}

void showTopDrivers(DriverTree *dt, BookingTree *bt)
{
    if (!dt->root) { printf("No drivers.\n"); return; }
    TopCtx tc = { dt, bt, NULL, -1.0f };
    inorderDrivers(dt->root, cbFindTop, &tc);
    printf("\nTop Driver \n");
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

    Driver    *d = btDriverSearch(dt->root, pc.pd[max]);
    Passenger *p = btPassengerSearch(pt->root, pc.pp[max]);

    printf("\n Most Frequent Pair \n");
    printf("  Passenger: %-20s | Driver: %-20s | Rides: %d\n",
           p ? p->name : "?", d ? d->name : "?", pc.cnt[max]);
}

void rangeSearchPassengers(PassengerTree *pt, int p_id1, int p_id2)
{
    if (p_id1 > p_id2) { printf("Invalid range: p_id1 must be <= p_id2.\n"); return; }
    RangeCtx rc = { p_id1, p_id2, 0 };
    printf("\n Passengers with ID in [%d, %d] \n", p_id1, p_id2);
    inorderPassengers(pt->root, cbRangePassenger, &rc);
    if (!rc.found) printf("  None found.\n");
}


// FILE I/O

void loadDrivers(DriverTree *dt, const char *file)
{
    FILE *fp = fopen(file, "r");
    if (!fp) { printf("Driver file '%s' not found.\n", file); return; }
    char line[256];
    int id, type, x, y;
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
        btBookingInsert(bt, b);

        // Keep counter above highest loaded bid so new IDs never collide
        if (bid >= booking_counter) booking_counter = bid + 1;

        Driver    *d = btDriverSearch(dt->root, did);
        Passenger *p = btPassengerSearch(pt->root, pid);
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
    fprintf(fp, "# Drivers \n");
    inorderDrivers(dt->root, cbWriteDriver, fp);
    fclose(fp);
}

void saveBookings(BookingTree *bt, const char *file)
{
    FILE *fp = fopen(file, "w");
    if (!fp) { printf("Cannot open '%s'.\n", file); return; }
    fprintf(fp, "# booking_id  d_ID  p_ID  type  distance  fare\n");
    inorderBookings(bt->root, cbWriteBooking, fp);
    fclose(fp);
}
