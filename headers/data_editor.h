#ifndef FLIGHT_CSV_H
#define FLIGHT_CSV_H
#include "data_structs.h"


typedef enum {
    EDIT_CARRIER,
    EDIT_ORIGIN,
    EDIT_DEST,
    EDIT_DISTANCE,
    EDIT_HOUR,
    EDIT_MIN,
    EDIT_NAME
} EditField;
int csv_add_flight(const char *csv_path, Flight *f);

int csv_delete_by_flight(const char *csv_path, int flight_no);

int csv_edit_flight(const char *csv_path,
                    int flight_no,
                    EditField field,
                    const char *new_value);

Flight* get_all_flights(const char *csv_path, int *count);

void free_flights(Flight *flights, int count);

int csv_update_flight(const char *csv_path, Flight *updated_flight);

#endif 
