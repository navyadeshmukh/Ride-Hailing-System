#ifndef RH_AVL_H
#define RH_AVL_H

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


typedef struct AVLNodeDriver {
    int      key;   // driver id
    Driver   data;
    int      height;
    struct AVLNodeDriver *left, *right;
} AVLNodeDriver;

typedef struct AVLNodePassenger {
    int       key;  // passenger id
    Passenger data;
    int       height;
    struct AVLNodePassenger *left, *right;
} AVLNodePassenger;

typedef struct AVLNodeBooking {
    int     key;    // booking id
    Booking data;
    int     height;
    struct AVLNodeBooking *left, *right;
} AVLNodeBooking;

// wrappers
typedef struct { AVLNodeDriver    *root; } DriverTree;
typedef struct { AVLNodePassenger *root; } PassengerTree;
typedef struct { AVLNodeBooking   *root; } BookingTree;


// Driver AVL
void     avlDriverInsert(DriverTree *t, Driver d);
Driver  *avlDriverSearch(AVLNodeDriver *node, int id);
void     avlDriverDelete(DriverTree *t, int id);
void     avlDriverFree(AVLNodeDriver *node);

// Passenger AVL
void       avlPassengerInsert(PassengerTree *t, Passenger p);
Passenger *avlPassengerSearch(AVLNodePassenger *node, int id);
void       avlPassengerFree(AVLNodePassenger *node);

// Booking AVL
void     avlBookingInsert(BookingTree *t, Booking b);
Booking *avlBookingSearch(AVLNodeBooking *node, int id);
void     avlBookingFree(AVLNodeBooking *node);

// Application logic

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


// File I/O 
void loadDrivers   (DriverTree    *dt, const char *file);
void loadPassengers(PassengerTree *pt, const char *file);
void loadBookings  (DriverTree *dt, PassengerTree *pt,
                    BookingTree *bt, const char *file);

void saveDriverToFile   (Driver    *d, const char *file);
void savePassengerToFile(Passenger *p, const char *file);
void saveBookings       (BookingTree *bt, const char *file);
void rewriteDriversToFile(DriverTree *dt, const char *file);

#endif
