#include <stdio.h>
#include "sysmon.h"

void print_bar(const char *label, double pct, int width) {
    if (pct < 0.0)  pct = 0.0;
    if (pct > 100.0) pct = 100.0;

    int filled = (int)(pct / 100.0 * width);

    /* Color: green < 60%, yellow < 85%, red >= 85% */
    const char *color;
    if (pct < 60.0){
        color = "\033[32m";  /* green  */
    }
    else if (pct < 85.0){
        color = "\033[33m";  /* yellow */
    }
    else{
        color = "\033[31m";  /* red    */
    }
    printf("   %-10s [%s", label, color);
    for (int i = 0; i < width; i++){
        printf("%s", i < filled ? "█" : "░");
    }
    printf("\033[0m] %5.1f%%\n", pct);
}
