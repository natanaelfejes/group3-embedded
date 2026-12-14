#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "pico/status_led.h"
#include "pico/time.h"
#include "api-service.h"
#include <vector>
#include <string>
#include <optional>
#include "config.h"

const int PORT = 80;

std::vector<std::string> extract_ids(const char* body)
{
    std::vector<std::string> ids;

    std::string current_id;
    bool inside_string = false;

    for (const char* p = body; *p != '\0'; ++p)
    {
        if (*p == '"')
        {
            if (inside_string)
            {
                ids.push_back(current_id);
                current_id.clear();
            }

            inside_string = !inside_string;
        }
        else if (inside_string)
        {
            current_id += *p;
        }
    }

    return ids;
}
  

std::optional<std::vector<std::string>> get_desk_data() 
{
        static HttpResponse response;

        err_t result = make_get_request(config::server_name, PORT, config::server_desk_uri, response);

        if (result == ERR_OK)
        {
            absolute_time_t timeout = make_timeout_time_ms(5000);
            bool completed = false;

            // It is waiting till the whole responses finished, without closing the connection
            while (!time_reached(timeout))
            {

                cyw43_arch_lwip_begin();
                completed = response.completed;
                cyw43_arch_lwip_end();

                if (completed) {
                    break;
                
                }

                sleep_ms(10);
            }

            if (!completed)
            {
                printf("[HTTP] Request timed out\n");
                return std::nullopt;
            }

            if (response.result == HTTPC_RESULT_OK && response.status_code == 200 && !response.overflow)
            {
                //if data is received it has to be extracted 
                 std::vector<std::string> desk_ids = extract_ids(response.body);

                 return desk_ids;
            }
            else
            {
                printf("[HTTP] Request failed\n");

                printf("HTTP status code: %lu\n", static_cast<unsigned long>(response.status_code));

                printf("HTTP client result: %d\n", static_cast<int>(response.result));

                printf("lwIP error: %d - %s\n", static_cast<int>(response.error), lwip_strerr(response.error));

                printf("Received bytes: %zu\n", response.length);

                printf("Buffer overflow: %s\n", response.overflow ? "Yes" : "No");
            }
        }
        else
        {
            printf("Failed to initiate request: %d\n",
                static_cast<int>(result));
        }

        return std::nullopt;
}

err_t set_desk_height(const std::string& desk_id, int height_mm)
{
    // Construct the endpoint dynamically.
    std::string uri = config::server_desk_uri + desk_id + "/position";

    // Construct the JSON request body.
    std::string body = "{\"position_mm\": " +
                       std::to_string(height_mm) + "}";

    return make_put_request(
        config::server_ip,
        PORT,
        uri.c_str(),
        body.c_str()
    );
}