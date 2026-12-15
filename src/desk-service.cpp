#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "pico/time.h"
#include "api-service.h"
#include "desk-service.h"
#include <vector>
#include <string>
#include <optional>
#include <cstring>
#include <cstdlib>

const char *SERVER_NAME = "server domain here"; //JUST FOR TESTING
const char *SERVER_IP = "server ip here"; //JUST FOR TESTING
const char *URI = "/api/desks/"; //TESTING
const int PORT = 80; //TESTING

constexpr uint32_t RESPONSE_TIMEOUT_MS = 5000;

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

// Reads [{"id":"cd:fb:1a:53:fb:e6","position_mm":1000},...], the answer of GET /api/desks/saved-positions
std::vector<SavedPosition> extract_saved_positions(const char* body)
{
    const char* id_key = "\"id\":\"";
    const char* position_key = "\"position_mm\":";
    std::vector<SavedPosition> positions;

    for (const char* p = strstr(body, id_key); p != nullptr; p = strstr(p, id_key))
    {
        p += strlen(id_key);
        const char* id_end = strchr(p, '"');
        const char* position = strstr(p, position_key);
        if (id_end == nullptr || position == nullptr)
            break;

        positions.push_back({ std::string(p, id_end), atoi(position + strlen(position_key)) });
        p = position;
    }

    return positions;
}

// Sends a GET request and waits for the whole answer.
bool get_request(const char* uri, HttpResponse& response)
{
    err_t result = make_get_request(SERVER_NAME, PORT, uri, response);
    if (result != ERR_OK)
    {
        printf("Failed to initiate request: %d\n", static_cast<int>(result));
        return false;
    }

    absolute_time_t timeout = make_timeout_time_ms(RESPONSE_TIMEOUT_MS);
    bool completed = false;
    while (!completed && !time_reached(timeout))
    {
        sleep_ms(10);
        cyw43_arch_lwip_begin();
        completed = response.completed;
        cyw43_arch_lwip_end();
    }

    if (!completed)
    {
        printf("[HTTP] Request to %s timed out\n", uri);
        return false;
    }

    if (response.result != HTTPC_RESULT_OK || response.status_code != 200 || response.overflow)
    {
        printf("[HTTP] Request to %s failed\n", uri);
        printf("HTTP status code: %lu\n", static_cast<unsigned long>(response.status_code));
        printf("HTTP client result: %d\n", static_cast<int>(response.result));
        printf("lwIP error: %d - %s\n", static_cast<int>(response.error), lwip_strerr(response.error));
        printf("Received bytes: %zu\n", response.length);
        printf("Buffer overflow: %s\n", response.overflow ? "Yes" : "No");
        return false;
    }

    return true;
}

std::optional<std::vector<std::string>> get_desk_data()
{
    static HttpResponse response;

    if (!get_request(URI, response))
        return std::nullopt;

    return extract_ids(response.body);
}

std::optional<std::vector<SavedPosition>> get_saved_positions()
{
    static HttpResponse response;
    const std::string uri = std::string(URI) + "saved-positions";

    if (!get_request(uri.c_str(), response))
        return std::nullopt;

    return extract_saved_positions(response.body);
}

err_t set_desk_height(const std::string& desk_id, int height_mm)
{
    // Construct the endpoint dynamically.
    std::string uri = URI + desk_id + "/position";

    // Construct the JSON request body.
    std::string body = "{\"position_mm\": " +
                       std::to_string(height_mm) + "}";

    return make_put_request(
        SERVER_IP,
        PORT,
        uri.c_str(),
        body.c_str()
    );
}
