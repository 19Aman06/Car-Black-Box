
#include "main.h"
unsigned char clock_reg[3];    //HH MM SS
                               //0   1  2
char time[7];                  //HHMMSS
char log[11];
char pos=-1;                   
int event_count=0;             //by default  1 -> ON  event is there
extern unsigned char sec,return_time;
char *menu[]={"View log","clear log","change passwrd"};
void get_time(void){
    clock_reg[0] = read_ds1307(HOUR_ADDR);         // HH -> BCD 
    clock_reg[1] = read_ds1307(MIN_ADDR);          // MM -> BCD 
    clock_reg[2] = read_ds1307(SEC_ADDR);          // SS -> BCD
    
    //HH->BCD ->ASCII
    time[0] = ((clock_reg[0] >> 4) & 0x03) + '0';  // extracting the 'Tens Digit' or upper 4 bits eg:0x23 -> 2 as character
    time[1] = (clock_reg[0] & 0x0F) + '0';         //extracting the 'one digit' or lower eg:0x23 -> 3 as ascii char
    
    
    //MM->BCD ->ASCII
    time[2] = ((clock_reg[1] >> 4) & 0x07) + '0';
    time[3] = (clock_reg[1] & 0x0F) + '0';
    
    
    //SS->BCD ->ASCII
    time[4] = ((clock_reg[2] >> 4) & 0x07) + '0';
    time[5] = (clock_reg[2] & 0x0F) + '0';
    
    time[6] = '\0';// time->HHMMSS
}
void display_time(void){
    
    get_time();
     
    //HH:
    clcd_putch(time[0],LINE2(2));
    clcd_putch(time[1],LINE2(3));
    clcd_putch(':',LINE2(4));
      
    //MM:
    clcd_putch(time[2],LINE2(5));
    clcd_putch(time[3],LINE2(6));
    clcd_putch(':',LINE2(7));
    
    //SS
    clcd_putch(time[4],LINE2(8));
    clcd_putch(time[5],LINE2(9));
    
     //HH:MM:SS
    
}
void display_dash_board(char event[],unsigned char speed){
    clcd_print("  TIME     E  SP",LINE1(0));
    
     //To Display time-> HH:MM:SS
    display_time();
    
 
    //To display Event
    clcd_print(event, LINE2(11));  // 11 and 12th pos
    
     //To display Speed
    //speed -> 0 to 99  // convert to decimal
    clcd_putch((speed/10)+'0',LINE2(14)); //eg: 98/10 -> 9 + '0' -> 9 ascii '9'
    clcd_putch((speed%10)+'0',LINE2(15)); //eg: 98%10 -> 8 + '0 -> 8 ascii '8'
    
    
}
void log_event(){
    unsigned char addr;             //address "eg:-195016ON98"
    pos++;                        // 0 1.. 10       
    if (pos==10)
    {
        pos=0;              // to overcome overwriting 11 event - > 0 12 -> 1
    }
    addr=pos*10+5;          // 5  //  1:- (5 - 14) 2:- (15 - 24) .... 95 - 104
    for(int i=0;log[i]!='\0';i++)
    {
        eeprom_write(addr,log[i]);  // log[5] -> 6
        addr++;                       // 5th to 14th
    }
    if (event_count<9)                //total 10 events
    {
        event_count++;               //0 1 2 3  ..... 9
        
    }
}
void log_car_event(char event,unsigned char speed){
    //           log->"HHMMSSONSP"
    get_time();//time-> HHMMSS -> 6bytes
    strncpy(log,time,6);//log -> "HHMMSS??"
                         //       01234567
    strncpy(&log[6],event,2);//log -> "HHMMSSEE98"
    
   //speed = 98
    log[8]=speed/10+'0'; //'9'
    log[9]=speed%10 + '0';//'8'
    log[10]='\0';         //log=HHMMSSEESP
   
    log_event();
}
void clear_screen(void){
    clcd_write(CLEAR_DISP_SCREEN, INST_MODE);
    __delay_us(100);
}

