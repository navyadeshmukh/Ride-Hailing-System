#ifndef RH_BTREE_H
#define RH_BTREE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define NAME_LEN    50
#define MOBILE_LEN  15
#define RADIUS      5.0f
#define CAB_RATE    10.0f
#define BIKE_RATE    5.0f
#define MAX_PAIRS   1000

#define CAB    0
#define BIKE   1
#define ANY   -1
#define FREE   0
#define BOOKED 1

/*
 * B-TREE ORDER (M):
 *   Maximum children per node = M
 *   Maximum keys per node     = M - 1
 *
 *   Every node (except root) has:
 *     - at least  ceil(M/2) - 1  keys
 *     - at least  ceil(M/2)      children
 *
 *   Root has at least 1 key (if not empty)
 *   Larger M → wider nodes → smaller height → fewer disk accesses.
 */
#define BTREE_M 5
#define BTREE_MAX_KEYS   (BTREE_M - 1)   // 4  
#define BTREE_MIN_KEYS   (ceil(BTREE_M/2) - 1)        // 2 
#define BTREE_MAX_CHILD  BTREE_M        // 5

typedef struct {
    int x, y;
} Location;   

typedef struct {
    int      id;
    char     name[NAME_LEN];
    int      type;       
    Location loc;
    int      status;     
    float    earnings;
} Driver;

typedef struct {
    int  id;
    char name[NAME_LEN];
    char mobile[MOBILE_LEN];
    int  rides;          
} Passenger;

typedef struct {
    int   bid;
    int   did;
    int   pid;
    int   type;          
    float dist;
    float fare;
    int   time;          
} Booking;

// B-TREE NODE

typedef struct BTreeNodeDriver {
    int    keys[BTREE_MAX_KEYS];
    Driver data[BTREE_MAX_KEYS];           // record stored alongside each key
    struct BTreeNodeDriver *children[BTREE_MAX_CHILD];
    int    n;                              // number of keys currently in this node
    int    leaf;
} BTreeNodeDriver;


typedef struct BTreeNodePassenger {
    int       keys[BTREE_MAX_KEYS];
    Passenger data[BTREE_MAX_KEYS];
    struct BTreeNodePassenger *children[BTREE_MAX_CHILD];
    int       n;
    int       leaf;
} BTreeNodePassenger;


typedef struct BTreeNodeBooking {
    int     keys[BTREE_MAX_KEYS];
    Booking data[BTREE_MAX_KEYS];
    struct BTreeNodeBooking *children[BTREE_MAX_CHILD];
    int     n;
    int     leaf;
} BTreeNodeBooking;

// B-TREE ROOT WRAPPERS
typedef struct { BTreeNodeDriver    *root; } DriverTree;   // wrapper holds a single pointer to the root node of its corresponding tree
typedef struct { BTreeNodePassenger *root; } PassengerTree;
typedef struct { BTreeNodeBooking   *root; } BookingTree;


// DRIVER B-TREE
void    btDriverInsert(DriverTree *t, Driver d);
Driver *btDriverSearch(BTreeNodeDriver *node, int id);
void    btDriverDelete(DriverTree *t, int id);
void    btDriverFree(BTreeNodeDriver *node);

// PASSENGER B-TREE
void       btPassengerInsert(PassengerTree *t, Passenger p);
Passenger *btPassengerSearch(BTreeNodePassenger *node, int id);
void       btPassengerFree(BTreeNodePassenger *node);

// BOOKING B-TREE
void     btBookingInsert(BookingTree *t, Booking b);
Booking *btBookingSearch(BTreeNodeBooking *node, int id);
void     btBookingFree(BTreeNodeBooking *node);

// APPLICATION LOGIC
void    addDriver(DriverTree *dt, int id, char name[], int type, int x, int y);
void    deleteDriver(DriverTree *dt, int id);
void    updateDriverLocation(DriverTree *dt, int id, int x, int y);
void    showAvailable(DriverTree *dt);

void    addPassenger(PassengerTree *pt, int id, char name[], char mobile[]);

Driver *findNearestDriver(DriverTree *dt, int x, int y, int type);
int     requestRide(DriverTree *dt, PassengerTree *pt, BookingTree *bt,
                    int pid, int x, int y, int type);
void    completeRide(DriverTree *dt, PassengerTree *pt, BookingTree *bt,
                     int bid, float dist);
void    showBookings(BookingTree *bt);

float   calculateEarnings(BookingTree *bt, int did);
void    showTopDrivers(DriverTree *dt, BookingTree *bt);
void    showFrequentPairs(DriverTree *dt, PassengerTree *pt, BookingTree *bt);
void    rangeSearchPassengers(PassengerTree *pt, int p_id1, int p_id2);
void    driverEarnings(DriverTree *dt, BookingTree *bt, int id);

// FILE I/O
void loadDrivers   (DriverTree    *dt, const char *file);
void loadPassengers(PassengerTree *pt, const char *file);
void loadBookings  (DriverTree *dt, PassengerTree *pt,
                    BookingTree *bt, const char *file);

void saveDriverToFile   (Driver    *d, const char *file);
void savePassengerToFile(Passenger *p, const char *file);
void saveBookings       (BookingTree *bt, const char *file);
void rewriteDriversToFile(DriverTree *dt, const char *file);

#endif // RH_BTREE_H 
