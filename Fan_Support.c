#include <p18f4620.h>
#include "Main.h"
#include "Fan_Support.h"
#include "stdio.h"

extern char FAN;
extern char FANMODE;
extern char duty_cycle;
extern char fan_set_temp;
extern signed char tempC;


int get_duty_cycle(int temp, int set_temp)
{
                                                                                // Calculate duty cycle based on temperature difference
    int diff = temp - set_temp;
    if (diff <= 0)
        return 0;                                                               // If temperature is below or equal to set temp, duty cycle is 0%
    else
        return diff * 5;                                                        // Example scaling factor; adjust as necessary
}


void Monitor_Fan()
{
    int duty_cycle_value;

    if (FANMODE == 0) {                                                         // FAN_SW should be a control variable indicating switch status
                                                                                // Fan is off?
                                                                                
        do_update_pwm(duty_cycle);
        //Turn_Off_Fan();                                                       // Test when fan turn off
    } else {
                                                                                // Fan is on, check temperature conditions
        tempC = DS1621_Read_Temp();                                             // Assuming this is how you read the current temperature
        if (tempC < fan_set_temp) {
                                                                                // Temperature is below set point, fan should be off
            duty_cycle = 0;
            do_update_pwm(duty_cycle);
            //Turn_Off_Fan();                                                   // Test when fan turns off
        } else {
                                                                                // Temperature is above set point, turn on the fan
            duty_cycle_value = get_duty_cycle(tempC, fan_set_temp);
            duty_cycle = (duty_cycle_value > 100) ? 100 : (duty_cycle_value < 0 ? 0 : duty_cycle_value); // Ensure duty cycle is within 0-100%
            do_update_pwm(duty_cycle);
            //Turn_On_Fan();                                                    // Test when fan turns on
        }
    }
}


int get_RPM()
{
    int RPS = TMR3L / 2;                                                        // read the count. Since there are 2 pulses per rev
                                                                                // then RPS = count /2
    TMR3L = 0;                                                                  // clear out the count
    return (RPS * 60);                                                          // return RPM = 60 * RPS
}

void Toggle_Fan()                                                               // If FAN flag is 1, turn off fan; vice-versa for flag = 0
{
    if (FAN == 0)
        Turn_On_Fan();
    else
        Turn_Off_Fan();
}

void Turn_Off_Fan()
{
    printf ("Fan is turned off\r\n");
    FAN = 0;
    FAN_EN = 0;      

}

void Turn_On_Fan()
{
    printf ("Fan is turned on\r\n");
    FAN = 1;
    FAN_EN = 1;    
    do_update_pwm(duty_cycle);
}


void Increase_Duty_Cycle()
{
    if (duty_cycle == 100){
        Do_Beep();
        Do_Beep();
        do_update_pwm(duty_cycle);
    } else {
        duty_cycle += 5;                                                        // Increase duty cycle by 5 each press
        if (duty_cycle > 100) duty_cycle = 100;
        do_update_pwm(duty_cycle);
    }
}

void Decrease_Duty_Cycle()
{
    if (duty_cycle == 0){
        Do_Beep();
        Do_Beep();
        do_update_pwm(duty_cycle);
    } else {
        duty_cycle -= 5;                                                        // Decrease duty cycle by 5 each press
        if (duty_cycle < 0) duty_cycle = 0;
        do_update_pwm(duty_cycle);
        }
}




