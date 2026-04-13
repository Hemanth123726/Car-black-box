#include "carblackbox.h"
#include "ds1307.h"
#include "clcd.h"
#include <string.h>
#include "external_eeprom.h"
#include "digital_keypad.h"
#include "uart.h"

#define _XTAL_FREQ 20000000
#define MAX_LOGS 10

extern unsigned char time_out;
char clock_reg[3];
char time[9];
char log[13];
unsigned char pos = 0;
char *menu[] = {"view log", "clear log", "download log", "set time", "change pwd"};

// Software delay
void delay_ms(unsigned int ms){
    unsigned int i,j;
    for(i=0;i<ms;i++)
        for(j=0;j<1000;j++);
}

void get_time(void)
{
    clock_reg[0] = read_ds1307(HOUR_ADDR); 
    clock_reg[1] = read_ds1307(MIN_ADDR);  
    clock_reg[2] = read_ds1307(SEC_ADDR);  
    
    // Hours (BCD to ASCII conversion)
    time[0] = ((clock_reg[0] >> 4) & 0x03) + '0';
    time[1] = (clock_reg[0] & 0x0F) + '0';
    time[2] = ':';   // colon for display

    // Minutes (BCD to ASCII conversion)
    time[3] = ((clock_reg[1] >> 4) & 0x07) + '0';
    time[4] = (clock_reg[1] & 0x0F) + '0';
    time[5] = ':';   // colon for display

    // Seconds (BCD to ASCII conversion)
    time[6] = ((clock_reg[2] >> 4) & 0x07) + '0';
    time[7] = (clock_reg[2] & 0x0F) + '0';
    time[8] = '\0';  // Null terminator
}

