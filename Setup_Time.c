#include <xc.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "ST7735_TFT.h"
#include "I2C_Support.h"
#include "Setup_Time.h"
#include "Main_Screen.h"
#include "Main.h"
#include "utils.h"


extern unsigned char second, minute, hour, dow, day, month, year;
extern unsigned char setup_second, setup_minute, setup_hour, setup_day, setup_month, setup_year;

extern char setup_time[];
extern char setup_date[];

extern char buffer[22];
extern char *nbr;
extern char *txt;
extern char tempC[];
extern char tempF[];
extern char time[];
extern char date[];
extern char found;


char In_Time_Setup;
char Select_Field;  

void Do_Setup_Time(void)
{

    Select_Field = 0;                                                           // start at field 0

    DS3231_Read_Time();                                                         // Read actual time
    setup_second = bcd_2_dec(second);                                           // Set setup time as current time
    setup_minute = bcd_2_dec(minute);                                           // convert all the bcd to real integer
    setup_hour = bcd_2_dec(hour);               
    setup_day = bcd_2_dec(day);
    setup_month = bcd_2_dec(month);
    setup_year = bcd_2_dec(year);
    
    Initialize_Setup_Time_Screen();                                             // Initialize setup screen
    Update_Setup_Time_Screen();                                                 // Update screen with latest information
    In_Time_Setup = 1;                                                          // set variable to stay in setup mode
    
    while (In_Time_Setup == 1)
    {   
         if (check_for_button_input() == 1)
         {

             if (found >= Prev && found <= EQ)
             {
                Do_Beep_Good(); 
                if (found == Prev) Go_Prev_Field();
                
                if (found == Next) Go_Next_Field();                             // Check if 'Next' then use Go_Next_Field();
                
                if (found == Play_Pause) Do_Save_New_Time();                    // Check if 'Play_Pause' then use Do_Save_New_Time();
                
                if (found == EQ) Exit_Time_Setup();                             // Check if 'EQ' then use Exit_Time_Setup();
                
                if (found == Minus) Decrease_Time();                            // Check if 'Minus' then use Decrease_Time();
                
                if (found == Plus) Increase_Time();                             // Check if 'Plus' then use Increase_Time();
                found = 0xff;
             }
             else
             {
                 Do_Beep_Bad();
             }
        }                   
    }
}

void Increase_Time()
{
    switch (Select_Field)                                                       // Increment the proper field
    {
        case 0:
            setup_hour++;
            if (setup_hour == 24) setup_hour = 0;                               // Reset to 0 after 23
            break;

        case 1:
            setup_minute++;
            if (setup_minute == 60) setup_minute = 0;                           // Reset to 0 after 59
            break;

        case 2:
            setup_second++;
            if (setup_second == 60) setup_second = 0;                           // Reset to 0 after 59
            break;

        case 3:
            setup_month++;
            if (setup_month == 13) setup_month = 1;                             // Reset to 1 after 12
            break;

        case 4:
            setup_day++;
                                                                                // Assume 31 days per month for simplicity, or add check for each month
            if (setup_day > 31) setup_day = 1;                                  // Reset to 1 after maximum day
            break;

        case 5:
            setup_year++;
                                                                                // Handle year increments, you can add more logic for leap years etc.
                                                                                // Example increment with no bounds checking
            break;

        default:
            break;
    }    
    Update_Setup_Time_Screen();                                                 // Update screen with latest info
}

void Decrease_Time()
{
    switch (Select_Field)                                                       // Decrement the proper field
    {
        case 0:
            if (setup_hour == 0) setup_hour = 23;                               // Wrap hour to 23 if decremented below 0
            else --setup_hour;
            break;
        case 1:
            if (setup_minute == 0) setup_minute = 59;                           // Wrap minute to 59 if decremented below 0
            else --setup_minute;
            break;
        case 2:
            if (setup_second == 0) setup_second = 59;                           // Wrap second to 59 if decremented below 0
            else --setup_second;
            break;
        case 3:
            if (setup_month == 1) setup_month = 12;                             // Wrap month to December if decremented below January
            else --setup_month;
            break;
        case 4:
            if (setup_day == 1) setup_day = 31;                                 // Assume maximum 31 days, adjust for actual month later
            else --setup_day;
            break;
        case 5:
                                                                                // Handle year decrement with no specific wrapping
            --setup_year;                                                       // Simply decrement the year; adjust if a minimum year is needed
            break;
        default:
            break;
    }                
    Update_Setup_Time_Screen();                                                 // Update screen with latest info
}


void Go_Next_Field()
{
        
    Select_Field++;                                                             // Move to next field
    if (Select_Field == 6) Select_Field = 0;                                    // Wrap around if necessary
    Update_Setup_Screen_Cursor_Forward(Select_Field);                           // Update cursor

}  

void Go_Prev_Field()
{
    if (Select_Field == 0) Select_Field = 5;
    else Select_Field--;                                                        // Move to next field
    Update_Setup_Screen_Cursor_Backward(Select_Field);                          // Update cursor
} 

void Do_Save_New_Time()
{
    
    DS3231_Write_Time();                                                        // Write time
    DS3231_Read_Time();                                                         // Read time
    Initialize_Screen();                                                        // Initialize the screen before returning  
    In_Time_Setup = 0;
}
    
