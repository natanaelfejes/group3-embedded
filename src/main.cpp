                                                                                                                                                                                                                                                                                                                                                                                                                                                 
#include "hardware/gpio.h"
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "pico/multicore.h"
#include "pico/status_led.h"
#include "wifi-connector.h"
#include "wifi-props.h"
#include "desk-service.h"
#include <string>
#include <optional>
#include <iostream>
#include "desk-height.h"

// Example desk height boundaries in millimetres
constexpr int MIN_DESK_HEIGHT = 680;
constexpr int MAX_DESK_HEIGHT = 1320;

int main()
{
    Wifi_Status wifi_connection_status; 

    

    stdio_init_all();
   
    if (cyw43_arch_init() != 0)
    {
        printf("Failed to connect \n");
        return 1;
    }
    cyw43_arch_enable_sta_mode();

    desk_height_init();
    std::cout << "Turn the knob to set the desired position, press the button to return to the original \n" << std::endl;

    // Heights of the desks before the knob was first turned, so the return button can send them back
    std::vector<std::pair<std::string, int>> previous_heights;

    while (true) 
    { 
        bool position_changed = desk_height_update();
        bool return_pressed = return_button_pressed();
        int connect_to_wi_fi = poll_wifi_connector(wifi_connection_status);

        if(connect_to_wi_fi  == 1) 
        {
            return 1;
        }
        
        // Second check of the wifi status -- That can later be changed to a check, if there is internet or not
        if(position_changed && wifi_connection_status.current_state == Wifi_State::Connected ) 
        {
            sleep_ms(300);
            //retrieves the updated position
            const float current_position = get_desk_desired_position();

            //cnvert the position to millimetres
            const int desired_height = static_cast<int>(
                MIN_DESK_HEIGHT +
                current_position * (MAX_DESK_HEIGHT - MIN_DESK_HEIGHT)
                + 0.5f
            );

            std::optional<std::vector<std::string>> desk_ids = get_desk_data();

            if (!desk_ids.has_value())
            {
                printf("Failed to retrieve desk data\n");
            }
            else
            {
                // First turn since start-up or the last return: remember where every desk is now
                if (previous_heights.empty())
                    for (const auto& id : desk_ids.value())
                    {
                        int height = get_desk_height(id);
                        if (height != -1)
                            previous_heights.emplace_back(id, height);
                    }

                for (const auto& id : desk_ids.value())
                {
                    // mAKES some smaple put requests for each desk. TESTING ONLY
                    printf("Desk ID: %s\n", id.c_str());
                    err_t result = set_desk_height(id, desired_height);

                    printf("PUT request result: %d\n",static_cast<int>(result));
                }
            }
        }

        if(return_pressed && wifi_connection_status.current_state == Wifi_State::Connected)
        {
            for (const auto& [id, height] : previous_heights)
                printf("Returning desk %s to %d mm: %d\n", id.c_str(), height, static_cast<int>(set_desk_height(id, height)));
            previous_heights.clear();
        }
        sleep_ms(200);
    }
}
 