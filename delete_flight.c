#include "headers/stb_ds.h"
#include "headers/data_structs.h"
#include "headers/curses_wrapper.h"
#include "headers/data_editor.h"
#include <ncurses.h>
#include <string.h>

int delete_flight_handler(int x, int y, Flight *flight) {
    int ch;
    
    curs_set(0); 
    
    int window_height = 14;
    int window_width = 65;
    int win_y = (LINES - window_height) / 2;
    int win_x = (COLS - window_width) / 2;
    
    WINDOW *confirm_win = newwin(window_height, window_width, win_y, win_x);
    box(confirm_win, 0, 0);
    keypad(confirm_win, TRUE);
    
    wattron(confirm_win, A_BOLD | A_REVERSE);
    mvwprintw(confirm_win, 1, (window_width - strlen("DELETE FLIGHT CONFIRMATION")) / 2, 
             "DELETE FLIGHT CONFIRMATION");
    wattroff(confirm_win, A_BOLD | A_REVERSE);
    
    mvwprintw(confirm_win, 3, 2, "Flight Details:");
    mvwprintw(confirm_win, 4, 4, "ID: %d", flight->id);
    mvwprintw(confirm_win, 5, 4, "Flight: %s %d", flight->carrier, flight->flight);
    mvwprintw(confirm_win, 6, 4, "Route: %s -> %s", flight->origin, flight->dest);
    mvwprintw(confirm_win, 7, 4, "Distance: %d km", flight->distance);
    mvwprintw(confirm_win, 8, 4, "Time: %02d:%02d", flight->hour, flight->min);
    mvwprintw(confirm_win, 9, 4, "Name: %s", flight->name);
    
    wattron(confirm_win, A_BOLD);
    mvwprintw(confirm_win, 10, 2, "Are you sure you want to delete this flight?");
    wattroff(confirm_win, A_BOLD);
    
    mvwprintw(confirm_win, 11, 2, "[Y] Yes, delete  [N] No, cancel");
    
    wrefresh(confirm_win);
    
    while (1) {
        ch = wgetch(confirm_win);
        
        if (ch == 'y' || ch == 'Y') {
            int result = csv_delete_by_flight("./flight.csv", flight->flight);
            
            wclear(confirm_win);
            box(confirm_win, 0, 0);
            
            if (result == 0) {
                wattron(confirm_win, A_BOLD);
                mvwprintw(confirm_win, window_height/2 - 1, (window_width - strlen("Flight deleted successfully!")) / 2, 
                         "Flight deleted successfully!");
                wattroff(confirm_win, A_BOLD);
            } else {
                wattron(confirm_win, A_BOLD);
                mvwprintw(confirm_win, window_height/2 - 1, (window_width - strlen("Error: Failed to delete flight")) / 2, 
                         "Error: Failed to delete flight");
                wattroff(confirm_win, A_BOLD);
            }
            
            mvwprintw(confirm_win, window_height/2 + 1, (window_width - strlen("Press any key to continue...")) / 2, 
                     "Press any key to continue...");
            
            wrefresh(confirm_win);
            getch();
            delwin(confirm_win);
            curs_set(1); 
            touchwin(stdscr); 
            wrefresh(stdscr);
            return (result == 0) ? 1 : 0; 
            
        } else if (ch == 'n' || ch == 'N') {
            delwin(confirm_win);
            curs_set(1); 
            touchwin(stdscr); 
            wrefresh(stdscr); 
            return -1; 
        }
    }
}
