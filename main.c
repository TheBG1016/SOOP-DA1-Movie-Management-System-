#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SHOWS 3
#define ROWS 5
#define COLS 10
#define SEATS (ROWS*COLS)
#define MAX_LINE 1024
#define BOOKINGS_FILE "bookings.txt"

typedef struct {
    int id;
    char name[100];
    int showIndex;
    int seatsCount;
    char seats[SEATS][4];
    double total;
    char timestamp[64];
} Booking;

const char *showNames[SHOWS] = {
    "The Silent Dawn",
    "Galactic Odyssey",
    "Mystery of the Manor"
};
double showPrices[SHOWS] = {120.0, 150.0, 100.0};

void printLine() {
    printf("====================================================\n");
}

void clearInput() {
    while (getchar() != '\n');
}

int seatIndexFromLabel(const char *label) {
    if (!label || strlen(label) < 2) return -1;
    char rowch = label[0];
    int row = rowch - 'A';
    int col = atoi(label + 1);
    if (row < 0 || row >= ROWS || col < 1 || col > COLS) return -1;
    return row * COLS + (col - 1);
}

void loadBookedSeats(int booked[SHOWS][SEATS], int *maxBookingID) {
    FILE *f = fopen(BOOKINGS_FILE, "r");
    char line[MAX_LINE];
    *maxBookingID = 0;

    if (!f) return;

    while (fgets(line, sizeof(line), f)) {
        char *tok = strtok(line, "|");
        int id = atoi(tok);
        if (id > *maxBookingID) *maxBookingID = id;

        strtok(NULL, "|");
        int sidx = atoi(strtok(NULL, "|"));
        char *seatsStr = strtok(NULL, "|");

        char *seatTok = strtok(seatsStr, ",");
        while (seatTok) {
            int idx = seatIndexFromLabel(seatTok);
            if (idx >= 0) booked[sidx][idx] = 1;
            seatTok = strtok(NULL, ",");
        }
    }
    fclose(f);
}

void displayShows() {
    printLine();
    printf("          [*] AVAILABLE SHOWS\n");
    printLine();
    printf("   No.    Show Name                 Price\n");
    printf("   ===    =========================  =======\n");
    for (int i = 0; i < SHOWS; i++)
        printf("    %d     %-25s  Rs. %6.2f\n", i+1, showNames[i], showPrices[i]);
    printLine();
}

void displaySeatLayout(int sidx, int booked[SHOWS][SEATS]) {
    printLine();
    printf("          [!] SEAT LAYOUT - %s\n", showNames[sidx]);
    printLine();

    printf("          ");
    for (int c = 1; c <= COLS; c++)
        printf(" %2d", c);
    printf("\n");

    for (int r = 0; r < ROWS; r++) {
        printf("    %c  ", 'A'+r);
        for (int c = 0; c < COLS; c++) {
            int idx = r*COLS + c;
            printf(" [%c]", booked[sidx][idx] ? 'X' : 'O');
        }
        printf("\n");
    }

    printf("\n    (O) = Available  (X) = Booked  SCREEN AHEAD >>\n");
    
    int bookedCnt = 0;
    for (int i = 0; i < SEATS; i++)
        if (booked[sidx][i]) bookedCnt++;
    
    printf("    Total Available: %d/%d seats\n", SEATS - bookedCnt, SEATS);
    printLine();
}

void saveBooking(Booking *b) {
    FILE *f = fopen(BOOKINGS_FILE, "a");
    if (!f) return;

    fprintf(f, "%d|%s|%d|", b->id, b->name, b->showIndex);
    for (int i = 0; i < b->seatsCount; i++) {
        fprintf(f, "%s", b->seats[i]);
        if (i < b->seatsCount - 1) fprintf(f, ",");
    }
    fprintf(f, "|%.2f|%s\n", b->total, b->timestamp);

    fclose(f);
}