char login(unsigned char key, unsigned char reset_flag){
    //
    static char npassword[4];
    static char spassword[4];
    static unsigned char attempt_rem;
    static unsigned char i;
    if(reset_flag==RESET_PASSWORD)
    {
        return_time=5;
        attempt_rem='3';
        i=0;
        npassword[0]='\0';
        npassword[1]='\0';
        npassword[2]='\0';
        npassword[3]='\0';
        key=ALL_RELEASED;
        
    }
    if(return_time==0){            //5sec 
        return RETURN_BACK;
    }
    if(key == SW4 && i < 4)       //SW4->'4' // 0 1 2 3
    {
        npassword[i]='4';
        clcd_putch('*',LINE2(6+i)); //6 7 8 9 
        i++;
        return_time=5;
    }
    else if(key == SW5 && i < 4)//SW5 2
    {
        npassword[i]='2';
        clcd_putch('*',LINE2(6+i));
        i++;
        return_time=5;
        
    }
     //user entered 4 digit password
    if (i==4){
        
        for(int j=0;j<4;j++)
        {                                 //          0x00 0x01 0x02 0x03
            spassword[j]=eeprom_read(j);  // 0 1 2 3 -> 4   4    6    6
        }
        //compare npassword with system/stored password
        //spassword stored password
        if(strncmp(spassword,npassword,4)==0)
        {
            //menu access
            return TASK_SUCCESS;
            
            
        }
        else
        {
            attempt_rem--;
            if(attempt_rem=='0'){ // lost all attempts
                //block the user for 15min
                clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
                __delay_us(100);
                
                clcd_print("You are Blocked",LINE1(0));
                clcd_print("Wait..for 60sec",LINE2(0)); //60 -> 11 12th pos
                                                     // 012345678910
                sec=60;
                while(sec!=0){                      //sec = 0 // 60sec time loop break;
                    clcd_putch(sec/10+'0',LINE2(10));
                    clcd_putch(sec%10+'0',LINE2(11));
                    
                }
                attempt_rem='3';
            }
            else{
                clear_screen();
                 //Prompt wrong password 3sec
                clcd_print("Wrong Password",LINE1(0));
                clcd_putch(attempt_rem,LINE2(0));
                clcd_print("Attempts remain",LINE2(1));
                __delay_ms(3000); //3000ms -> 3sec
                
            }
            clear_screen(); 
            clcd_print(" ENTER PASSWORD",LINE1(0));
            clcd_write(CURSOR_POS,INST_MODE);
            clcd_write(DISP_ON_AND_CURSOR_ON, INST_MODE);
            __delay_us(100);
            i=0;
            return_time=5;
            
            
        }
    }
    return 0x10;
    
}
/* Menu
 * 0-View log
 * 1->Clear log
 * 2->Change password
 * char *menu[] = {"View log" ,"Clear Log","Change Password"};
 *                    0             1            2
 */

