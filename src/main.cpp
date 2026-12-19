                                                                                                                                                                                                                                                                                                                                                                                                                                                 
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

// Pause between the return button's desk moves, to stay under the server's rate limit
constexpr uint32_t RETURN_REQUEST_GAP_MS = 100;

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
    std::cout << "Turn the knob to set the desired position, press the button to return to the saved positions \n" << std::endl;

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
                for (const auto& id : desk_ids.value())
                {
                    // mAKES some smaple put requests for each desk. TESTING ONLY
                    printf("Desk ID: %s\n", id.c_str());
                    err_t result = set_desk_height(id, desired_height);

                    printf("PUT request result: %d\n",static_cast<int>(result));
                }
            }
        }

        // Every desk goes back to the height its user last set on the website
        if(return_pressed && wifi_connection_status.current_state == Wifi_State::Connected)
        {
            std::optional<std::vector<SavedPosition>> saved_positions = get_saved_positions();

            if (!saved_positions.has_value())
            {
                printf("Failed to retrieve the saved positions\n");
            }
            else
            {
                for (const auto& [desk_id, position_mm] : saved_positions.value())
                {
                    printf("Returning desk %s to %d mm: %d\n", desk_id.c_str(), position_mm, static_cast<int>(set_desk_height(desk_id, position_mm)));
                    // The server allows about 10 requests per second, this allows a pause between ecah desk
                    sleep_ms(RETURN_REQUEST_GAP_MS);
                }
            }
        }
        sleep_ms(200);
    }
}
 