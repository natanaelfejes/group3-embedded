#include "lwip/apps/http_client.h"
#include <cstddef>
#include "lwip/apps/http_client.h"

#pragma once

struct HttpResponse
{
    char body[4096] = {};
    size_t length = 0;

    bool completed = false;
    bool overflow = false;

    uint32_t status_code = 0;
    httpc_result_t result;
    err_t error = ERR_OK;
};

err_t make_get_request(const char *server_name, int port, const char *uri, HttpResponse& response);

err_t make_put_request(const char* server_name, int port, const char* uri, const char* body);