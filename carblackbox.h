#ifndef CARBLACKBOX_H
#define CARBLACKBOX_H

#define LOGIN_SUCCESS      0xF1
#define RETURN_BACK        0xF0
#define RETURN_TO_MENU     0x00
#define RETURN_TO_DASHBOARD 0x01
#define STAY_IN_VIEW_LOGS   0x02

#define DASH_BOARD         0x01
#define LOGIN_SCREEN       0x02
#define MENU_SCREEN        0x03

#define VIEW_LOG_FLAG      0x04
#define CLEAR_LOG_FLAG     0x05
#define DOWNLOAD_LOG_FLAG  0x06
#define SET_TIME_FLAG      0x07
#define CHANGE_PWD_FLAG    0x08

#define RESET_PASSWORD     0x11
#define RESET_NOTHING      0x00 
#define RESET_MENU         0x22

#define DISP_ON_AND_CURSOR_BLINK 0x0F

void display_dashboard(unsigned char speed, char event[]);
void log_car_event(unsigned char speed, char event[]);
void ext_eeprom_str_write(unsigned char addr, const char *data);
void clear_screen(void);
unsigned char login_screen(unsigned char key, unsigned char reset_flag);
void get_time(void);
void delay_ms(unsigned int ms);
unsigned char menu_screen(unsigned char key, unsigned char reset_flag);
unsigned char view_logs(unsigned char key); 
void clear_logs(void);
void download_logs(void);
void set_time(void);
void change_pwd(void);

// Password helper prototypes
void read_saved_password(char *pwd_buffer);
void write_new_password(const char *pwd);

// carblackbox.h
extern unsigned char block_sec;

#endif