char login_menu(unsigned char key,unsigned char reset_flag)
{
    
    static char menu_pos;
    if(reset_flag==RESET_LOGIN_MENU){
        menu_pos=0;
    }
    if(key==SW5 && menu_pos<2){  //down key
        menu_pos++;              //1 2
        clear_screen();
    }
    else if(key==SW4 && menu_pos>0)    //UP key
    {
       menu_pos--;  //till 0
       clear_screen();
    }
    if(menu_pos<2){
        //             menu[0]
        clcd_putch('*',LINE1(0));
        clcd_print(menu[menu_pos],LINE1(2)); //0
        clcd_print(menu[menu_pos+1],LINE2(2));
    }
    else if(menu_pos==2){
        //              menu[0]
        clcd_print(menu[menu_pos-1],LINE1(2));//1
        clcd_print(menu[menu_pos],LINE2(2));//2
        clcd_putch('*',LINE2(0));
    }
    
    return menu_pos;
}
void view_log(unsigned char key, unsigned char reset_flag){
    char rlog[11];  //read
    unsigned char addr;       //address
    static unsigned char rpos;  //pos of bit
    //no events there -> clearing log
    if(event_count==-1) //No logs to show
    {
        clcd_print("NO Logs",LINE2(0));
        
    }
    else
    {
       if(reset_flag==VIEW_LOG_RESET)
    {
        rpos=0;                       //start from 5th pos
    }
    if(key==SW5 && rpos<event_count-1) //<4
    {
        rpos++;                       //1 
    }
    else if(key==SW4 && rpos>0)
    {
        rpos--;
    }
    for(int i=0;i<10;i++){
        addr= rpos*10+5;
        rlog[i]=eeprom_read(addr+i);
        
    }
       //rlog ->"HHMMSSEESP
        //        0123456789
        //Display log on CLCD
        //TIME
        //#
    clcd_putch(rpos%10+'0',LINE2(0));
    
    clcd_putch(rlog[0],LINE2(2));
    clcd_putch(rlog[1],LINE2(3));
    clcd_putch(':',LINE2(4));
    
    clcd_putch(rlog[2],LINE2(5));
    clcd_putch(rlog[3],LINE2(6));
    clcd_putch(':',LINE2(7));
    
    clcd_putch(rlog[4],LINE2(8));
    clcd_putch(rlog[5],LINE2(9));
    //event
    clcd_putch(rlog[6],LINE2(11));
    clcd_putch(rlog[7],LINE2(12));
    
    //speed
    clcd_putch(rlog[8],LINE2(14));
    clcd_putch(rlog[9],LINE2(15)); 
    }
    
    
    
}

char clear_log(unsigned char reset_flag)
{
    
    
    if(reset_flag==RESET_MEMORY){
        event_count=-1;
        pos=-1;
        clcd_print("Logs cleared",LINE1(0));
        clcd_print("Successfully",LINE2(0));
        __delay_ms(3000);
        
        return TASK_SUCCESS;
        
    }
}
char change_password(unsigned char key, unsigned char reset_flag)
{ 
    static char pwd[9];                        // single array ->entered password * re-entered password
    static int pos,once;
    if(reset_flag==RESET_CHANGE_PASSWORD)
    {
      pos=0; 
      once=1;
    }
    if(pos<4 && once){
        once=0;
        clcd_print("Enter new password",LINE1(0));
        clcd_write(LINE2(0),INST_MODE);
        clcd_write(DISP_ON_AND_CURSOR_ON, INST_MODE);
        
    }
    else if(pos>=4 && once==0){
        once=1;
        clear_screen();
        clcd_print("re-enter pwd",LINE1(0));
        clcd_write(LINE2(0),INST_MODE);
        clcd_write(DISP_ON_AND_CURSOR_ON, INST_MODE);
    }
    
    
    if (key==SW4)//4
    {
        pwd[pos]='4';
        clcd_putch('*',LINE2(pos%4));          // 0 1 2 3
        pos++;
    }
    else if(key==SW5)//2
    {
        pwd[pos]='2';
        clcd_putch('*',LINE2(pos%4));          // 0 1 2 3
        pos++;
    }
    if(pos==8)
    {
        if(strncmp(pwd,&pwd[4],4)==0)         //pwd = 4422
        {
            //entered = reenter pass match
            //passwords verified
            for(int i=0;i<4;i++){
                eeprom_write(i,pwd[i]);
                
            }
            clear_screen();
            clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
            __delay_us(100);
            clcd_print("Password changed",LINE1(0));
            clcd_print("Successfully",LINE2(0));
            __delay_ms(3000);
            return TASK_SUCCESS;
            
            
        }
        else//not matching
        {
            clear_screen();
            clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
            __delay_us(100);
            clcd_print("Password change",LINE1(0));
            clcd_print("FAILED",LINE2(0));
            __delay_ms(3000);
            
            return TASK_SUCCESS;
        }
        
        
    }
    return 0x10;
}
