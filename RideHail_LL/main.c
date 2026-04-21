#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "ridehail.h"

static void printMenu(void)
{
    printf("\n Ride-Hailing System \n");
    printf("1.  Add Driver\n");
    printf("2.  Add Passenger\n");
    printf("3.  Request a Ride\n");
    printf("4.  Complete a Ride\n");
    printf("5.  Show Available Vehicles\n");
    printf("6.  Show Booking History\n");
    printf("7.  Show Top Drivers\n");
    printf("8.  Show Frequent Pairs\n");
    printf("9.  Update Driver Location\n");
    printf("10. Delete a Driver\n");
    printf("11. Driver Earnings\n");
    printf("0.  Exit\n");
    printf("Choice: ");
}

int isNumber(char *str)
{
    if (*str == '\0') return 0;
    for (int i = 0; str[i]; i++)
        if (!isdigit(str[i])) return 0;
    return 1;
}

int isAlphaString(char *str)
{
    if (*str == '\0') return 0;
    for (int i = 0; str[i]; i++)
        if (!isalpha(str[i])) return 0;
    return 1;
}


int main(void)
{
    Driver    *drivers    = NULL;
    Passenger *passengers = NULL;
    Booking   *bookings   = NULL;

    printf("Loading data...\n");
    loadDrivers(&drivers, "drivers.txt");
    loadPassengers(&passengers, "passengers.txt");
    loadBookings(drivers, passengers, &bookings, "bookings.txt");

    int choice;
    char input[100];

    do {
        printMenu();

        if (!fgets(input, sizeof(input), stdin)) continue;
        if (sscanf(input, "%d", &choice) != 1) {
            printf("Invalid choice.\n");
            continue;
        }

        switch (choice) {

        case 1: {
            int id, type, x, y;
            char name[NAME_LEN];

            printf("Driver ID: ");
            fgets(input, sizeof(input), stdin);
            input[strcspn(input, "\n")] = 0;
            if (!isNumber(input)) {
                printf("Invalid ID.\n");
                break;
            }
            id = atoi(input);

            printf("Name: ");
            fgets(name, sizeof(name), stdin);
            name[strcspn(name, "\n")] = 0;
            if (!isAlphaString(name)) {
                printf("Invalid name (alphabets only).\n");
                break;
            }

            printf("Type (0=Cab, 1=Bike): ");
            fgets(input, sizeof(input), stdin);
            input[strcspn(input, "\n")] = 0;
            if (!isNumber(input)) {
                printf("Invalid type.\n");
                break;
            }
            type = atoi(input);
            if (type != CAB && type != BIKE) {
                printf("Invalid vehicle type.\n");
                break;
            }

            printf("Location x: ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &x) != 1) {
                printf("Invalid X coordinate.\n");
                break;
            }

            printf("Location y: ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &y) != 1) {
                printf("Invalid Y coordinate.\n");
                break;
            }

            addDriver(&drivers, id, name, type, x, y);

            Driver *added = findDriver(drivers, id);
            if (added) saveDriverToFile(added, "drivers.txt");

            break;
        }

        case 2: {
            int id;
            char name[NAME_LEN], mobile[MOBILE_LEN];

            printf("Passenger ID: ");
            fgets(input, sizeof(input), stdin);
            input[strcspn(input, "\n")] = 0;
            if (!isNumber(input)) {
                printf("Invalid ID.\n");
                break;
            }
            id = atoi(input);

            printf("Name: ");
            fgets(name, sizeof(name), stdin);
            name[strcspn(name, "\n")] = 0;
            if (!isAlphaString(name)) {
                printf("Invalid name.\n");
                break;
            }

            printf("Mobile: ");
            fgets(mobile, sizeof(mobile), stdin);
            mobile[strcspn(mobile, "\n")] = 0;
            if (!isNumber(mobile) || strlen(mobile) < 10) {
                printf("Invalid mobile number.\n");
                break;
            }

            addPassenger(&passengers, id, name, mobile);

            Passenger *added = findPassenger(passengers, id);
            if (added) savePassengerToFile(added, "passengers.txt");

            break;
        }

        case 3: {
            int pid, x, y, type;

            printf("Passenger ID: ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &pid) != 1) {
                printf("Invalid ID.\n");
                break;
            }

            printf("Location x: ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &x) != 1) {
                printf("Invalid X.\n");
                break;
            }

            printf("Location y: ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &y) != 1) {
                printf("Invalid Y.\n");
                break;
            }

            printf("Type (-1=Any, 0=Cab, 1=Bike): ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &type) != 1) {
                printf("Invalid type.\n");
                break;
            }

            int bid = requestRide(drivers, passengers, &bookings, pid, x, y, type);
            if (bid == -1) printf("Ride not booked.\n");
            else saveBookings(bookings, "bookings.txt");

            break;
        }

        case 4: {
            int bid;
            float dist;

            printf("Booking ID: ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &bid) != 1) {
                printf("Invalid booking ID.\n");
                break;
            }

            printf("Distance (km): ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%f", &dist) != 1) {
                printf("Invalid distance.\n");
                break;
            }

            completeRide(drivers, passengers, bookings, bid, dist);
            saveBookings(bookings, "bookings.txt");
            break;
        }

        case 5:
            showAvailable(drivers);
            break;

        case 6:
            showBookings(bookings);
            break;

        case 7:
            showTopDrivers(drivers, bookings);
            break;

        case 8:
            showFrequentPairs(drivers, passengers, bookings);
            break;

        case 9: {
            int id, x, y;

            printf("Driver ID: ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &id) != 1) {
                printf("Invalid ID.\n");
                break;
            }

            printf("New x: ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &x) != 1) {
                printf("Invalid X.\n");
                break;
            }

            printf("New y: ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &y) != 1) {
                printf("Invalid Y.\n");
                break;
            }

            updateDriverLocation(drivers, id, x, y);
            break;
        }

        case 10: {
            int id;

            printf("Driver ID: ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &id) != 1) {
                printf("Invalid ID.\n");
                break;
            }

            deleteDriver(&drivers, id);
            rewriteDriversToFile(drivers, "drivers.txt");
            break;
        }

        case 11: {
            int id;

            printf("Driver ID: ");
            fgets(input, sizeof(input), stdin);
            if (sscanf(input, "%d", &id) != 1) {
                printf("Invalid ID.\n");
                break;
            }

            float e = calculateEarnings(drivers, bookings, id);
            if (e >= 0) printf("Earnings: Rs %.2f\n", e);
            break;
        }

        case 0:
            printf("Bye\n");
            break;

        default:
            printf("Invalid choice.\n");
        }

    } while (choice != 0);

    freeDrivers(&drivers);
    freePassengers(&passengers);
    freeBookings(&bookings);

    return 0;
}