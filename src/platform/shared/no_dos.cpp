/** @file no_dos.cpp
 *  @brief What only a PC under DOS needs: memory that stays in place for interrupts, and DOS's critical errors. */
#include "lowlevel.h"

extern "C" {

int lock_code_region(void *, int) { return 0; }
int lock_data_region(void *, int) { return 0; }
int unlock_code_region(void *, int) { return 0; }
int unlock_data_region(void *, int) { return 0; }
void critical_error_install(void) {}
void critical_error_remove(void) {}

}
