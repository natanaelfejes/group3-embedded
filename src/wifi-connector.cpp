#include "stdio.h"
#include "lwip/apps/http_client.h"
#include "pico/cyw43_arch.h"
#include "wifi-connector.h"
#include "wifi-props.h"
#include <iostream>
#include "pico/stdlib.h"
#include "pico/stdlib.h"

const char *WIFI_SSID = "SSID Here"; //JUST FOR TESTING
const char *WIFI_PASSWORD = "PASS HERE"; //JUST FOR TESTING


constexpr uint32_t WIFI_PRESISTENCE_CHECK_INTERVAL_MS = 2000;
constexpr uint32_t WIFI_RETRY_INTERVAL_MS = 5000;

constexpr uint MAX_WIFI_RETRIES = 5;
int used_wifi_recconection_retries = 0;


bool deadline_reached(absolute_time_t deadline) {
    return absolute_time_diff_us(
        get_absolute_time(), deadline
    ) <= 0;
}


int connect_to_wifi(Wifi_State* connection_status_flag) 
{

    std::cout << " Connecting to WIFI\n" << std::endl;

    *connection_status_flag = Wifi_State::Connecting;

    int result = cyw43_arch_wifi_connect_timeout_ms(WIFI_SSID, WIFI_PASSWORD, CYW43_AUTH_WPA2_AES_PSK, 20000);
 
    // if result != 0 means the attempt failed
    if(result != 0) 
    {
        *connection_status_flag = Wifi_State::Failed;
        std::cout << "Failed to connect to wifi " << result << std::endl;

        // result = -2 means Timeout Error
        if(result == -2) {

            std::cout << "Error, failed to connect to wifi - TIMEOUT ERROR " << std::endl;
            return 1;
        } 
        // result = -7 means Wrong Credentials
        if(result == -7) 
        {
            std::cout << "Error, failed to connect to wifi - WRONG CREDENTIALS \n" << std::endl;
            return 1;
        }

      return 1;

    }
    
    *connection_status_flag = Wifi_State::Connected;
    used_wifi_recconection_retries = 0;
    std::cout << "Connected to WIFI" << std::endl;
    sleep_ms(30);
    return 0;
}

void check_wifi_presistence(Wifi_State* connection_status_flag) 
{
    std::cout << "Started wifi presistence test" << std::endl;
    int wifi_presistence_status = cyw43_wifi_link_status(&cyw43_state, CYW43_ITF_STA);

    std::cout << "After wifi presistence check: ";
    if(wifi_presistence_status == 0) 
    {
        std::cout << "Disconnected from Wi-fi" << std::endl;
        *connection_status_flag = Wifi_State::Disconnected;
    }

    if(wifi_presistence_status == 1) 
    {
        std::cout << "Connected to Wi-fi" << std::endl;
        *connection_status_flag = Wifi_State::Connected;
    }

    if(wifi_presistence_status == 2) 
    {
       std::cout << "Connected to Wi-Fi, but no IP address" << std::endl;
       *connection_status_flag = Wifi_State::Connected; 
    } 

    if(wifi_presistence_status == -1) 
    {
        
        *connection_status_flag = Wifi_State::Failed;
    }

    if(wifi_presistence_status == -2) 
    {
        std::cout << "Connection failed. No Network" << std::endl;
        *connection_status_flag = Wifi_State::Failed;
    }
}

    absolute_time_t next_wifi_presistence_check = get_absolute_time();
    absolute_time_t next_retry = get_absolute_time();

int poll_wifi_connector(Wifi_Status& wifi_connection_status) 
{
        std::printf("%d \n" ,wifi_connection_status.current_state);
      
        if(wifi_connection_status.current_state == Wifi_State::Connected) 
        {
            if(deadline_reached(next_wifi_presistence_check))
            {

                check_wifi_presistence(&wifi_connection_status.current_state);
                next_wifi_presistence_check = make_timeout_time_ms(WIFI_PRESISTENCE_CHECK_INTERVAL_MS);
            }
        }

        if(wifi_connection_status.current_state != Wifi_State::Connected && deadline_reached(next_retry)) 
        {
            if(used_wifi_recconection_retries > MAX_WIFI_RETRIES) 
            {
                std::cout << "Failed to connect too many times. Exiting application" << std::endl;
                return 1;
            }

            std::cout << "Started Connecting to Wifi" << std::endl;
            wifi_connection_status.connected_to_wifi = !connect_to_wifi(&wifi_connection_status.current_state);

            next_wifi_presistence_check = make_timeout_time_ms(
                WIFI_PRESISTENCE_CHECK_INTERVAL_MS
            );

            next_retry = make_timeout_time_ms(
                WIFI_RETRY_INTERVAL_MS
            );

            if(wifi_connection_status.current_state == Wifi_State::Failed) 
            {
                used_wifi_recconection_retries += 1; 
            }
        }

        return 0;
}