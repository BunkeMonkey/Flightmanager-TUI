#include <curses.h>
#include <linux/limits.h>
#include <ncurses.h>
#include <stdarg.h>
#include <string.h>

int centered_x_position(const char text[], int x);
void mvwprintw_wrapper(int, int, const char *);
void print_lines_alligned(int, int, char *, ...);
void input_handling(int, int);
void mvwprintw_wrapper2(int y, int x, int len, char *text);
// #define CURSES_WRAPPER_IMPL
#ifdef CURSES_WRAPPER_IMPL

int centered_x_position(const char text[], int x) {

  return (x - strnlen(text, 1000)) / 2;
}

void mvwprintw_wrapper(int y, int x, const char *text) {

  x = centered_x_position(text, x);
  mvwprintw(stdscr, y, x, "%s", text);
}
void mvwprintw_wrapper2(int y, int x, int len, char *text) {

  x = (x - len) / 2;
  mvwprintw(stdscr, y, x, "%.*s", len, text);
}
/*
 * Lines should be put into the function in the order they appear in
 *
 */
int centered_x_from_multiple(int x, char *first, va_list *texts) {
  int smallest_x = centered_x_position(first, x);

  va_list copy;
  va_copy(copy, *texts);

  char *curr_text;

  while ((curr_text = va_arg(copy, char *)) != NULL) {
    int curr_text_centered_x = centered_x_position(curr_text, x);
    if (curr_text_centered_x < smallest_x) {
      smallest_x = curr_text_centered_x;
    }
  }
  va_end(copy);
  return smallest_x;
}

void print_lines_alligned(int y, int x, char *text, ...) {

  va_list list;
  va_start(list, text);

  int x_position = centered_x_from_multiple(x, text, &list);
  char *curr_text;
  // curr_text = va_arg(list, char *);
  y++;
  mvwprintw(stdscr, y, x_position, "%s", text);

  while ((curr_text = va_arg(list, char *)) != NULL) {
    y++;
    mvwprintw(stdscr, y, x_position, "%s", curr_text);
  }

  va_end(list);
}
#endif