// Display dashboard
void display_dashboard(unsigned char speed, char event[])
{
    clcd_print("TIME      EV  SP", LINE1(0));
    get_time();  
    clcd_print(time, LINE2(0));
    clcd_print(event, LINE2(10));
    clcd_putch(speed/10 + '0', LINE2(14));
    clcd_putch(speed%10 + '0', LINE2(15));
}
unsigned char view_logs(unsigned char key)  // Accept key as parameter
{
    static unsigned char log_index = 0;
    static unsigned char init_flag = 1;
    unsigned char j;
    char buf[12];
    char disp[17];
    
    // Initialize on first call
    if (init_flag) {
        clear_screen();
        clcd_print("#  TIME    E  SP", LINE1(0));
        init_flag = 0;
    }

    // Read log from EEPROM
    for (j = 0; j < 11; j++) {
        buf[j] = read_external_eeprom(log_index * 11 + j);
    }
    buf[11] = '\0';

    // Check if log is valid
    if (buf[0] != 0xFF && buf[0] != ' ' && buf[0] >= '0' && buf[0] <= '9') {
        // Format display
        disp[0]  = (log_index + 1) + '0';
        disp[1]  = ' ';
        disp[2]  = buf[0];
        disp[3]  = buf[1];
        disp[4]  = ':';
        disp[5]  = buf[2];
        disp[6]  = buf[3];
        disp[7]  = ':';
        disp[8]  = buf[4];
        disp[9]  = buf[5];
        disp[10] = ' ';
        disp[11] = buf[6];
        disp[12] = buf[7];
        disp[13] = ' ';
        disp[14] = buf[9];
        disp[15] = buf[10];
        disp[16] = '\0';

        clcd_print(disp, LINE2(0));
    } else {
        clcd_print("NO LOG DATA", LINE2(0));
    }

    // Handle navigation
    if (key == SW4)  // Next log
    {
        if (log_index < MAX_LOGS - 1 && log_index < pos - 1)
            log_index++;
        else
            log_index = 0;
        clear_screen();
        clcd_print("#  TIME    E  SP", LINE1(0));
    }
    else if (key == SW5) // Previous log
    {
        if (log_index > 0)
            log_index--;
        else
            log_index = (pos > 0) ? pos - 1 : 0;
        clear_screen();
        clcd_print("#  TIME    E  SP", LINE1(0));
    }
    else if (key == SW3) // Exit to menu (short press)
    {
        clear_screen();
        init_flag = 1; // Reset for next time
        return RETURN_TO_MENU;
    }
    else if (key == (SW5 | 0x80)) // Long press SW5 - Exit to dashboard
    {
        clear_screen();
        init_flag = 1; // Reset for next time
        return RETURN_TO_DASHBOARD;
    }
    
    return STAY_IN_VIEW_LOGS;
}
void clear_logs(void) {
    unsigned char i, j;
    
    // Clear all log data from EEPROM (write 0xFF or spaces to all log positions)
    for (i = 0; i < MAX_LOGS; i++) {
        for (j = 0; j < 11; j++) {
            write_external_eeprom(i * 11 + j, 0xFF); 
        }
    }
    
    pos = 0;   // reset index
    
    clear_screen();
    clcd_print("Logs Cleared", LINE1(0));
    delay_ms(2000);
}
void download_logs(void) {
    unsigned char i, j;
    char buf[12];
    unsigned char valid_logs = 0;
    
    clear_screen();
    
    // Initialize UART
    init_uart(9600);
    
    // Count valid logs
    for (i = 0; i < MAX_LOGS; i++) {
        buf[0] = read_external_eeprom(i * 11);
        if (buf[0] != 0xFF && buf[0] != ' ' && buf[0] >= '0' && buf[0] <= '9') {
            valid_logs++;
        }
    }
    
    if (valid_logs == 0) {
        clcd_print("NO LOGS FOUND", LINE1(0));
        clcd_print("IN EEPROM", LINE2(0));
        delay_ms(2000);
        return;
    }
    
    clcd_print("UART TRANSMISSION", LINE1(0));
    clcd_print("IN PROGRESS...", LINE2(0));
    
    // Send detailed header to Tera Term
    puts("\r\n");
    puts("========================================\r\n");
    puts("         CAR BLACK BOX DATA LOG        \r\n");
    puts("========================================\r\n");
    puts("No. |   Time   | Event | Speed | Status\r\n");
    puts("----+----------+-------+-------+--------\r\n");
    
    unsigned char log_count = 0;
    for (i = 0; i < MAX_LOGS; i++) {
        // Read log from EEPROM
        for (j = 0; j < 11; j++) {
            buf[j] = read_external_eeprom(i * 11 + j);
        }
        
        // Check if log is valid
        if (buf[0] == 0xFF || buf[0] == ' ' || buf[0] < '0' || buf[0] > '9') {
            continue;
        }
        
        log_count++;
        
        // Send log number
        if (log_count < 10) puts(" ");
        putchar(log_count + '0');
        puts("  | ");
        
        // Send time (HH:MM:SS)
        putchar(buf[0]); putchar(buf[1]); putchar(':');
        putchar(buf[2]); putchar(buf[3]); putchar(':');
        putchar(buf[4]); putchar(buf[5]);
        puts(" |  ");
        
        // Send event
        putchar(buf[6]); putchar(buf[7]); putchar(buf[8]);
        puts("  |   ");
        
        // Send speed
        putchar(buf[9]); putchar(buf[10]);
        puts("   | ");
        
        // Determine event status
        if (buf[6] == 'C' && buf[7] == ' ') {
            puts("CRASH   ");
        } else if (buf[6] == 'C' && buf[7] == 'L') {
            puts("CLEARED ");
        } else if (buf[6] == 'G') {
            puts("GEAR    ");
        } else if (buf[6] == 'O' && buf[7] == 'N') {
            puts("POWER ON");
        } else {
            puts("EVENT   ");
        }
        
        puts("\r\n");
        
        // Update LCD progress
        clear_screen();
        clcd_print("SENDING:", LINE1(0));
        clcd_putch(log_count + '0', LINE1(9));
        clcd_print("/", LINE1(10));
        clcd_putch(valid_logs + '0', LINE1(11));
        clcd_print("LOGS", LINE1(13));
        
        delay_ms(50); // Shorter delay for faster transmission
    }
    
    // Send summary
    puts("----+----------+-------+-------+--------\r\n");
    puts("Total logs transmitted: ");
    if (valid_logs < 10) putchar(' ');
    putchar(valid_logs + '0');
    puts("\r\n");
    puts("========================================\r\n");
    puts("           END OF TRANSMISSION         \r\n");
    puts("========================================\r\n\r\n");
    
    clear_screen();
    clcd_print("UART TRANSMISSION", LINE1(0));
    clcd_print("COMPLETED!", LINE2(0));
    delay_ms(2000);
}

