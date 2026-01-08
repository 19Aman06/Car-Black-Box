

#include <xc.h>
#include "main.h"

char *gear[]={"GN","GR","G1","G2","G3","G4"};
 /// gear      0    1      2  3    4     5

#pragma config WDTE=OFF  //watchdog Timer Enable bit(WDT disabled)

static void init_config(void){
    
    //Initialization CLCD 
    init_clcd();
    
     //Initialization I2C
    init_i2c(100000);         //baud rate 100k
    
    //Initialization RTC
    init_ds1307();
    
    //Initialization ADC
    init_adc();
    
    //Initialization digital_keypad
    init_digital_keypad();
    
     //Initialization Timer2 Module
    init_timer2();
    
    PEIE=1;
    GIE=1;
    
}
void main(void) {
    char event[]="ON";
    unsigned char speed=0;
    unsigned char control_flag=DASH_BOARD_FLAG;  //dashboard
    unsigned char key,reset_flag,menu_pos;
    unsigned char gr=0;
    init_config();
    log_car_event(event,speed);
   
    
     //password for system "2424"
    eeprom_write(0x00,'2');
    eeprom_write(0x01,'4');
    eeprom_write(0x02,'2');
    eeprom_write(0x03,'4');
    
    while(1){
        speed=read_adc()/10;            // 0 to 1023 eg:1023/10 ->102
        if (speed>99){                   //100 101 102
            speed=99;
        }
        key=read_digital_keypad(STATE);
        
        //avoid bouncing effect
        for(int j=10000;j--;);
        if (key==SW1){
            
            //if DKP SW1 is pressed
            strcpy(event,"C ");
            log_car_event(event,speed);
        }
        else if (key==SW2 && gr<6){
            
            //if DKP SW2 is pressed
            strcpy(event,gear[gr]);
            log_car_event(event,speed);
            gr++;//1 2 3 4 5 
            
        }
        //if DKP SW3 is pressed
        else if (key==SW3 && gr>0){
            //
            gr--;
            strcpy(event,gear[gr]);
            log_car_event(event,speed);
        }
        //if screen is dashboard and either one of switch 4 or 5 is pressed
        else if(control_flag==DASH_BOARD_FLAG && ((key==SW4)||(key==SW5))){
            //
            clear_screen();
            clcd_print(" ENTER PASSWORD",LINE1(0));
            clcd_write(CURSOR_POS,INST_MODE);
            clcd_write(DISP_ON_AND_CURSOR_ON, INST_MODE);
            __delay_us(100);
            control_flag=LOGIN_FLAG;
            reset_flag = RESET_PASSWORD;
            TMR2ON=1;
            
            
        }
        else if(control_flag==LOGIN_MENU_FLAG && (key==SW6)){
            
            switch(menu_pos){
                case 0://view log
                    clear_screen();
                    clcd_print("# TIME     E  SP",LINE1(0));
                    control_flag=VIEW_LOG_FLAG;
                    reset_flag=VIEW_LOG_RESET;
                    break;
                case 1://clear log
                    log_car_event("CL",speed);
                    clear_screen();
                    control_flag= CLEAR_LOG_FLAG;
                    reset_flag=RESET_MEMORY;
                    
                    break;
                case 2://change password
                    log_car_event("CP",speed);
                    clear_screen();
                    control_flag=CHANGE_PASSWORD_FLAG;
                    reset_flag= RESET_CHANGE_PASSWORD;
                    
                    break; 
                    
            }
        }
           
        
        switch(control_flag){
            case DASH_BOARD_FLAG:
                display_dash_board(event,speed);
                break;
            case LOGIN_FLAG:
                switch(login(key,reset_flag)){
                    case RETURN_BACK://5sec time is over
                        control_flag=DASH_BOARD_FLAG;
                          //SWITCHING OFF THE TIMER2
                        TMR2ON=0;
                        clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
                        __delay_us(100);
                    case TASK_SUCCESS:
                        control_flag=LOGIN_MENU_FLAG;
                        reset_flag=RESET_LOGIN_MENU;
                        clear_screen();
                        clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
                        __delay_us(100);
                        TMR2ON=0;
                        continue;
                        
                        break;
                }
                break;
            case LOGIN_MENU_FLAG:
                menu_pos= login_menu(key,reset_flag);
                break;
            case VIEW_LOG_FLAG:
                view_log(key,reset_flag);
                break;
            case CLEAR_LOG_FLAG:
                if(clear_log(reset_flag)==TASK_SUCCESS){
                    clear_screen();
                    control_flag=LOGIN_MENU_FLAG;
                    reset_flag= RESET_LOGIN_MENU;
                    continue;
                }
                
                break;
            case CHANGE_PASSWORD_FLAG:
                switch(change_password(key,reset_flag)){
                    case TASK_SUCCESS:
                        clear_screen();
                        clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
                        __delay_us(100);
                        control_flag=LOGIN_MENU_FLAG;
                        reset_flag= RESET_LOGIN_MENU;
                        continue;
                        break;
                        
                        
                }
                
        }
        reset_flag=RESET_NOTHING;
    }
    
}