#include "headers/stb_ds.h"
#include "headers/data_structs.h"
#include "headers/curses_wrapper.h"
#include "headers/data_editor.h"
#include <ncurses.h>
#include <ctype.h>
#include <string.h>

static int is_digit_char(int ch) {
    return ch >= '0' && ch <= '9';
}

static int is_valid_airport(const char *s) {
    return strlen(s) == 3 &&
           isalpha(s[0]) &&
           isalpha(s[1]) &&
           isalpha(s[2]);
}

static const char *EDIT_STEP_STRINGS[] = {"Carrier", "Flight", "Origin", "Destination", "Distance","Hour", "Minutes", "Name"};
static const int EDIT_STEP_STRING_SIZE = sizeof(EDIT_STEP_STRINGS) / sizeof(EDIT_STEP_STRINGS[0]);

enum {
    EDIT_STEP_CARRIER,
    EDIT_STEP_FLIGHT,
    EDIT_STEP_ORIGIN,
    EDIT_STEP_DEST,
    EDIT_STEP_DISTANCE,
    EDIT_STEP_HOUR,
    EDIT_STEP_MIN,
    EDIT_STEP_NAME,
};

static int is_numeric_step(int step) {
    return step == EDIT_STEP_FLIGHT ||
           step == EDIT_STEP_DISTANCE ||
           step == EDIT_STEP_HOUR ||
           step == EDIT_STEP_MIN;
}

static int is_valid_letters(const char *s, int expected_len) {
    if (strlen(s) != expected_len) {
        return 0;
    }
    for (int i = 0; i < expected_len; i++) {
        if (!isalpha(s[i]))
            return 0;
    }
    return 1;
}

static const char *step_hint(int step) {
    switch (step) {
    case EDIT_STEP_FLIGHT:
    case EDIT_STEP_DISTANCE:
    case EDIT_STEP_HOUR:
    case EDIT_STEP_MIN:
        return "Only numeric input allowed";
    case EDIT_STEP_CARRIER:
        return "Letters and numbers allowed (exactly 2 characters)";
    case EDIT_STEP_ORIGIN:
    case EDIT_STEP_DEST:
        return "Only letters allowed (exactly 3 characters)";
    case EDIT_STEP_NAME:
        return "Letters, numbers, and spaces allowed";
    default:
        return "Only letters allowed";
    }
}