void Exit_Time_Setup()
{
                                                                                
    DS3231_Read_Time();                                                         // Read time
    Initialize_Screen();                                                        // Initialize the screen before returning  
    In_Time_Setup = 0;
}
void Initialize_Setup_Time_Screen(void) 
{ 
    fillScreen(ST7735_BLACK);                                                   // Fills background of screen with color passed to it
 
    strcpy(txt, "ECE3301L FinSP24/4/12\0");                                     // Text displayed 
    drawtext(start_x , start_y, txt, ST7735_WHITE  , ST7735_BLACK, TS_1);
                                                                                // X and Y coordinates of where the text is to be displayed

    strcpy(txt, "Time Setup\0");                                                // Text displayed 
    drawtext(start_x+3 , start_y+15, txt, ST7735_MAGENTA, ST7735_BLACK, TS_2); 
       
    strcpy(txt, "Time");
    drawtext(time_x  , time_y , txt, ST7735_BLUE   , ST7735_BLACK, TS_1);
    
    fillRect(data_time_x-1, data_time_y+16, 25,2,ST7735_CYAN);
    strcpy(txt, "Date");
    drawtext(date_x  , date_y , txt, ST7735_RED    , ST7735_BLACK, TS_1);
}

void Update_Setup_Time_Screen(void)
{
    setup_time[0]  = (setup_hour/10)  + '0';
    setup_time[1]  = (setup_hour%10)  + '0';  
	
    setup_time[3] = (setup_minute / 10) + '0';                                  // Minute tens digit
    setup_time[4] = (setup_minute % 10) + '0';                                  // Minute units digit

    setup_time[6] = (setup_second / 10) + '0';                                  // Second tens digit
    setup_time[7] = (setup_second % 10) + '0';                                  // Second units digit
    
	setup_date[0] = (setup_month / 10) + '0';                                   // Month tens digit
    setup_date[1] = (setup_month % 10) + '0';                                   // Month units digit

    setup_date[3] = (setup_day / 10) + '0';                                     // Day tens digit
    setup_date[4] = (setup_day % 10) + '0';                                     // Day units digit

    setup_date[6] = (setup_year / 10) + '0';                                    // Year tens digit
    setup_date[7] = (setup_year % 10) + '0';                                    // Year units digit

    drawtext(data_time_x, data_time_y, setup_time, ST7735_CYAN, ST7735_BLACK, TS_2);
    drawtext(data_date_x, data_date_y, setup_date, ST7735_GREEN, ST7735_BLACK, TS_2);
}

void Update_Setup_Screen_Cursor_Forward(char field)
{
    char xinc = 36;
    char yinc = 30;   
    switch (field)
    {
        case 0:
            fillRect(data_time_x-1+2*xinc, data_time_y+16+yinc, 25,2,ST7735_BLACK);
            fillRect(data_time_x-1+2*xinc, data_time_y+16, 25,2,ST7735_BLACK);
            fillRect(data_time_x-1, data_time_y+16, 25,2,ST7735_CYAN);
            break;
            
        case 1:
            fillRect(data_time_x-1, data_time_y+16, 25,2,ST7735_BLACK);
            fillRect(data_time_x-1+xinc, data_time_y+16, 25,2,ST7735_CYAN);
            break; 
            
        case 2:
            
            fillRect(data_time_x-1+xinc, data_time_y+16, 25,2,ST7735_BLACK);
            fillRect(data_time_x-1+2*xinc, data_time_y+16, 25,2,ST7735_CYAN);
            break;  
            
        case 3:
            fillRect(data_time_x-1+2*xinc, data_time_y+16, 25,2,ST7735_BLACK);
            fillRect(data_time_x-1, data_time_y+16+yinc, 25,2,ST7735_CYAN);
            break;   
            
       case 4:
            fillRect(data_time_x-1, data_time_y+16+yinc, 25,2,ST7735_BLACK);
            fillRect(data_time_x-1+xinc, data_time_y+16+yinc, 25,2,ST7735_CYAN);
            break;  

       case 5:
            fillRect(data_time_x-1+xinc, data_time_y+16+yinc, 25,2,ST7735_BLACK);
            fillRect(data_time_x-1+2*xinc, data_time_y+16+yinc, 25,2,ST7735_CYAN);
            break;                           
    }
}

void Update_Setup_Screen_Cursor_Backward(char field)
{
    char xinc = 36;
    char yinc = 30;   
    switch (field)
    {
        case 0:
            fillRect(data_time_x-1+xinc, data_time_y+16, 25,2,ST7735_BLACK);
            fillRect(data_time_x-1, data_time_y+16, 25,2,ST7735_CYAN);
            break;
            
        case 1:
            fillRect(data_time_x-1+2*xinc, data_time_y+16, 25,2,ST7735_BLACK);
            fillRect(data_time_x-1+xinc, data_time_y+16, 25,2,ST7735_CYAN);
            break; 
            
        case 2:
            fillRect(data_time_x-1, data_time_y+16, 25,2,ST7735_BLACK);
            fillRect(data_time_x-1, data_time_y+16+yinc, 25,2,ST7735_BLACK);
            fillRect(data_time_x-1+2*xinc, data_time_y+16, 25,2,ST7735_CYAN);
            break;  
            
        case 3:
            fillRect(data_time_x-1+xinc, data_time_y+16+yinc, 25,2,ST7735_BLACK);
            fillRect(data_time_x-1, data_time_y+16+yinc, 25,2,ST7735_CYAN);
            break;   
            
       case 4:
            fillRect(data_time_x-1+2*xinc, data_time_y+16+yinc, 25,2,ST7735_BLACK);
            fillRect(data_time_x-1+xinc, data_time_y+16+yinc, 25,2,ST7735_CYAN);
            break;  

       case 5:
            fillRect(data_time_x-1, data_time_y+16, 25,2,ST7735_BLACK);           
            fillRect(data_time_x-1+2*xinc, data_time_y+16+yinc, 25,2,ST7735_CYAN);
            break;              
    }
}




