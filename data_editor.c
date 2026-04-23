#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "headers/data_editor.h"

#define LINE_MAX_LEN 2048


static int next_id_from_csv(const char *path) {
    FILE *fp = fopen(path, "r");
    if (!fp) {
        return 1;
    }

    char line[2048];
    int max_id = 0;

    while (fgets(line, sizeof(line), fp)) {
        int id;
        if (sscanf(line, "%d,", &id) == 1) {
            if (id > max_id)
                max_id = id;
        }
    }

    fclose(fp);
    return max_id + 1;
}

int csv_add_flight(const char *csv_path, Flight *f) {
    if (!f) return 1;

    f->id = next_id_from_csv(csv_path);

    FILE *fp = fopen(csv_path, "a");
    if (!fp) {
        perror("fopen");
        return 1;
    }

    fprintf(fp, "%d,%s,%d,%s,%s,%d,%d,%d,%s\n",
            f->id,
            f->carrier,
            f->flight,
            f->origin,
            f->dest,
            f->distance,
            f->hour,
            f->min,
            f->name);

    fclose(fp);
    return 0;
}

int csv_delete_by_flight(const char *csv_path, int flight_no) {
    FILE *in = fopen(csv_path, "r");
    if (!in) {
        perror("fopen");
        return 1;
    }

    char tmp_path[512];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", csv_path);

    FILE *out = fopen(tmp_path, "w");
    if (!out) {
        perror("fopen");
        fclose(in);
        return 1;
    }

    char line[LINE_MAX_LEN];
    int deleted = 0;

    while (fgets(line, sizeof(line), in)) {
        // Keep empty lines 
        if (line[0] == '\n' || line[0] == '\0') {
            fputs(line, out);
            continue;
        }

        char copy[LINE_MAX_LEN];
        strncpy(copy, line, sizeof(copy) - 1);
        copy[sizeof(copy) - 1] = '\0';

        // CSV format: id,carrier,flight,origin,dest,distance,hour,min,name
        char *save = NULL;
        char *tok = strtok_r(copy, ",", &save); // id
        if (!tok) { fputs(line, out); continue; }

        tok = strtok_r(NULL, ",", &save); // carrier
        if (!tok) { fputs(line, out); continue; }

        tok = strtok_r(NULL, ",", &save); // flight number
        if (!tok) { fputs(line, out); continue; }

        int flight = atoi(tok);

        if (flight == flight_no) {
            deleted++;
            continue;
        }

        fputs(line, out);
    }

    fclose(in);
    if (fclose(out) != 0) {
        perror("fclose");
        remove(tmp_path);
        return 1;
    }

    remove(csv_path);
    if (rename(tmp_path, csv_path) != 0) {
        perror("rename");
        remove(tmp_path);
        return 1;
    }

    printf("Deleted %d record(s) with flight number=%d\n", deleted, flight_no);
    return 0;
}
Flight* get_all_flights(const char *csv_path, int *count) {
    FILE *fp = fopen(csv_path, "r");
    if (!fp) {
        *count = 0;
        return NULL;
    }

    char line[LINE_MAX_LEN];
    int line_count = 0;
    while (fgets(line, sizeof(line), fp)) {
        if (line[0] != '\n' && line[0] != '\0') {
            line_count++;
        }
    }
    
    if (line_count == 0) {
        fclose(fp);
        *count = 0;
        return NULL;
    }

    Flight *flights = malloc(line_count * sizeof(Flight));
    if (!flights) {
        fclose(fp);
        *count = 0;
        return NULL;
    }

    rewind(fp);
    int index = 0;
    
    while (fgets(line, sizeof(line), fp) && index < line_count) {
        if (line[0] == '\n' || line[0] == '\0') {
            continue;
        }

        char copy[LINE_MAX_LEN];
        strncpy(copy, line, sizeof(copy) - 1);
        copy[sizeof(copy) - 1] = '\0';

        char *save = NULL;
        char *tok = strtok_r(copy, ",", &save);
        
        if (!tok) continue;
        
        flights[index].id = atoi(tok);
        
        tok = strtok_r(NULL, ",", &save);
        flights[index].carrier = tok ? strdup(tok) : strdup("");
        
        tok = strtok_r(NULL, ",", &save);
        flights[index].flight = tok ? atoi(tok) : 0;
        
        tok = strtok_r(NULL, ",", &save);
        flights[index].origin = tok ? strdup(tok) : strdup("");
        
        tok = strtok_r(NULL, ",", &save);
        flights[index].dest = tok ? strdup(tok) : strdup("");
        
        tok = strtok_r(NULL, ",", &save);
        flights[index].distance = tok ? atoi(tok) : 0;
        
        tok = strtok_r(NULL, ",", &save);
        flights[index].hour = tok ? atoi(tok) : 0;
        
        tok = strtok_r(NULL, ",", &save);
        flights[index].min = tok ? atoi(tok) : 0;
        
        tok = strtok_r(NULL, "\n", &save);
        flights[index].name = tok ? strdup(tok) : strdup("");
        
        index++;
    }

    fclose(fp);
    *count = index;
    return flights;
}

void free_flights(Flight *flights, int count) {
    if (!flights) return;
    
    for (int i = 0; i < count; i++) {
        free(flights[i].carrier);
        free(flights[i].origin);
        free(flights[i].dest);
        free(flights[i].name);
    }
    free(flights);
}

int csv_update_flight(const char *csv_path, Flight *updated_flight) {
    if (!updated_flight) return 1;

    FILE *in = fopen(csv_path, "r");
    if (!in) {
        perror("fopen");
        return 1;
    }

    char tmp_path[512];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", csv_path);

    FILE *out = fopen(tmp_path, "w");
    if (!out) {
        perror("fopen");
        fclose(in);
        return 1;
    }

    char line[LINE_MAX_LEN];
    int updated = 0;

    while (fgets(line, sizeof(line), in)) {
        if (line[0] == '\n' || line[0] == '\0') {
            fputs(line, out);
            continue;
        }

        char copy[LINE_MAX_LEN];
        strncpy(copy, line, sizeof(copy) - 1);
        copy[sizeof(copy) - 1] = '\0';

        char *save = NULL;
        char *id_str = strtok_r(copy, ",", &save);
        
        if (!id_str) {
            fputs(line, out);
            continue;
        }

        int current_id = atoi(id_str);

        if (current_id == updated_flight->id) {
            fprintf(out, "%d,%s,%d,%s,%s,%d,%d,%d,%s\n",
                    updated_flight->id,
                    updated_flight->carrier,
                    updated_flight->flight,
                    updated_flight->origin,
                    updated_flight->dest,
                    updated_flight->distance,
                    updated_flight->hour,
                    updated_flight->min,
                    updated_flight->name);
            updated = 1;
        } else {
            fputs(line, out);
        }
    }

    fclose(in);
    fclose(out);

    remove(csv_path);
    if (rename(tmp_path, csv_path) != 0) {
        perror("rename");
        remove(tmp_path);
        return 1;
    }

    return updated ? 0 : 1;
}