void set_time(void)
{
    unsigned char hour, min, sec;
    unsigned char field = 0;
    unsigned char key;
    unsigned char blink = 0;
    unsigned int blink_count = 0;
    unsigned char update_display = 1;

    // Read RTC and convert BCD to int
    hour = ((read_ds1307(HOUR_ADDR) >> 4) * 10) + (read_ds1307(HOUR_ADDR) & 0x0F);
    min  = ((read_ds1307(MIN_ADDR) >> 4) * 10) + (read_ds1307(MIN_ADDR) & 0x0F);
    sec  = ((read_ds1307(SEC_ADDR) >> 4) * 10) + (read_ds1307(SEC_ADDR) & 0x0F);

    while (1)
    {
        key = read_digital_keypad(STATE);
        
        // Check for long press IMMEDIATELY (highest priority)
        if (key == (SW4 | 0x80)) // Long press SW4 - Save time
        {
            // Save time to RTC immediately
            write_ds1307(HOUR_ADDR, ((hour / 10) << 4) | (hour % 10));
            write_ds1307(MIN_ADDR,  ((min / 10) << 4) | (min % 10));
            write_ds1307(SEC_ADDR,  ((sec / 10) << 4) | (sec % 10));

            clear_screen();
            clcd_print("Time Changed", LINE1(0));
            clcd_print("Successfully", LINE2(0));
            delay_ms(1000);
            return;
        }
        
        // Process other keys
        if (key == SW4) // Increment field
        {
            switch(field)
            {
                case 0: hour = (hour + 1) % 24; break;
                case 1: min  = (min + 1) % 60; break;
                case 2: sec  = (sec + 1) % 60; break;
            }
            update_display = 1;
            blink = 0;
            blink_count = 0;
        }
        else if (key == SW5) // Next field
        {
            field = (field + 1) % 3;
            update_display = 1;
            blink = 0;
            blink_count = 0;
        }
        else if (key == (SW3 | 0x80)) // Cancel
        {
            clear_screen();
            clcd_print("Cancelled", LINE1(0));
            delay_ms(1000);
            return;
        }

        // Update display only when needed
        if (update_display || blink_count % 30 == 0) 
        {
            // Create time display string
            char disp[9];
            disp[0] = (hour / 10) + '0';
            disp[1] = (hour % 10) + '0';
            disp[2] = ':';
            disp[3] = (min / 10) + '0';
            disp[4] = (min % 10) + '0';
            disp[5] = ':';
            disp[6] = (sec / 10) + '0';
            disp[7] = (sec % 10) + '0';
            disp[8] = '\0';

            clear_screen();
            clcd_print("SET TIME:", LINE1(0));
            
            // Apply blinking only to the selected field
            if (blink) {
                char blink_disp[9];
                strcpy(blink_disp, disp);
                
                switch(field) {
                    case 0: blink_disp[0] = blink_disp[1] = ' '; break;
                    case 1: blink_disp[3] = blink_disp[4] = ' '; break;
                    case 2: blink_disp[6] = blink_disp[7] = ' '; break;
                }
                clcd_print(blink_disp, LINE2(0));
            } else {
                clcd_print(disp, LINE2(0));
            }
            
            update_display = 0;
        }

        // Blink timing
        blink_count++;
        if (blink_count >= 30) { // ~300ms blink rate
            blink = !blink;
            blink_count = 0;
            update_display = 1;
        }

        delay_ms(10); // Very short delay for responsiveness
    }
}

// Read saved password from EEPROM (starting from address 200)
void read_saved_password(char *pwd_buffer)
{
    for(unsigned char i = 0; i < 4; i++) {
        pwd_buffer[i] = read_external_eeprom(200 + i);
    }
}

// Write new password to EEPROM (starting from address 200)
void write_new_password(const char *pwd)
{
    for(unsigned char i = 0; i < 4; i++) {
        write_external_eeprom(200 + i, pwd[i]);
    }
}

