
#include "tusb.h"

void serial_write(const char *msg) {
    tud_cdc_write_str(msg);
    tud_cdc_write_flush();
}