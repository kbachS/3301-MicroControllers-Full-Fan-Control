#include <stdio.h>
#include <stdlib.h>
#include <xc.h>
#include <math.h>
#include <p18f4620.h>
#include <usart.h>
#include <string.h>

#include "I2C.h"
#include "I2C_Support.h"
#include "Interrupt.h"
#include "Fan_Support.h"
#include "Main.h"
#include "ST7735_TFT.h"
#include "utils.h"

#pragma config OSC = INTIO67
#pragma config BOREN =OFF
#pragma config WDT=OFF
#pragma config LVP=OFF

void Set_D1_RGB(char);
void Set_D2_RGB(int);
void Test_Alarm();

char second = 0x00;
char minute = 0x00;
char hour = 0x00;
char dow = 0x00;
char day = 0x00;
char month = 0x00;
char year = 0x00;

char found;
char tempSecond = 0xff; 
signed char tempC, tempF;
char setup_second, setup_minute, setup_hour, setup_day, setup_month, setup_year;
char alarm_second, alarm_minute, alarm_hour, alarm_date;
char setup_alarm_second, setup_alarm_minute, setup_alarm_hour;
unsigned char fan_set_temp = 16;
unsigned char Nec_state = 0;
float volt;
char INT0_flag, INT1_flag, INT2_flag;

short Nec_ok = 0;
char Nec_Button;
char FAN;
char duty_cycle;
int rps;
int rpm;
int ALARMEN;
int alarm_mode, MATCHED,color;
char FANMODE = 0;


char buffer[31]     = " ECE3301L Sp'21 Final\0";
char *nbr;
char *txt;
char tempC_Txt[]    = "+25";
char tempF_Txt[]    = "+77";
char time_Txt[]     = "00:00:00";
char date_Txt[]     = "00/00/00";
char alarm_time_Txt[] = "00:00:00";
char Alarm_SW_Txt[] = "OFF";
char Fan_Set_Temp_Txt[] = "16C";
char Fan_Mode_Txt[]  = "MANU";                                                  // text storage for Fan Mode
char Fan_SW_Txt[]   = "OFF";                                                    // text storage for Fan On/Off
char array1[21]={0xa2,0x62,0xe2,0x22,0x02,0xc2,0xe0,0xa8,0x90,0x68,0x98,0xb0,0x30,0x18,0x7a,0x10,0x38,0x5a,0x42,0x4a,0x52};

    
char DC_Txt[]       = "000";                                                    // text storage for Duty Cycle value
char Volt_Txt[]     = "0.00V";
char RTC_ALARM_Txt[]= "0";                                                      // storage for alarm
char RPM_Txt[]      = "0000";                                                   // text storage for RPM

char setup_time[]       = "00:00:00";
char setup_date[]       = "01/01/00";
char setup_alarm_time[] = "00:00:00"; 
char setup_fan_set_text[]   = "16C";



void Do_Init()                                                                  // Initialize the ports 
{ 
    Init_UART();                                                                // Initialize the uart
    Init_ADC();
    OSCCON=0x70;                                                                // Set oscillator to 8 MHz 
    
    ADCON1=0x0E;
    TRISA = 0x01;
    TRISB = 0x07;
    TRISC = 0x01;
    TRISD = 0x00;
    TRISE = 0x00;
    PORTE = 0x00;

    FAN = 0;
    RBPU=0;

    I2C_Init(100000); 

    DS1621_Init();
    Init_Interrupt();
    Turn_Off_Fan();
    fan_set_temp = 16;
}