void change_pwd(void) 
{
    char new_pwd[4], confirm_pwd[4];
    unsigned char i = 0, stage = 0; // stage: 0=new, 1=confirm
    unsigned char key;
    
    clear_screen();
    clcd_print("Enter New Pwd", LINE1(0));
    clcd_write(LINE2(5), INST_MODE);
    clcd_write(DISP_ON_AND_CURSOR_BLINK, INST_MODE);
    
    for(int k = 0; k < 4; k++) {
        new_pwd[k] = '\0';
        confirm_pwd[k] = '\0';
    }
    
    while(1)
    {
        key = read_digital_keypad(STATE);
        
        if(stage == 0) // Enter new password
        {
            if(key == SW4 && i < 4) {
                new_pwd[i] = '0';
                clcd_putch('*', LINE2(5 + i));
                i++;
            }
            else if(key == SW5 && i < 4) {
                new_pwd[i] = '1';
                clcd_putch('*', LINE2(5 + i));
                i++;
            }
            
            if(i == 4) {
                stage = 1; // Move to confirm password
                i = 0;
                clear_screen();
                clcd_print("Confirm New Pwd", LINE1(0));
                clcd_write(LINE2(5), INST_MODE);
            }
        }
        else if(stage == 1) // Confirm new password
        {
            if(key == SW4 && i < 4) {
                confirm_pwd[i] = '0';
                clcd_putch('*', LINE2(5 + i));
                i++;
            }
            else if(key == SW5 && i < 4) {
                confirm_pwd[i] = '1';
                clcd_putch('*', LINE2(5 + i));
                i++;
            }
            
            if(i == 4) {
                // Check if new passwords match
                if(strncmp(new_pwd, confirm_pwd, 4) == 0) {
                    // Save new password to EEPROM
                    write_new_password(new_pwd);
                    
                    clear_screen();
                    clcd_print("Password Changed", LINE1(0));
                    clcd_print("Successfully!", LINE2(0));
                    
                    // FIX: Turn off cursor blinking before returning
                    clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
                    
                    delay_ms(2000);
                    return;
                } else {
                    clear_screen();
                    clcd_print("Passwords Don't", LINE1(0));
                    clcd_print("Match! Try Again", LINE2(0));
                    delay_ms(2000);
                    
                    // Restart the process
                    stage = 0;
                    i = 0;
                    for(int k = 0; k < 4; k++) {
                        new_pwd[k] = '\0';
                        confirm_pwd[k] = '\0';
                    }
                    clear_screen();
                    clcd_print("Enter New Pwd", LINE1(0));
                    clcd_write(LINE2(5), INST_MODE);
                }
            }
        }
        
        // Cancel operation on SW3 long press
        if(key == (SW3 | 0x80)) {
            clear_screen();
            clcd_print("Cancelled", LINE1(0));
            
            // FIX: Turn off cursor blinking before returning
            clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
            
            delay_ms(1000);
            return;
        }
        
        delay_ms(100);
    }
}
void log_car_event(unsigned char speed, char event[])
{
    unsigned char add;
    get_time();  // fills time[] with "HH:MM:SS\0"

    if(pos >= MAX_LOGS) 
        pos = 0;   // overwrite oldest log when limit reached

    add = pos * 11;  // each record = 11 bytes

    // Copy HHMMSS (skip colons) - ensure we're storing ASCII characters
    log[0] = time[0];  // H tens
    log[1] = time[1];  // H ones  
    log[2] = time[3];  // M tens
    log[3] = time[4];  // M ones
    log[4] = time[6];  // S tens
    log[5] = time[7];  // S ones

    // Copy event (3 chars) - ensure event is exactly 3 characters
    log[6] = (event[0] != '\0') ? event[0] : ' ';
    log[7] = (event[1] != '\0') ? event[1] : ' ';
    log[8] = (event[2] != '\0') ? event[2] : ' ';

    // Copy speed (2 chars) - ensure we store ASCII digits
    log[9]  = (speed / 10) + '0';  // Speed tens as ASCII
    log[10] = (speed % 10) + '0';  // Speed ones as ASCII

    // Write full log (11 bytes) into EEPROM
    ext_eeprom_str_write(add, log);

    pos++; 
}

// EEPROM string write
void ext_eeprom_str_write(unsigned char addr , const char *str){
    while(*str != '\0'){
        write_external_eeprom(addr, *str);
        addr++;
        str++;
    }
}