Flight edit_flight_handler(int x, int y, Flight *flight, const char *csv_path) {
    int ch;
    clear();
    refresh();
    cbreak();
    
    Flight edited_flight = *flight;
    edited_flight.carrier = strdup(flight->carrier);
    edited_flight.origin = strdup(flight->origin);
    edited_flight.dest = strdup(flight->dest);
    edited_flight.name = strdup(flight->name);

    for (int i = 0; i < EDIT_STEP_STRING_SIZE; i++) {
        char text_buf[128];
        char *input_buffer = NULL;
        
        switch (i) {
            case EDIT_STEP_CARRIER:
                arrsetlen(input_buffer, strlen(edited_flight.carrier) + 1);
                strcpy(input_buffer, edited_flight.carrier);
                break;
            case EDIT_STEP_FLIGHT: {
                char flight_str[16];
                int len = snprintf(flight_str, sizeof(flight_str), "%d", edited_flight.flight);
                arrsetlen(input_buffer, len + 1);
                strcpy(input_buffer, flight_str);
                break;
            }
            case EDIT_STEP_ORIGIN:
                arrsetlen(input_buffer, strlen(edited_flight.origin) + 1);
                strcpy(input_buffer, edited_flight.origin);
                break;
            case EDIT_STEP_DEST:
                arrsetlen(input_buffer, strlen(edited_flight.dest) + 1);
                strcpy(input_buffer, edited_flight.dest);
                break;
            case EDIT_STEP_DISTANCE: {
                char dist_str[16];
                int len = snprintf(dist_str, sizeof(dist_str), "%d", edited_flight.distance);
                arrsetlen(input_buffer, len + 1);
                strcpy(input_buffer, dist_str);
                break;
            }
            case EDIT_STEP_HOUR: {
                char hour_str[8];
                int len = snprintf(hour_str, sizeof(hour_str), "%d", edited_flight.hour);
                arrsetlen(input_buffer, len + 1);
                strcpy(input_buffer, hour_str);
                break;
            }
            case EDIT_STEP_MIN: {
                char min_str[8];
                int len = snprintf(min_str, sizeof(min_str), "%d", edited_flight.min);
                arrsetlen(input_buffer, len + 1);
                strcpy(input_buffer, min_str);
                break;
            }
            case EDIT_STEP_NAME:
                arrsetlen(input_buffer, strlen(edited_flight.name) + 1);
                strcpy(input_buffer, edited_flight.name);
                break;
        }

        snprintf(text_buf, sizeof(text_buf),
                 "Edit %s (Enter to keep current)", EDIT_STEP_STRINGS[i]);

        clear();
        attron(A_ITALIC);
        char edit_title[128];
        snprintf(edit_title, sizeof(edit_title), "You're now editing flight ID: %d", flight->id);
        mvwprintw_wrapper(y-3, x, edit_title);
        mvwprintw_wrapper(y-2, x, text_buf);
        attroff(A_ITALIC);

        mvwprintw_wrapper(y + 1, x, step_hint(i));
        mvwprintw_wrapper(y + 2, x, "Press Escape or Q to cancel, Enter to keep current value");
        refresh();

        int visible_len = strlen(input_buffer);
        mvwprintw_wrapper2(y, x, visible_len, input_buffer);
        refresh();

        while ((ch = getch()) != '\n') {

            if (ch == 'q' || ch == 'Q' || ch == 27) { // 27 is Escape key
                arrfree(input_buffer);
                
                clear();
                mvwprintw_wrapper(y, x, "Flight editing cancelled.");
                mvwprintw_wrapper(y + 1, x, "Press any key to return to flight list...");
                getch();
                
                //-1 to indicate cancellation
                Flight cancelled_flight = {0};
                cancelled_flight.id = -1;
                return cancelled_flight;
            }

            if (ch == KEY_BACKSPACE || ch == 127 || ch == 8) {
                if (arrlen(input_buffer) > 1) { 

                    size_t len = arrlen(input_buffer) - 1;

                    if (len > 0) {
                      arrsetlen(input_buffer, len);
                      input_buffer[len - 1] = '\0';
                    }

                    move(y, 0);
                    clrtoeol();
                }
                mvwprintw_wrapper2(y, x, arrlen(input_buffer) - 1, input_buffer);
                continue;
            }

            if (is_numeric_step(i)) {
                if (!isdigit(ch))
                    continue;
            } else if (i == EDIT_STEP_CARRIER) {
                if (!isalnum(ch))
                    continue;
                ch = toupper(ch);
            } else if (i == EDIT_STEP_NAME) {
                if (!(isalnum(ch) || ch == ' ' || ch == '.'))
                    continue;
            } else {
                if (!isalpha(ch))
                    continue;
                ch = toupper(ch);
            }

            if ((i == EDIT_STEP_CARRIER && arrlen(input_buffer) >= 3) ||
                ((i == EDIT_STEP_ORIGIN || i == EDIT_STEP_DEST) && arrlen(input_buffer) >= 4)) {
                continue;
            }

            size_t len = arrlen(input_buffer) - 1;  

            arrsetlen(input_buffer, len + 2);      
            input_buffer[len] = ch;
            input_buffer[len + 1] = '\0';

            mvwprintw_wrapper2(y, x, arrlen(input_buffer) - 1, input_buffer);
            refresh();
        }

        switch (i) {
        case EDIT_STEP_CARRIER:
            if (arrlen(input_buffer) != 3) {
                i--;
                arrfree(input_buffer);
                continue;
            }
            free(edited_flight.carrier);
            edited_flight.carrier = strdup(input_buffer);
            break;

        case EDIT_STEP_FLIGHT:
            edited_flight.flight = atoi(input_buffer);
            break;

        case EDIT_STEP_ORIGIN:
            if (arrlen(input_buffer) != 4) {
                i--;
                arrfree(input_buffer);
                continue;
            }
            free(edited_flight.origin);
            edited_flight.origin = strdup(input_buffer);
            break;

        case EDIT_STEP_DEST:
            if (arrlen(input_buffer) != 4) {
                i--;
                arrfree(input_buffer);
                continue;
            }
            free(edited_flight.dest);
            edited_flight.dest = strdup(input_buffer);
            break;

        case EDIT_STEP_DISTANCE:
            edited_flight.distance = atoi(input_buffer);
            break;

        case EDIT_STEP_HOUR:
            edited_flight.hour = atoi(input_buffer);
            break;

        case EDIT_STEP_MIN:
            edited_flight.min = atoi(input_buffer);
            if (edited_flight.min < 0 || edited_flight.min > 59) {
                i--;
                arrfree(input_buffer);
                continue;
            }
            break;

        case EDIT_STEP_NAME:
            free(edited_flight.name);
            edited_flight.name = strdup(input_buffer);
            break;
        }

        arrfree(input_buffer);
    }

    if (csv_update_flight(csv_path, &edited_flight) != 0) {
        clear();
        mvwprintw_wrapper(y, x, "Failed to update flight in CSV file.");
        mvwprintw_wrapper(y + 1, x, "Press any key to return...");
        getch();
        
        free(edited_flight.carrier);
        free(edited_flight.origin);
        free(edited_flight.dest);
        free(edited_flight.name);
        
        Flight failed_flight = {0};
        failed_flight.id = -1;
        return failed_flight;
    }

    return edited_flight;
}
