                                                                                                                                                                                                                                                                                                                                                                                                                                                 
#include "hardware/gpio.h"
#include "pico/stdlib.h"
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "pico/multicore.h"
#include "pico/status_led.h"
#include "wifi-connector.h"
#include "wifi-props.h"
#include "desk-service.h"
#include <string>
#include <optional>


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

    while (true) 
    { 
        int connect_to_wi_fi = poll_wifi_connector(wifi_connection_status);

        if(connect_to_wi_fi  == 1) 
        {
            return 1;
        }
        
        // Second check of the wifi status -- That can later be changed to a check, if there is internet or not
        if(wifi_connection_status.current_state == Wifi_State::Connected ) 
        {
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
                    err_t result = set_desk_height(id, 1000);

                    printf("PUT request result: %d\n",static_cast<int>(result));
                }
            }
        }
        sleep_ms(200);
    }
}
 