// Clear CLCD
void clear_screen(void)
{
    clcd_write(CLEAR_DISP_SCREEN, INST_MODE);
}

// Login screen
unsigned char login_screen(unsigned char key, unsigned char reset_flag)
{
    static char user_pwd[4], saved_pwd[4];
    static unsigned char attempt = 3, i = 0;
    unsigned int sec;

    if(reset_flag == RESET_PASSWORD){
        i = 0;
        for(int k=0;k<4;k++) user_pwd[k] = '\0';

        // Read password from EEPROM instead of hard coding
        read_saved_password(saved_pwd);
        
        // Initialize default password if EEPROM is empty
        if(saved_pwd[0] == 0xFF) {
            saved_pwd[0] = '1'; saved_pwd[1] = '1'; 
            saved_pwd[2] = '1'; saved_pwd[3] = '1';
            write_new_password(saved_pwd);
        }
        
        attempt = 3;

        clear_screen();
        clcd_print("ENTER PASSWORD", LINE1(0));
        clcd_write(LINE2(5), INST_MODE);
        clcd_write(DISP_ON_AND_CURSOR_BLINK, INST_MODE);
    }

    // Key input
    if(key == SW4 && i < 4){
        user_pwd[i]='0';
        clcd_putch('*', LINE2(5+i));
        clcd_write(LINE2(6+i), INST_MODE);
        i++; time_out=5;
    }
    else if(key == SW5 && i < 4){
        user_pwd[i]='1';
        clcd_putch('*', LINE2(5+i));
        clcd_write(LINE2(6+i), INST_MODE);
        i++; time_out=5;
    }

    if(i==4){
        if(strncmp(user_pwd, saved_pwd, 4)==0){
            clear_screen();
            clcd_print("LOGIN SUCCESS", LINE1(0));
            return LOGIN_SUCCESS;
        } else {
            attempt--;
            clear_screen();
            if(attempt==0){
                clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE); 
                clcd_print("YOU ARE BLOCKED", LINE1(0));
                sec=60;
                while(sec>0){
                    clcd_putch(sec/10+'0', LINE2(7));
                    clcd_putch(sec%10+'0', LINE2(8));
                    delay_ms(950); // wait 1s
                    sec--;
                }
                attempt=3;
            } else {
                clcd_print("WRONG PASSWORD", LINE1(0));
                clcd_print("Attempts Left: ", LINE2(0));
                clcd_putch(attempt+'0', LINE2(15));
                delay_ms(2000);
            }
            i=0;
            clear_screen();
            clcd_print("ENTER PASSWORD", LINE1(0));
            clcd_write(LINE2(5), INST_MODE);
            clcd_write(DISP_ON_AND_CURSOR_BLINK, INST_MODE);
        }
    }

    return WAIT_FOR_INPUT;
}

// Menu screen
unsigned char menu_screen(unsigned char key, unsigned char reset_flag)
{
    static unsigned char menu_pos=0, select_pos=0;

    if(reset_flag == RESET_MENU){
        menu_pos=0; select_pos=0;
        clear_screen();
    }

    // Scroll down
    if(key==SW5 ){
        if(select_pos==0 && menu_pos<4) select_pos=1;
        else if(select_pos==1 && menu_pos<4){ menu_pos++; select_pos=0; }
        clear_screen();
    }

    // Scroll up
    else if(key==SW4){
        if(select_pos==1) select_pos=0;
        else if(select_pos==0 && menu_pos>0){ menu_pos--; select_pos=1; }
        clear_screen();
    }

    // Display two items
    if(select_pos==0){
        clcd_putch('*', LINE1(0));
        clcd_print(menu[menu_pos], LINE1(2));
        clcd_print(menu[menu_pos+1], LINE2(2));
    } else {
        clcd_print(menu[menu_pos], LINE1(2));
        clcd_putch('*', LINE2(0));
        clcd_print(menu[menu_pos+1], LINE2(2));
    }

    // Long press SW4 selects menu
    if(key==(SW4|0x80)) return menu_pos+select_pos;
    if(key==(SW5|0x80)) return menu_pos+select_pos;
    return 0xFF; // nothing selected
}