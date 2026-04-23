#define STB_DS_IMPLEMENTATION
#define CURSES_WRAPPER_IMPL
#include "headers/curses_wrapper.h"
#include "headers/stb_ds.h"
#include <curses.h>
#include <linux/limits.h>
#include <ncurses.h>
#include <stdarg.h>
#include "headers/add_flight.h"
#include "headers/edit_flight.h"
#include "headers/delete_flight.h"
#include "headers/data_editor.h"

void display_all_flights(int x, int y);



int main() {
    
  // ncurses setup
  initscr();
  noecho();
  cbreak();
  curs_set(1);

  if (has_colors() == FALSE) {
    endwin();
    return 1;
  }

  start_color();

  init_pair(1, COLOR_WHITE, COLOR_RED);


  int x, y;

  getmaxyx(stdscr, y, x);

  y = y * 0.5;

  display_all_flights(x, y);
  
  endwin();
  return 0;
}

void display_all_flights(int x, int y) {
    int count;
    Flight *flights = get_all_flights("./flight.csv", &count);
    
    if (!flights || count == 0) {
        mvwprintw_wrapper(y, x, "No flights found in database.");
        getch();
        return;
    }

    int offset = 0;
    int selected_line = 0;
    int max_display = LINES - y - 3;
    int ch;
    
    init_pair(2, COLOR_BLACK, COLOR_CYAN);
    init_pair(3, COLOR_WHITE, COLOR_BLUE);
    
    char header[] = "ID  Flight  Carrier    Origin    Dest      Dist  Time  Name";
    int center_x = centered_x_position(header, x);
    
    while (1) {
        for (int clear_row = y - 10; clear_row < LINES - 3; clear_row++) {
            move(clear_row, 0);
            clrtoeol();
        }
        
        int display_row = y - 10;
        char options[] = "A - Add new flight  |  E - Edit selected flight  |  D - Delete selected flight  |  Q - Quit";
        int options_x = centered_x_position(options, x);
        mvwprintw(stdscr, display_row - 5, options_x, "%s", options);
        
        char separator[] = "------------------------------------------------------------------------------";
        int adjusted_center_x = center_x - 10; 
        mvwprintw(stdscr, display_row - 2, adjusted_center_x, "%s", header);
        mvwprintw(stdscr, display_row - 1, adjusted_center_x, "%s", separator);
        
        for (int i = offset; i < count && display_row < y + max_display; i++) {
            Flight *f = &flights[i];
            char flight_line[256];
            snprintf(flight_line, sizeof(flight_line), 
                     "%-3d %-6d %-10s %-9s %-9s %-5d %02d:%02d %s",
                     f->id, f->flight, f->carrier, f->origin, f->dest,
                     f->distance, f->hour, f->min, f->name);
            
            if (i == selected_line) {
                attron(COLOR_PAIR(3));
                mvwprintw(stdscr, display_row, adjusted_center_x, "%s", flight_line);
                attroff(COLOR_PAIR(3));
            } else {
                mvwprintw(stdscr, display_row, adjusted_center_x, "%s", flight_line);
            }
            display_row++;
        }
        
        char nav_info[100];
        if (count > max_display) {
            snprintf(nav_info, sizeof(nav_info), 
                    "Showing %d-%d of %d flights. Use j/k to navigate, q to return.",
                    offset + 1, (offset + max_display < count) ? offset + max_display : count, count);
        } else {
            snprintf(nav_info, sizeof(nav_info), 
                    "Showing all %d flights. Use j/k to navigate, q to return.", count);
        }
        int nav_x = centered_x_position(nav_info, x);
        mvwprintw(stdscr, LINES - 2, nav_x, "%s", nav_info);
        
        refresh();
        
        ch = getch();
        if (ch == 'q') break;
        else if (ch == 'j') {
            if (selected_line < count - 1) {
                selected_line++;
                if (selected_line >= offset + max_display) {
                    offset = selected_line - max_display + 1;
                }
            }
        } else if (ch == 'k') {
            if (selected_line > 0) {
                selected_line--;
                if (selected_line < offset) {
                    offset = selected_line;
                }
            }
        } else if (ch == 'a' || ch == 'A') {
            Flight new_flight = add_flight_handler(x, y);
            if (new_flight.id != -1) {
                csv_add_flight("./flight.csv", &new_flight);
                free_flights(flights, count);
                flights = get_all_flights("./flight.csv", &count);
                selected_line = 0;
                offset = 0;
            }
        } else if (ch == 'e' || ch == 'E') {
            if (count > 0) {
                Flight edited_flight = edit_flight_handler(x, y, &flights[selected_line], "./flight.csv");
                if (edited_flight.id != -1) {
                    flights[selected_line] = edited_flight;
                    free_flights(flights, count);
                    flights = get_all_flights("./flight.csv", &count);
                    clear();
                    mvwprintw_wrapper(y, x, "Flight updated successfully!");
                    mvwprintw_wrapper(y + 1, x, "Press any key to return...");
                    getch();
                }
            }
        } else if (ch == 'd' || ch == 'D') {
            if (count > 0) {
                int result = delete_flight_handler(x, y, &flights[selected_line]);
                if (result == 1) {
                    free_flights(flights, count);
                    flights = get_all_flights("./flight.csv", &count);
                    if (selected_line >= count && count > 0) {
                        selected_line = count - 1;
                    }
                    if (selected_line < offset) {
                        offset = selected_line;
                    } else if (selected_line >= offset + (LINES - y - 3)) {
                        offset = selected_line - (LINES - y - 3) + 1;
                        if (offset < 0) offset = 0;
                    }
                }
            }
        }
    }
    
    free_flights(flights, count);
}

void input_handling(int x, int y) {
  int ch;
  while ((ch = getch()) != 'q') {
    switch (ch) {
    case 49: // view
      clear();
      refresh();
      display_all_flights(x, y);
      clear();
      break;
    case 50: // edit
      clear();
      refresh();
      mvwprintw_wrapper(y, x, "hier sollten daten stehen lol");
      refresh();
      break;
    case 51: // add
      Flight new_flight = add_flight_handler(x, y);
      csv_add_flight("./flight.csv", &new_flight);
      clear();
      break;
    case 'q':
      break;
    }

    refresh();
  }
}
