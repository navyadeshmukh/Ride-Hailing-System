# Ride-Hailing System — B-Tree Edition

## Table of Contents
1. [Project Overview](#1-project-overview)
2. [Why B-Trees Instead of Linked Lists?](#2-why-b-trees-instead-of-linked-lists)
3. [B-Tree Fundamentals](#3-b-tree-fundamentals)
4. [B-Tree Order and Parameters](#4-b-tree-order-and-parameters)
5. [Data Structure Design](#5-data-structure-design)
6. [Core B-Tree Operations — Step by Step](#6-core-b-tree-operations--step-by-step)
   - [Search](#61-search-olog-n)
   - [Insert](#62-insert-olog-n)
   - [Delete](#63-delete-olog-n)
   - [In-Order Traversal](#64-in-order-traversal-on)
7. [How Each Feature Uses B-Trees](#7-how-each-feature-uses-b-trees)
8. [Additional Logic Added vs. Original](#8-additional-logic-added-vs-original)
9. [File Structure](#9-file-structure)
10. [Building and Running](#10-building-and-running)
11. [Design Decisions and Trade-offs](#11-design-decisions-and-trade-offs)

---

## 1. Project Overview

This is a complete re-implementation of a ride-hailing system (cabs and bikes)
where **every database** (drivers, passengers, bookings) is stored in its own
**B-tree** instead of a singly linked list.

The system supports:
- Adding/deleting drivers and passengers
- Booking and completing rides
- Nearest-driver search within a 5 km radius
- Earnings calculation per driver
- Top driver and most-frequent driver–passenger pair reports
- Range search across passenger IDs
- Persistent file I/O (load on startup, save on change)

---

## 2. Why B-Trees Instead of Linked Lists?

| Operation          | Linked List  | B-Tree (t=3) |
|--------------------|-------------|---------------|
| Search by ID       | O(n)        | **O(log n)**  |
| Insert             | O(n) *      | **O(log n)**  |
| Delete             | O(n)        | **O(log n)**  |
| In-order traversal | O(n)        | O(n)          |
| Memory locality    | Poor        | **Good**      |

\* Linked list insert is O(1) at the head, but we need O(n) to check for
duplicate IDs first.

For a taxi company with thousands of drivers and millions of bookings the
difference between O(n) and O(log n) is enormous.  With 1 000 000 records:

- Linked list search: up to **1 000 000** comparisons
- B-tree search (t=3, height ≈ 13): at most **~65** comparisons

B-trees are also the standard data structure used in databases (MySQL InnoDB,
PostgreSQL, SQLite all use B-tree variants for their indexes) because they keep
data sorted and support both exact-key lookup AND range queries efficiently.

---

## 3. B-Tree Fundamentals

A **B-tree of order t** satisfies these properties:

```
1. Every node holds between (t-1) and (2t-1) keys (except the root,
   which holds between 1 and 2t-1 keys).

2. A node with k keys has exactly k+1 child pointers
   (leaf nodes have 0 children).

3. All keys within a node are stored in sorted (ascending) order.

4. All leaves are at the same depth (the tree is perfectly balanced).

5. For any key K at position i in an internal node:
     all keys in child[i]   <  K
     all keys in child[i+1] >  K
```

### Visual Example — B-tree with t=2 (max 3 keys per node)

```
After inserting IDs: 1, 2, 3, 4, 5, 6, 7

                     [4]
                    /   \
               [2]         [6]
              /   \       /   \
           [1]   [3]   [5]   [7]
```

Each leaf holds one key.  Searching for ID=5: root → right child [6] → left
child [5] — found in 3 comparisons vs. up to 7 in a linked list.

---

## 4. B-Tree Order and Parameters

```c
#define BTREE_T        3             /* order t               */
#define BTREE_MAX_KEYS (2*BTREE_T-1) /* 5 keys max per node   */
#define BTREE_MIN_KEYS (BTREE_T-1)   /* 2 keys min per node   */
#define BTREE_MAX_CHILD (2*BTREE_T)  /* 6 children max        */
```

With **t = 3** each node can hold 2 to 5 keys and 3 to 6 children.
This gives a tree height of at most **log₃(n)** levels.

For 10 000 drivers: height ≤ ceil(log₃(10000)) = 9 levels.
Each level requires one node access, so search = 9 comparisons worst case.

You can increase `BTREE_T` to reduce the tree height further
(useful if records are stored on disk where each node = one disk page).

---

## 5. Data Structure Design

### Three Separate B-Trees

```
DriverTree    PassengerTree    BookingTree
    │                │               │
    ▼                ▼               ▼
BTreeNodeDriver  BTreeNodePassenger  BTreeNodeBooking
  keys[]           keys[]              keys[]
  data[]           data[]              data[]       ← record stored in-node
  children[]       children[]          children[]
  n, leaf          n, leaf             n, leaf
```

Each tree is **keyed on the entity's integer ID** (driver_id, passenger_id,
booking_id).  Records are stored **directly inside** the B-tree nodes (embedded
array), not as separate heap allocations.  This gives:

- Better cache locality (no pointer chasing to get to the record)
- Simpler memory management (one `free()` per node, not per record)
- Direct in-place updates (e.g., marking a driver BOOKED writes through the
  pointer returned by `btDriverSearch` straight into the node's data array)

### Node Layout (Driver example)

```c
typedef struct BTreeNodeDriver {
    int    keys[5];          /* sorted IDs             */
    Driver data[5];          /* matching Driver records */
    struct BTreeNodeDriver *children[6];
    int    n;                /* number of keys currently stored */
    int    leaf;             /* 1 = leaf, 0 = internal  */
} BTreeNodeDriver;
```

---

## 6. Core B-Tree Operations — Step by Step

### 6.1 Search — O(log n)

```
btDriverSearch(node, id):
  i = 0
  while i < node->n  AND  id > node->keys[i]:
      i++
  if i < node->n  AND  id == node->keys[i]:
      return &node->data[i]          ← FOUND
  if node->leaf:
      return NULL                    ← NOT FOUND
  return btDriverSearch(node->children[i], id)   ← descend
```

At each node we scan left-to-right (linear scan within a node is fast because
the keys fit in cache).  When we pass the target key we know which child to
follow.  Repeat until found or a leaf is reached.

**Example**: search for ID=6 in this tree (t=3):

```
Root: [3, 7]
       |  |  |
      [1,2] [4,5,6] [8,9]

Step 1: At root [3,7].  6 > 3, 6 < 7 → follow children[1]
Step 2: At leaf [4,5,6].  Scan: 6 > 4, 6 > 5, 6 == 6 → FOUND
```

Total: 2 node accesses, 5 comparisons.  Linked list: up to 6 node accesses.

---

### 6.2 Insert — O(log n)

Insert works in a **single top-down pass**:

```
1. If root is NULL: create a root leaf, store the key, done.

2. If root is FULL (has 2t-1 keys):
   a. Create a new empty root (internal node).
   b. Make old root the new root's first child.
   c. SPLIT the old root: promote its median key to the new root.
   d. Now the new root has 1 key and 2 children — proceed to step 3.

3. Call btDriverInsertNonFull(root, key):
   a. If current node is a leaf: insert key in sorted position, done.
   b. Else: find the child[i] that should receive the key.
      If child[i] is FULL, split it first (promotes median to current node).
      Then descend into the correct child (left or right of promoted key).
      Repeat from (a).
```

#### Splitting a Full Child

```
Before split (t=3, node full with 5 keys: [10,20,30,40,50]):

Parent: [60]
         |
      child: [10,20,30,40,50]

Median = keys[t-1] = keys[2] = 30

After split:

Parent: [30, 60]
         |    |
    left:[10,20]   right:[40,50]
```

The median (30) is promoted to the parent.  The left child keeps the first t-1
keys; the right child gets the last t-1 keys.  This is what `btDriverSplitChild`
does in the code.

---

### 6.3 Delete — O(log n)

Deletion is the most complex operation.  Three cases:

#### Case 1 — Key is in a LEAF node
Simply remove it and shift the remaining keys left.

#### Case 2 — Key is in an INTERNAL node
Replace the key with either:
- Its **in-order predecessor** (largest key in the left subtree), or
- Its **in-order successor** (smallest key in the right subtree).

Then recursively delete that predecessor/successor from the leaf.

```
Delete 30 from:

       [20, 30, 50]
       /    |    \
   ...   [25,28]  [40,45]

In-order predecessor of 30 = 28 (largest in left subtree)

→ Replace 30 with 28:
       [20, 28, 50]
→ Delete 28 from [25,28] → [25]
```

#### Case 3 — Fix Under-Full Nodes (fewer than t-1 keys)

Before descending into a child that might become under-full after deletion,
we call `btDriverFill(node, i)`:

- **Borrow from left sibling**: rotate a key from the left sibling through
  the parent down into the child.
- **Borrow from right sibling**: rotate a key from the right sibling through
  the parent.
- **Merge**: if both siblings also have the minimum number of keys, merge
  child with one sibling, pulling the parent's separator key down as the
  median of the merged node.

```
Merge example (t=3, min keys = 2):

Parent: [50]
         |  \
       [30]  [70]         ← both children have only 2 keys = t-1

After merge (pull down 50 from parent):
       [30, 50, 70]       ← single merged node
Parent is now empty → its child becomes new root
```

This is the only way the tree SHRINKS in height — guaranteeing the tree
stays perfectly balanced.

---

### 6.4 In-Order Traversal — O(n)

Used for showAvailable, showBookings, earnings reports, etc.

```
inorderDrivers(node, visit, ctx):
  for i = 0 to node->n - 1:
      if not leaf: inorderDrivers(children[i], visit, ctx)
      visit(&data[i], ctx)           ← process key i
  if not leaf: inorderDrivers(children[n], visit, ctx)
```

This visits every key exactly once in ascending ID order.  A **callback + context
pattern** is used so the same traversal function works for printing, summing
earnings, searching for the nearest driver, etc. — without duplicating traversal
code.

---

## 7. How Each Feature Uses B-Trees

### Add Driver / Passenger
1. `btDriverSearch` — O(log n) duplicate check.
2. `btDriverInsert` — O(log n) insertion with automatic splitting.

### Delete Driver
1. `btDriverSearch` — O(log n) check that driver exists and is FREE.
2. `btDriverDelete` — O(log n) removal with automatic rebalancing.

### Update Driver Location
1. `btDriverSearch` — O(log n) returns a **direct pointer** into the node.
2. Write `d->loc.x = x` through that pointer — O(1) in-place update.
   No re-insert needed because the key (ID) doesn't change.

### Request Ride
1. `btPassengerSearch` — O(log n) validate passenger exists.
2. `inorderDrivers` + `cbFindNearest` — O(n) scan to find the nearest free
   driver.  The B-tree is sorted by ID, not location, so a full scan is
   needed.  (A separate spatial index like a k-d tree would make this O(log n)
   at the cost of a second data structure.)
3. `btBookingInsert` — O(log n) create the booking record.
4. In-place update of `driver->status = BOOKED` through the search pointer.

### Complete Ride
1. `btBookingSearch` — O(log n) find the booking.
2. In-place update of `b->dist`, `b->fare` inside the booking node.
3. `btDriverSearch` + `btPassengerSearch` — O(log n) each.
4. In-place update of earnings and ride count.

### Show Bookings
`inorderBookings` — O(n), visits every booking in ascending BID order.

### Driver Earnings
`inorderBookings` with `cbSumEarnings` — O(b) where b = number of bookings.
Sums all fares where `booking.did == target_id`.

### Top Driver
`inorderDrivers` with `cbFindTop` — O(n × b).  For each driver, sums all
their bookings.  In production this would be cached in the Driver record.

### Frequent Pairs
`inorderBookings` with `cbCountPairs` — O(b) to count all (driver, passenger)
pairs.  Then a linear scan of the pair array to find the maximum.

### Range Search Passengers
`inorderPassengers` with `cbRangePassenger` — O(n).  Because the B-tree is
sorted by passenger ID, the in-order traversal naturally visits IDs in
ascending order, so we can skip before the range and stop after it.
In a full B-tree range-search implementation you would descend to the first
key ≥ lo in O(log n) and then traverse right until key > hi, making the
total cost O(log n + k) where k is the number of results.

---

## 8. Additional Logic Added vs. Original

The following logic was **missing or incomplete** in the linked-list version
and has been added here:

| Feature | What was added |
|---|---|
| **Idempotent ride completion** | Guard: if `booking.fare > 0` the ride is already done — reject double-completion |
| **Booking counter persistence** | When loading bookings from file, `booking_counter` is set to `max(bid) + 1` to prevent ID collisions on restart |
| **Booked-driver deletion guard** | `deleteDriver` checks `status == BOOKED` and refuses deletion with an informative message |
| **Range search** | New menu option 12 — list all passengers with IDs in [p_id1, p_id2] |
| **Fare = 0 for active rides** | Active (unfinished) bookings stored with `dist=0, fare=0`; `showBookings` labels them ACTIVE vs DONE |
| **Comment lines in files** | `loadDrivers/Passengers/Bookings` skip lines starting with `#` or blank lines |
| **Type validation in requestRide** | Rejects type values other than -1, 0, 1 |
| **In-place B-tree updates** | Search returns a live pointer into the node; writes through it update the tree without re-insert |
| **Driver name with underscore** | `isNameString` accepts `_` so names like `Rahul_Kumar` are valid |

---

## 9. File Structure

```
ridehail_btree/
├── ridehail.h       ← all struct definitions, constants, function prototypes
├── ridehail.c       ← B-tree implementation + all application logic
├── main.c           ← menu-driven interface
├── drivers.txt      ← driver database (loaded on start, saved on change)
├── passengers.txt   ← passenger database
└── bookings.txt     ← booking history
```

### File Formats

**drivers.txt**
```
# id  name  type(0=cab,1=bike)  x  y
1  Rahul_Kumar  0  3  4
```

**passengers.txt**
```
# id  name  mobile
101  Ananya  9876543210
```

**bookings.txt**
```
# booking_id  d_ID  p_ID  type  distance
1 1 101 0 3.00
```

---

## 10. Building and Running

### Compile

```bash
gcc -Wall -Wextra -o ridehail main.c ridehail.c -lm
```

The `-lm` flag links the math library for `sqrtf()`.

### Run

```bash
./ridehail
```

Data files (`drivers.txt`, `passengers.txt`, `bookings.txt`) must be in the
same directory as the executable.

### Menu Options

```
1.  Add Driver              — insert into driver B-tree
2.  Add Passenger           — insert into passenger B-tree
3.  Request a Ride          — find nearest free driver, create booking
4.  Complete a Ride         — update booking, free driver, record earnings
5.  Show Available Vehicles — in-order traversal, print FREE drivers
6.  Show Booking History    — in-order traversal of booking B-tree
7.  Show Top Driver         — find driver with highest total earnings
8.  Show Frequent Pairs     — find most repeated (driver, passenger) pair
9.  Update Driver Location  — in-place update via B-tree search pointer
10. Delete a Driver         — B-tree delete with rebalancing
11. Driver Earnings         — sum fares for one driver
12. Range Search Passengers — list passengers with IDs in [lo, hi]
0.  Exit
```

---

## 11. Design Decisions and Trade-offs

### Records Embedded in Nodes (not pointers to heap)

**Pro**: No extra `malloc` per record; better cache behaviour; direct in-place
update through the pointer returned by search.

**Con**: Moving records during splits and merges copies the full struct
(e.g., a `Driver` is ~80 bytes).  For very large records you would store a
pointer to a heap-allocated record instead.

### Single B-Tree per Entity (keyed by ID)

**Pro**: Simple, clean, O(log n) lookup by ID.

**Con**: Spatial queries (nearest driver) require a full O(n) traversal
because the tree is sorted by ID, not by (x, y).  A production system would
maintain a separate **k-d tree** or **R-tree** for location queries.

### Callback + Context Pattern for Traversal

Instead of writing a new traversal function for every operation, a single
`inorderDrivers(node, callback, ctx)` is reused with different callbacks:

```c
inorderDrivers(dt->root, cbShowAvailable, &count);
inorderDrivers(dt->root, cbFindNearest,   &nc);
inorderDrivers(dt->root, cbFindTop,       &tc);
inorderDrivers(dt->root, cbWriteDriver,   fp);
```

This is essentially the **Visitor pattern** — the traversal logic is separated
from the per-node business logic.

### Why Not AVL/Red-Black Trees?

| Tree       | Balance guarantee | Node size | Typical use |
|------------|-------------------|-----------|-------------|
| AVL        | Height ≤ 1.44 log₂n | 1 key   | In-memory sets |
| Red-Black  | Height ≤ 2 log₂n  | 1 key   | Linux kernel, Java TreeMap |
| **B-tree** | Height ≤ log_t(n)  | t−1 to 2t−1 keys | **Databases**, file systems |

B-trees store multiple keys per node, which:
- Reduces tree height (fewer comparisons for large n)
- Fits a whole node in one cache line or one disk page
- Is the standard choice when data is or could be stored on disk

For this assignment the data is in-memory, but using a B-tree gives the correct
conceptual model for how real database indexes work.
