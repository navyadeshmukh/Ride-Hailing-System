#ifndef RH_H
#define RH_H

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

#define CAB   0
#define BIKE  1
#define ANY  -1

#define FREE   0
#define BOOKED 1

typedef struct {
    int x;
    int y;
} Location;

typedef struct Driver {
    int id;
    char name[NAME_LEN];
    int type;
    Location loc;
    int status;
    float earnings;
    struct Driver *next;
} Driver;

typedef struct Passenger {
    int id;
    char name[NAME_LEN];
    char mobile[MOBILE_LEN];
    int rides;
    struct Passenger *next;
} Passenger;

typedef struct Booking {
    int bid;
    int did;
    int pid;
    int type;
    float dist;
    float fare;
    int time;
    struct Booking *next;
} Booking;

void    addDriver(Driver **head, int id, char name[], int type, int x, int y);
void    deleteDriver(Driver **head, int id);
void    updateDriverLocation(Driver *head, int id, int x, int y);
Driver *findDriver(Driver *head, int id);
void    showAvailable(Driver *head);

void       addPassenger(Passenger **head, int id, char name[], char mobile[]);
Passenger *findPassenger(Passenger *head, int id);

Driver *findNearest(Driver *head, int x, int y, int type);
int     requestRide(Driver *dh, Passenger *ph, Booking **bh, int pid, int x, int y, int type);
void    completeRide(Driver *dh, Passenger *ph, Booking *bh, int bid, float dist);
void    showBookings(Booking *head);

float calculateEarnings(Driver *dh, Booking *bh, int id);
void  showTopDrivers(Driver *dh, Booking *bh);
void  showFrequentPairs(Driver *dh, Passenger *ph, Booking *bh);

void rewriteDriversToFile(Driver *head, const char *file);
void loadDrivers(Driver **head, const char *file);
void loadPassengers(Passenger **head, const char *file);
void loadBookings(Driver *dh, Passenger *ph, Booking **bh, const char *file);

void saveDriverToFile(Driver *d, const char *file);
void savePassengerToFile(Passenger *p, const char *file);
void saveBookings(Booking *bh, const char *file);

void freeDrivers(Driver **head);
void freePassengers(Passenger **head);
void freeBookings(Booking **head);

#endif
