#include <xc.h>
#include "carblackbox.h"

extern unsigned char time_out;
extern unsigned char control_flag;


unsigned char sec = 60;

#define TIMER2_OVERFLOWS_PER_SECOND 1245

void __interrupt() isr(void) {
    static unsigned int count = 0;

    if(TMR2IF) {
        TMR2IF = 0;

        if(++count >= TIMER2_OVERFLOWS_PER_SECOND) {
            count = 0;
            if(time_out > 0)
                time_out--;
               // Block time countdown
           // if(block_time > 0) block_time--;
        }
    }
}