void main() 
{
    Do_Init();                                                                  // Initialization  
    Initialize_Screen();

    TMR3L = 0x00;                   
    T3CON = 0x03;
    DS3231_Turn_Off_Alarm();                                    
    DS3231_Read_Alarm_Time();                                                   // Read alarm time for the first time

    tempSecond = 0xff;
    PORTE = 0;
    
    while (1)
    {
        DS3231_Read_Time();

        if(tempSecond != second)
        {
            tempSecond = second;
            rpm = get_RPM();            

            volt = Read_Volt(0);
            tempC = DS1621_Read_Temp();
            tempF = (tempC * 9 / 5) + 32;
            Set_D1_RGB(duty_cycle);
            Set_D2_RGB(rpm);
            
            printf ("%02x:%02x:%02x %02x/%02x/%02x",hour,minute,second,month,day,year);
            printf (" Temp = %d C = %d F", tempC, tempF);
            printf (" alarm = %d match = %d", RTC_ALARM_NOT, MATCHED);
            printf (" RPM = %d  dc = %d\r\n", rpm, duty_cycle);
            Monitor_Fan();
            Test_Alarm();
            Update_Screen();
        }
        
        if (check_for_button_input() == 1)                                      // With flag for press of button
        {
            printf ("button\r\n");
            Nec_ok = 0;
            switch (found)                                                      
            {
                case Ch_Minus:                                                  // CH Minus does time setup
                    Do_Beep_Good();
                    Do_Setup_Time();
                    break;
                
                case Channel:                                                   // CH does alarm setup
                    Do_Beep_Good();
                    Do_Setup_Alarm_Time();
                    break;
                    
                case Ch_Plus:                                                   // CH Plus does fan temp setup
                    Do_Beep_Good();
                    Setup_Temp_Fan();            
                    break;
                    
                case Play_Pause:                                                // Play_Pause turns on/off fan
                    Do_Beep_Good();
                    Toggle_Fan();
                    break;           

                case Minus:                                                     // Minus decreases fan DC
                    Do_Beep_Good();                    
                    Decrease_Duty_Cycle();
                    break;
                    
                case Plus:                                                      // Plus increases fan DC
                    Do_Beep_Good();                    
                    Increase_Duty_Cycle();
                    break;
                    
                case Zero_Button:                                               // Zero toggles fan mode between manual/auto
                    if (FANMODE == 0) 
                    {
                        FAN_MODE = 1;
                        FANMODE = 1;
                    }
                    else 
                    {
                        FAN_MODE = 0;
                        FANMODE = 0;
                    }
                    Do_Beep_Good();
                    break;
                    
                default:
                    Do_Beep_Bad();
                    break;
            }
        }    
        if (INT0_flag == 1)
        {
            INT0_flag = 0;
            ALARMEN = !ALARMEN;
                if (ALARMEN) {
                DS3231_Turn_On_Alarm();                                         // Turn on the alarm
                alarm_mode = 1;                                                 // Set the alarm mode to active
            } else {
                DS3231_Turn_Off_Alarm();                                        // Turn off the alarm
                alarm_mode = 0;                                                 // Set the alarm mode to inactive
                MATCHED = 0;                                                    // Reset the matched flag
                Set_D1_RGB(0);                                                  // Reset RGB LED
                Deactivate_Buzzer();                                            // Turn off the buzzer
            }
        }
        
        if (INT2_flag == 1)
        {
            INT2_flag = 0;

        }
    }
}

void Test_Alarm()
{
    if (alarm_mode == 1 && ALARMEN == 1)                                        // Check if alarm is set and enabled
    {                                      
        if (RTC_ALARM_NOT == 0) 
        {
            MATCHED = 1;                                                        // Set the matched flag
            Activate_Buzzer_2KHz();                                             // Activate buzzer at 2 kHz to signal the alarm
            static unsigned char color_index = 0;                               // Variable to cycle through colors
            color_index = (color_index + 1) % 8;                                // Cycle through 0 to 7 values for colors
            Set_RGB_Color(color_index);                                         // Update the RGB LED color every second
        }
    }

    if (MATCHED && Read_Volt(0) > 3.0) {                                        // Assuming light sensor is connected to ADC channel 0
        MATCHED = 0;                                                            // Clear the matched flag
        DS3231_Turn_Off_Alarm();                                                // Reset the alarm
        Set_D1_RGB(0);                                                          // Turn off RGB LED
        Deactivate_Buzzer();                                                    // Deactivate the buzzer
        Set_RGB_Color(0);
    }
}


void Set_D1_RGB(char duty_cycle)
{
			duty_cycle = duty_cycle / 10;
    if (duty_cycle < 7 && duty_cycle > -1){
        PORTA &= ~(0b00011100);                                                 // Clear the bits where the RGB value will be set
        PORTA |= (duty_cycle<<2) & 0b00011100;                                  // Set the new RGB value in the appropriate bits
    }
    else
        PORTA &= (0b00011100);                                                  // Set RGB value to 111
}

void Set_D2_RGB(int rpm)
{
			int color_code;
    
    if (rpm == 0) {
        color_code = 0;                                                         // No color if rpm is 0
    } else {
        color_code = (rpm / 500) + 1;                                           // Calculate color code based on rpm range
        if (color_code > 7) {
            color_code = 7;                                                     // Cap color_code at 7 for RPM >= 3000
        }
    }
    
    PORTD &= ~0b00000111;                                                       // Clear the RGB bits 0-2
    PORTD |= color_code & 0b00000111;                                           // Set new RGB value
}
