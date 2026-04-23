#include "headers/stb_ds.h"
#include "headers/data_structs.h"
#include "headers/curses_wrapper.h"
#include "headers/data_editor.h"
#include <ncurses.h>
#include <ctype.h>
#define STRLEN(buf) (arrlen(buf) - 1)

static int get_next_id() {
    int count;
    Flight *flights = get_all_flights("./flight.csv", &count);
    
    if (!flights || count == 0) {
        return 1; 
    }
    
    int max_id = 0;
    for (int i = 0; i < count; i++) {
        if (flights[i].id > max_id) {
            max_id = flights[i].id;
        }
    }
    
    free_flights(flights, count);
    return max_id + 1;
}

static int is_digit_char(int ch) {
    return ch >= '0' && ch <= '9';
}

static int is_valid_airport(const char *s) {
    return strlen(s) == 3 &&
           isalpha(s[0]) &&
           isalpha(s[1]) &&
           isalpha(s[2]);
}

const char *STEP_STRINGS[] = {"Carrier", "Flight", "Origin", "Destination", "Distance","Hour", "Minutes", "Name"};
const int STEP_STRING_SIZE = sizeof(STEP_STRINGS) / sizeof(STEP_STRINGS[0]);

enum {
    STEP_CARRIER,
    STEP_FLIGHT,
    STEP_ORIGIN,
    STEP_DEST,
    STEP_DISTANCE,
    STEP_HOUR,
    STEP_MIN,
    STEP_NAME,
};

static int is_numeric_step(int step) {
    return step == STEP_FLIGHT ||
           step == STEP_DISTANCE ||
           step == STEP_HOUR ||
           step == STEP_MIN;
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
    case STEP_FLIGHT:
    case STEP_DISTANCE:
    case STEP_HOUR:
    case STEP_MIN:
        return "Only numeric input allowed";
    case STEP_CARRIER:
        return "Letters and numbers allowed (exactly 2 characters)";
    case STEP_ORIGIN:
    case STEP_DEST:
        return "Only letters allowed (exactly 3 characters)";
    case STEP_NAME:
        return "Letters, numbers, and spaces allowed";
    default:
        return "Only letters allowed";
    }
}

Flight add_flight_handler(int x, int y) {
    int ch;
    clear();
    refresh();
    cbreak();
    attron(A_ITALIC);
    refresh();

    Flight new_flight = {0};
    new_flight.id = get_next_id();

    for (int i = 0; i < STEP_STRING_SIZE; i++) {
        char text_buf[128];
        char *input_buffer = NULL;
        arrsetlen(input_buffer, 1);
        input_buffer[0] = '\0';
        snprintf(text_buf, sizeof(text_buf),
                 "Please enter the: %s", STEP_STRINGS[i]);

        clear();
        attron(A_ITALIC);
        mvwprintw_wrapper(y-3, x, "You're now adding a flight");
        mvwprintw_wrapper(y-2, x, text_buf);
        attroff(A_ITALIC);

        mvwprintw_wrapper(y + 1, x, step_hint(i));
        mvwprintw_wrapper(y + 2, x, "Press Escape or Q to cancel and go back to the list");
        refresh();

        while ((ch = getch()) != '\n') {

            if (ch == 'q' || ch == 'Q' || ch == 27) { // 27 is Escape key
                arrfree(input_buffer);
                clear();
                mvwprintw_wrapper(y, x, "Flight addition cancelled.");
                mvwprintw_wrapper(y + 1, x, "Press any key to return to flight list...");
                getch();
                
                Flight cancelled_flight = {0};
                cancelled_flight.id = -1;
                return cancelled_flight;
            }

            if (ch == KEY_BACKSPACE || ch == 127 || ch == 8) {
                if (arrlen(input_buffer) > 0) {

                    size_t len = arrlen(input_buffer) - 1;

                    if (len > 0) {
                      arrsetlen(input_buffer, len);
                      input_buffer[len - 1] = '\0';
                    }

                    move(y, 0);
                    clrtoeol();
                }
                mvwprintw_wrapper2(y, x, arrlen(input_buffer), input_buffer);
                continue;
            }

            if (is_numeric_step(i)) {
                if (!isdigit(ch))
                    continue;
            } else if (i == STEP_CARRIER) {
                if (!isalnum(ch))
                    continue;
                ch = toupper(ch);
            } else if (i == STEP_NAME) {
                if (!(isalnum(ch) || ch == ' ' || ch == '.'))
                    continue;
            } else {
                if (!isalpha(ch))
                    continue;
                ch = toupper(ch);
            }

            if ((i == STEP_CARRIER && arrlen(input_buffer) >= 3) ||
                ((i == STEP_ORIGIN || i == STEP_DEST) && arrlen(input_buffer) >= 4)) {
                continue;
            }

            size_t len = arrlen(input_buffer) - 1;  

            arrsetlen(input_buffer, len + 2);      
            input_buffer[len] = ch;
            input_buffer[len + 1] = '\0';

            mvwprintw_wrapper2(y, x, arrlen(input_buffer), input_buffer);
            refresh();
        }

        switch (i) {
        case STEP_CARRIER:
            if (arrlen(input_buffer) != 3) {
                i--;
                arrfree(input_buffer);
                continue;
            }
            new_flight.carrier = strdup(input_buffer);
            break;

        case STEP_FLIGHT:
            new_flight.flight = atoi(input_buffer);
            break;

        case STEP_ORIGIN:
            if (arrlen(input_buffer) != 4) {
                i--;
                arrfree(input_buffer);
                continue;
            }
            new_flight.origin = strdup(input_buffer);
            break;

        case STEP_DEST:
            if (arrlen(input_buffer) != 4) {
                i--;
                arrfree(input_buffer);
                continue;
            }
            new_flight.dest = strdup(input_buffer);
            break;

        case STEP_DISTANCE:
            new_flight.distance = atoi(input_buffer);
            break;

        case STEP_HOUR:
            new_flight.hour = atoi(input_buffer);
            break;

        case STEP_MIN:
            new_flight.min = atoi(input_buffer);
            if (new_flight.min < 0 || new_flight.min > 59) {
                i--;
                arrfree(input_buffer);
                continue;
            }
            break;

        case STEP_NAME:
            new_flight.name = strdup(input_buffer);
            break;
        }

        arrfree(input_buffer);
    }

    return new_flight;
}
