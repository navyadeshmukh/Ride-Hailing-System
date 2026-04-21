#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "ridehail.h"

static int isNumber(const char *s)
{
    if (!s || *s == '\0') return 0;
    for (int i = 0; s[i]; i++)
        if (!isdigit((unsigned char)s[i])) return 0;
    return 1;
}

// Accepts underscore so names like "Rahul_Kumar" pass
static int isNameString(const char *s)
{
    if (!s || *s == '\0') return 0;
    for (int i = 0; s[i]; i++)
        if (!isalpha((unsigned char)s[i]) && s[i] != '_') return 0;
    return 1;
}

static void printMenu(void)
{
    printf("Ride-Hailing System [AVL Tree]\n\n");
    printf("1.  Add Driver\n");
    printf("2.  Add Passenger\n");
    printf("3.  Request a Ride\n");
    printf("4.  Complete a Ride\n");
    printf("5.  Show Available Vehicles\n");
    printf("6.  Show Booking History\n");
    printf("7.  Show Top Driver\n");
    printf("8.  Show Frequent Pairs\n");
    printf("9.  Update Driver Location\n");
    printf("10. Delete a Driver\n");
    printf("11. Driver Earnings\n");
    printf("12. Range Search Passengers\n");
    printf("0.  Exit\n\n");
    printf("Choice: ");
}

int main(void)
{
    DriverTree    dt = { NULL };
    PassengerTree pt = { NULL };
    BookingTree   bt = { NULL };

    printf("Loading data...\n");
    loadDrivers   (&dt, "drivers.txt");
    loadPassengers(&pt, "passengers.txt");
    loadBookings  (&dt, &pt, &bt, "bookings.txt");
    printf("Data loaded.\n");

    int  choice;
    char input[128];

    do {
        printMenu();

        if (!fgets(input, sizeof(input), stdin)) continue;
        if (sscanf(input, "%d", &choice) != 1) {
            printf("Invalid choice.\n");
            choice = -1;
            continue;
        }

        switch (choice) {

        case 1: {
            int  id, type, x, y;
            char name[NAME_LEN];

            printf("Driver ID   : ");
            fgets(input, sizeof(input), stdin);
            input[strcspn(input, "\n")] = 0;
            if (!isNumber(input)) { printf("Invalid ID.\n"); break; }
            id = atoi(input);

            printf("Name        : ");
            fgets(name, sizeof(name), stdin);
            name[strcspn(name, "\n")] = 0;
            if (!isNameString(name)) { printf("Invalid name (letters/underscores only).\n"); break; }

            printf("Type (0=Cab, 1=Bike): ");
            fgets(input, sizeof(input), stdin);
            input[strcspn(input, "\n")] = 0;
            if (!isNumber(input)) { printf("Invalid type.\n"); break; }
            type = atoi(input);
            if (type != CAB && type != BIKE) { printf("Type must be 0 or 1.\n"); break; }

            printf("Location x  : ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &x) != 1) { printf("Invalid x.\n"); break; }

            printf("Location y  : ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &y) != 1) { printf("Invalid y.\n"); break; }

            addDriver(&dt, id, name, type, x, y);

            // Persist to file only if insertion succeeded
            Driver *added = avlDriverSearch(dt.root, id);
            if (added) saveDriverToFile(added, "drivers.txt");
            break;
        }

        case 2: {
            int  id;
            char name[NAME_LEN], mobile[MOBILE_LEN];

            printf("Passenger ID: ");
            fgets(input, sizeof(input), stdin);
            input[strcspn(input, "\n")] = 0;
            if (!isNumber(input)) { printf("Invalid ID.\n"); break; }
            id = atoi(input);

            printf("Name        : ");
            fgets(name, sizeof(name), stdin);
            name[strcspn(name, "\n")] = 0;
            if (!isNameString(name)) { printf("Invalid name.\n"); break; }

            printf("Mobile      : ");
            fgets(mobile, sizeof(mobile), stdin);
            mobile[strcspn(mobile, "\n")] = 0;
            if (!isNumber(mobile) || strlen(mobile) < 10) {
                printf("Invalid mobile (10 digits min).\n"); break;
            }

            addPassenger(&pt, id, name, mobile);

            Passenger *added = avlPassengerSearch(pt.root, id);
            if (added) savePassengerToFile(added, "passengers.txt");
            break;
        }

        case 3: {
            int pid, x, y, type;

            printf("Passenger ID: ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &pid) != 1) { printf("Invalid ID.\n"); break; }

            printf("Location x  : ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &x) != 1) { printf("Invalid x.\n"); break; }

            printf("Location y  : ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &y) != 1) { printf("Invalid y.\n"); break; }

            printf("Type (-1=Any, 0=Cab, 1=Bike): ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &type) != 1) { printf("Invalid type.\n"); break; }
            if (type != ANY && type != CAB && type != BIKE) {
                printf("Type must be -1, 0, or 1.\n"); break;
            }

            int bid = requestRide(&dt, &pt, &bt, pid, x, y, type);
            if (bid != -1) saveBookings(&bt, "bookings.txt");
            break;
        }

        case 4: {
            int   bid;
            float dist;

            printf("Booking ID  : ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &bid) != 1) { printf("Invalid booking ID.\n"); break; }

            printf("Distance(km): ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%f", &dist) != 1) { printf("Invalid distance.\n"); break; }

            completeRide(&dt, &pt, &bt, bid, dist);
            saveBookings(&bt, "bookings.txt");
            break;
        }

        case 5:  showAvailable(&dt);                        break;
        case 6:  showBookings(&bt);                         break;
        case 7:  showTopDrivers(&dt, &bt);                  break;
        case 8:  showFrequentPairs(&dt, &pt, &bt);          break;

        case 9: {
            int id, x, y;
            printf("Driver ID   : ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &id) != 1) { printf("Invalid ID.\n"); break; }
            printf("New x       : ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &x) != 1) { printf("Invalid x.\n"); break; }
            printf("New y       : ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &y) != 1) { printf("Invalid y.\n"); break; }
            updateDriverLocation(&dt, id, x, y);
            break;
        }

        case 10: {
            int id;
            printf("Driver ID   : ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &id) != 1) { printf("Invalid ID.\n"); break; }
            deleteDriver(&dt, id);
            rewriteDriversToFile(&dt, "drivers.txt");
            break;
        }

        case 11: {
            int id;
            printf("Driver ID   : ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &id) != 1) { printf("Invalid ID.\n"); break; }
            driverEarnings(&dt, &bt, id);
            break;
        }

        case 12: {
            int lo, hi;
            printf("From P_ID   : ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &lo) != 1) { printf("Invalid ID.\n"); break; }
            printf("To   P_ID   : ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &hi) != 1) { printf("Invalid ID.\n"); break; }
            rangeSearchPassengers(&pt, lo, hi);
            break;
        }

        case 0:
            printf("Goodbye!\n");
            break;

        default:
            printf("Invalid choice. Enter 0-12.\n");
        }

    } while (choice != 0);

    // Free all AVL tree memory
    avlDriverFree(dt.root);
    avlPassengerFree(pt.root);
    avlBookingFree(bt.root);

    return 0;
}
