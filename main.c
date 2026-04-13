#include <xc.h>
#include "adc.h"
#include "clcd.h"
#include "digital_keypad.h"
#include "ds1307.h"
#include "i2c.h"
#include "timers.h"
#include "uart.h"
#include "carblackbox.h"
#include <string.h>
#include "external_eeprom.h"

#pragma config WDTE = OFF
#define _XTAL_FREQ 20000000

unsigned char control_flag = DASH_BOARD;
unsigned char reset_flag = RESET_NOTHING;
unsigned char speed;
unsigned char key;
unsigned char time_out;
unsigned char menu_pos;
unsigned char view_logs_state = 0;  // Add this flag

char *gear[] = {"GN", "GR", "G1", "G2", "G3", "G4"};
char event[3] = "ON";

void init_config(void) {
    init_adc();
    init_clcd();
    init_digital_keypad();
    init_i2c(100000);
    init_ds1307();
    init_timer2();

    GIE = 1;
    PEIE = 1;
}

void main(void) {
    unsigned char gr = 0;
    init_config();
    
    clcd_print("TIME      EV  SP", LINE1(0));
    log_car_event(speed, event);

    while (1) {
        speed = (unsigned char) (read_adc(CHANNEL0) / 10);
        if (speed > 99) speed = 99;

        key = read_digital_keypad(STATE);
        delay_ms(5);
        static char prev_event[4] = ""; // to track last event

        // Handle events regardless of current mode (DASHBOARD or VIEW_LOGS)
        if (control_flag == DASH_BOARD || view_logs_state) {
            if (key == SW1) {
                strcpy(event, "C ");
            }// Crash
            else if (key == SW2) {
                if (gr < 5) gr++;
                strcpy(event, gear[gr]);
            } else if (key == SW3) {
                if (gr > 0) gr--;
                strcpy(event, gear[gr]);
            }

            // Log only if event changed
            if (strcmp(event, prev_event) != 0) {
                log_car_event(speed, event);
                strcpy(prev_event, event);
            }
        }

        if (control_flag == DASH_BOARD) {
            if (key == SW4 || key == SW5) {
                control_flag = LOGIN_SCREEN;
                reset_flag = RESET_PASSWORD;
                clear_screen();
                clcd_print("ENTER PASSWORD", LINE1(0));
                clcd_write(DISP_ON_AND_CURSOR_BLINK, INST_MODE);
                time_out = 5;
            }

            display_dashboard(speed, event);
        }
        else if (control_flag == LOGIN_SCREEN) {
            unsigned char ret = login_screen(key, reset_flag);
            reset_flag = RESET_NOTHING;

            if (ret == LOGIN_SUCCESS) {
                control_flag = MENU_SCREEN;
                reset_flag = RESET_MENU;
                clear_screen();
                clcd_write(0x0C, INST_MODE);
            } else if (ret == RETURN_BACK) {
                control_flag = DASH_BOARD;
                clear_screen();
                clcd_write(0x0C, INST_MODE);
            }
        }
        else if(control_flag == MENU_SCREEN)
        {
            if (!view_logs_state) {
                // Pass the full key, which includes the long-press flag (0x80)
                menu_pos = menu_screen(key, reset_flag);
                reset_flag = RESET_NOTHING;
                
                // menu_screen returns 0xFF for navigation/no selection
                // and returns 0-4 for a long press selection.
                if(menu_pos != 0xFF)
                {
                    switch(menu_pos)
                    {
                        case 0: 
                            view_logs_state = 1;  // Enter view logs mode
                            reset_flag = RESET_MENU; 
                            break;
                        case 1: clear_logs(); reset_flag = RESET_MENU; break;
                        case 2: download_logs(); reset_flag = RESET_MENU; break;
                        case 3: set_time(); reset_flag = RESET_MENU; break;
                        case 4: change_pwd(); reset_flag = RESET_MENU; break;
                    }
                }
                
            } else {
                // We're in view logs mode - call view_logs with key parameter
                unsigned char view_ret = view_logs(key);
                
                if (view_ret == RETURN_TO_MENU) {
                    view_logs_state = 0;
                    control_flag = MENU_SCREEN;
                    reset_flag = RESET_MENU;
                } else if (view_ret == RETURN_TO_DASHBOARD) {
                    view_logs_state = 0;
                    control_flag = DASH_BOARD;
                    clear_screen();
                }
                // If STAY_IN_VIEW_LOGS, we stay in view logs mode (no action needed)
            }
        }
    }
}