void createBooking(int booked[SHOWS][SEATS], int *maxBookingID) {
    Booking b;

    printLine();
    printf("          [#] BOOK TICKETS NOW [#]\n");
    printLine();
    
    printf("Enter your name: ");
    fgets(b.name, sizeof(b.name), stdin);
    b.name[strcspn(b.name, "\n")] = 0;

    displayShows();

    printf("Select show (1-%d): ", SHOWS);
    int s;
    scanf("%d", &s);
    clearInput();

    if (s < 1 || s > SHOWS) {
        printf("Invalid selection!\n");
        return;
    }
    b.showIndex = s - 1;

    displaySeatLayout(b.showIndex, booked);

    printf("Number of seats to book: ");
    int n;
    scanf("%d", &n);
    clearInput();

    if (n < 1 || n > SEATS) {
        printf("Invalid number of seats!\n");
        return;
    }

    b.seatsCount = 0;

    for (int i = 0; i < n; i++) {
        char seat[10];
        printf("Seat #%d (e.g., A5): ", i + 1);
        fgets(seat, sizeof(seat), stdin);
        seat[strcspn(seat, "\n")] = 0;

        int idx = seatIndexFromLabel(seat);

        if (idx < 0) {
            printf("   [X] Invalid seat format! Use format like A1, B5, etc.\n");
            i--;
            continue;
        }
        
        if (booked[b.showIndex][idx]) {
            printf("   [X] Seat already booked! Try another.\n");
            i--;
            continue;
        }

        booked[b.showIndex][idx] = 1;
        strcpy(b.seats[b.seatsCount++], seat);
        printf("   [+] Seat %s confirmed\n", seat);
    }

    b.total = showPrices[b.showIndex] * b.seatsCount;
    b.id = ++(*maxBookingID);

    time_t t = time(NULL);
    strftime(b.timestamp, 64, "%Y-%m-%d %H:%M:%S", localtime(&t));

    saveBooking(&b);

    printLine();
    printf("[=] BOOKING CONFIRMED [=]\n");
    printLine();
    printf("          [*] BOOKING RECEIPT [*]\n");
    printf("\n");
    printf("  Booking ID      : %d\n", b.id);
    printf("  Customer Name   : %s\n", b.name);
    printf("  Show            : %s\n", showNames[b.showIndex]);
    printf("  Seats           : %s", b.seats[0]);
    for (int i = 1; i < b.seatsCount; i++) {
        if (i % 3 == 0) printf("\n                    %s", b.seats[i]);
        else printf(", %s", b.seats[i]);
    }
    printf("\n");
    printf("  Price per Seat  : Rs. %.2f\n", showPrices[b.showIndex]);
    printf("  Quantity        : %d\n", b.seatsCount);
    printf("\n");
    printf("  TOTAL AMOUNT    : Rs. %.2f\n", b.total);
    printf("\n");
    printf("  Date & Time     : %s\n", b.timestamp);
}

void viewBooking() {
    int id;
    printf("Enter BookingID: ");
    scanf("%d", &id);
    clearInput();

    FILE *f = fopen(BOOKINGS_FILE, "r");
    if (!f) {
        printf("No bookings found.\n");
        return;
    }

    char line[MAX_LINE];
    int found = 0;

    while (fgets(line, sizeof(line), f)) {
        char copy[MAX_LINE];
        strcpy(copy, line);

        int bid = atoi(strtok(copy, "|"));

        if (bid == id) {
            found = 1;
            char *name = strtok(NULL, "|");
            int sidx = atoi(strtok(NULL, "|"));
            char *seats = strtok(NULL, "|");
            char *total = strtok(NULL, "|");
            char *timestamp = strtok(NULL, "|");

            timestamp[strcspn(timestamp, "\n")] = 0;

            printLine();
            printf("          [D] BOOKING DETAILS [D]\n");
            printLine();
            printf("  Booking ID      : %d\n", bid);
            printf("  Customer Name   : %s\n", name);
            printf("  Show            : %s\n", showNames[sidx]);
            printf("  Price per Seat  : Rs. %.2f\n", showPrices[sidx]);
            printf("  Seats           : %s\n", seats);
            printf("  Total Amount    : Rs. %s\n", total);
            printf("  Booking Date    : %s\n", timestamp);
            printf("\n");
            printLine();
            break;
        }
    }

    fclose(f);

    if (!found) {
        printf("[X] Booking ID %d not found.\n", id);
    }
}

