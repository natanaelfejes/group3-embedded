#ifndef DESK_HEIGHT_H
#define DESK_HEIGHT_H

#include "pico/types.h"

// Desk height simulated with a potentiometer, printed as 0.0 .. 1.0.
// Turning the knob sets the desired position. Pressing the return button sends the desks back to the heights their users saved on the website.

constexpr uint POT_PIN = 26;     
constexpr uint POT_ADC_INPUT = 0;
constexpr uint RETURN_BUTTON_PIN = 10; 

void desk_height_init();  
bool desk_height_update();
bool return_button_pressed(); // true once per press
float get_desk_desired_position(); // 0.0 .. 1.0

#endif 
