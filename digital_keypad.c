#include <xc.h>
#include "digital_keypad.h"

void init_digital_keypad(void)
{
    /* Set Keypad Port as input */
    KEYPAD_PORT_DDR = KEYPAD_PORT_DDR | INPUT_LINES;
}

unsigned char read_digital_keypad(unsigned char mode)
{
    static unsigned char once = 1;
    static unsigned char key, prev_key = 0;
    static unsigned int counter = 0;   // long press counter

    if (mode == LEVEL_DETECTION)
    {
        return KEYPAD_PORT & INPUT_LINES;
    }
    else
    {
        key = KEYPAD_PORT & INPUT_LINES;

        // Key pressed for first time
        if ((key != ALL_RELEASED) && once)
        {
            once = 0;
            prev_key = key;
            counter = 0;
        }
       else if(prev_key == key && once == 0)
{
    if(counter < 100)   
        counter++;
    else if(counter == 100)
    {
        counter++;
        return prev_key | 0x80;   // long press detected
    }
}

        // Key released
        else if ((key == ALL_RELEASED) && once == 0)
        {
            once = 1;
            if(counter < 250)    // short press
                return prev_key;
        }
    }
    return ALL_RELEASED;
}