void occupancyReport(int booked[SHOWS][SEATS]) {
    printLine();
    printf("OCCUPANCY REPORT\n");
    printLine();

    for (int i = 0; i < SHOWS; i++) {
        int bookedCount = 0;
        for (int j = 0; j < SEATS; j++) {
            if (booked[i][j]) bookedCount++;
        }

        int availableCount = SEATS - bookedCount;
        double occupancyPercent = (double)bookedCount / SEATS * 100;

        printf("\n%-25s\n", showNames[i]);
        printf("  Total Seats       : %d\n", SEATS);
        printf("  Booked Seats      : %d\n", bookedCount);
        printf("  Available Seats   : %d\n", availableCount);
        printf("  Occupancy         : %.1f%%\n", occupancyPercent);
        printf("  Status            : ");

        if (occupancyPercent >= 90) printf("[ALMOST FULL] ");
        else if (occupancyPercent >= 70) printf("[CROWDED] ");
        else if (occupancyPercent >= 40) printf("[FAIR] ");
        else printf("[AVAILABLE] ");

        int barLength = (int)(occupancyPercent / 5);
        printf("[");
        for (int b = 0; b < 20; b++) {
            printf("%s", b < barLength ? "=" : " ");
        }
        printf("]\n");
    }

    printLine();
}

void cancelBooking(int booked[SHOWS][SEATS]) {
    int id;
    printf("Enter BookingID: ");
    scanf("%d", &id);
    clearInput();

    FILE *f = fopen(BOOKINGS_FILE, "r");
    FILE *temp = fopen("temp.txt", "w");

    char line[MAX_LINE];
    int found = 0;

    while (fgets(line, sizeof(line), f)) {
        char copy[MAX_LINE];
        strcpy(copy, line);

        int bid = atoi(strtok(copy, "|"));

        if (bid == id) {
            found = 1;
            strtok(NULL, "|");
            int sidx = atoi(strtok(NULL, "|"));
            char *seats = strtok(NULL, "|");

            char *tok = strtok(seats, ",");
            while (tok) {
                int idx = seatIndexFromLabel(tok);
                if (idx >= 0) booked[sidx][idx] = 0;
                tok = strtok(NULL, ",");
            }
            continue;
        }
        fputs(line, temp);
    }

    fclose(f);
    fclose(temp);
    remove(BOOKINGS_FILE);
    rename("temp.txt", BOOKINGS_FILE);

    if (found) {
        printLine();
        printf("CANCELLATION CONFIRMATION\n");
        printLine();
        printf("Booking ID %d has been cancelled successfully.\n", id);
        printLine();
    }
    else printf("Booking ID %d not found.\n", id);
}

int main() {
    int booked[SHOWS][SEATS] = {0};
    int maxBookingID = 0;

    loadBookedSeats(booked, &maxBookingID);

    while (1) {
        printLine();
        printf("       [MOVIE TICKET BOOKING SYSTEM]\n");
        printLine();
        printf("  1. View Available Shows\n");
        printf("  2. View Seat Layout\n");
        printf("  3. Book Tickets\n");
        printf("  4. View Booking Details\n");
        printf("  5. Occupancy Report\n");
        printf("  6. Cancel Booking\n");
        printf("  7. Exit\n");
        printLine();
        printf("Enter your choice: ");

        int ch;
        if (scanf("%d", &ch) != 1) {
            clearInput();
            continue;
        }
        clearInput();

        switch (ch) {
            case 1:
                displayShows();
                break;
            case 2: {
                int s;
                displayShows();
                printf("Select show (1-%d): ", SHOWS);
                scanf("%d", &s);
                clearInput();
                if (s >= 1 && s <= SHOWS)
                    displaySeatLayout(s - 1, booked);
                else
                    printf("Invalid show selection.\n");
                break;
            }
            case 3:
                createBooking(booked, &maxBookingID);
                break;
            case 4:
                viewBooking();
                break;
            case 5:
                occupancyReport(booked);
                break;
            case 6:
                cancelBooking(booked);
                break;
            case 7:
                printf("Thank you for using Movie Booking System!\n");
                return 0;
            default:
                printf("Invalid choice. Please try again.\n");
        }
    }

    return 0;
}
