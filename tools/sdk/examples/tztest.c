/* tztest: time() and localtime() on the CMM2 (services 26: the clock in UTC) */
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <sys/stat.h>
#include "cmm2.h"
int main(int argc, char **argv) {
    time_t t = time(NULL);
    struct tm g = *gmtime(&t), l = *localtime(&t);
    int d[6];
    char tz[48] = "";
    struct stat st;
    cmm2->datetime(d);
    printf("services %d\n", (int)cmm2->version);
    printf("gmtime    %04d-%02d-%02d %02d:%02d:%02d\n", g.tm_year + 1900, g.tm_mon + 1, g.tm_mday, g.tm_hour, g.tm_min, g.tm_sec);
    printf("localtime %04d-%02d-%02d %02d:%02d:%02d dst %d\n", l.tm_year + 1900, l.tm_mon + 1, l.tm_mday, l.tm_hour, l.tm_min, l.tm_sec, l.tm_isdst);
    printf("datetime  %04d-%02d-%02d %02d:%02d:%02d\n", d[0], d[1], d[2], d[3], d[4], d[5]);
    if(cmm2->version >= 26) printf("zone %d s, TZ %s, getenv %s\n", cmm2->clock_zone(tz, sizeof(tz)), tz, getenv("TZ") ? getenv("TZ") : "(none)");
    if(argc > 1 && stat(argv[1], &st) == 0) {
        l = *localtime(&st.st_mtime);
        printf("%s %04d-%02d-%02d %02d:%02d:%02d\n", argv[1], l.tm_year + 1900, l.tm_mon + 1, l.tm_mday, l.tm_hour, l.tm_min, l.tm_sec);
    }
    return 0;
}
