#include "stdio.h"
#include <iostream>
#include <cstring>
#include "lwip/tcp.h"
#include "pico/cyw43_arch.h"
#include "lwip/apps/http_client.h"
#include "api-service.h"


static err_t http_recv(void* arg, struct altcp_pcb* pcb, struct pbuf* p, err_t err)
{
    if (p == nullptr)
        return ERR_OK;

    auto* response = static_cast<HttpResponse*>(arg);

    for (struct pbuf* current = p;
         current != nullptr;
         current = current->next)
    {
        // Prevent writing outside the buffer.
        if (response->length + current->len
            >= sizeof(response->body))
        {
            response->overflow = true;
        }

        if (!response->overflow)
        {
            // Append the received data to the buffer.
            memcpy(
                response->body + response->length,
                current->payload,
                current->len
            );

            response->length += current->len;

            // Terminate the string.
            response->body[response->length] = '\0';
        }
    }

    // Inform TCP that the received data has been consumed.
    altcp_recved(pcb, p->tot_len);

    pbuf_free(p);

    return ERR_OK;
}

static void http_result(void* arg, httpc_result_t result, u32_t rx_content_len, u32_t status_code, err_t err)
{
    auto* response = static_cast<HttpResponse*>(arg);

    response->status_code = status_code;
    response->result = result;
    response->error = err;
    response->completed = true;
}


err_t make_get_request(const char *server_name, int port, const char *uri, HttpResponse& response)
{    
    static const httpc_connection_t settings = []
    {
        httpc_connection_t config = {};
        config.result_fn = http_result;
        return config;
    }();

    response = HttpResponse{};

    cyw43_arch_lwip_begin();

    err_t result = httpc_get_file_dns(
        server_name,
        port,
        uri,
        &settings,
        http_recv,
        &response,
        nullptr
    );

    cyw43_arch_lwip_end();

    return result;
}

err_t make_put_request(const char* server_name, int port, const char* uri, const char* body)
{
    static char request[1024];
    static volatile bool busy = false;

    ip_addr_t address;

    if (!ipaddr_aton(server_name, &address))
        return ERR_ARG;

    // Wait up to 5 s for the previous PUT request to finish.
    for (int waited_ms = 0; busy && waited_ms < 5000; waited_ms += 10)
        sleep_ms(10);

    cyw43_arch_lwip_begin();

    if (busy)
    {
        cyw43_arch_lwip_end();
        return ERR_INPROGRESS;
    }

    int length = snprintf(request, sizeof(request),
        "PUT %s HTTP/1.1\r\n"
        "Host: %s:%d\r\n"
        "Content-Type: application/json\r\n"
        "X-Desk-Client: pico\r\n" // so the backend doesn't save the knob's height as the user's saved height
        "Content-Length: %zu\r\n"
        "Connection: close\r\n"
        "\r\n"
        "%s",
        uri, server_name, port, strlen(body), body
    );

    if (length < 0 || length >= sizeof(request))
    {
        cyw43_arch_lwip_end();
        return ERR_BUF;
    }

    struct tcp_pcb* pcb = tcp_new();

    if (pcb == nullptr)
    {
        cyw43_arch_lwip_end();
        return ERR_MEM;
    }

    busy = true;

    // Handle connection errors
    tcp_err(pcb, [](void*, err_t err)
    {
        busy = false;
        printf("PUT error: %d\n", (int)err);
    });

    // Receive and print the HTTP response
    tcp_recv(pcb, [](void*, struct tcp_pcb* pcb,
                     struct pbuf* p, err_t err) -> err_t
    {
        if (p == nullptr)
        {
            busy = false;
            tcp_err(pcb, nullptr);

            if (tcp_close(pcb) != ERR_OK)
            {
                tcp_abort(pcb);
                return ERR_ABRT;
            }

            return ERR_OK;
        }

        for (auto* current = p; current; current = current->next)
        {
            printf("%.*s", (int)current->len,
                   (char*)current->payload);
        }

        tcp_recved(pcb, p->tot_len);
        pbuf_free(p);

        return ERR_OK;
    });

    // Connect and send the request
    err_t result = tcp_connect(pcb, &address, port,[](void*, struct tcp_pcb* pcb, err_t err) -> err_t
        {
            if (err == ERR_OK)
                err = tcp_write(pcb, request, strlen(request),
                                TCP_WRITE_FLAG_COPY);

            if (err == ERR_OK)
                err = tcp_output(pcb);

            if (err != ERR_OK)
            {
                tcp_abort(pcb);
                return ERR_ABRT;
            }

            return ERR_OK;
        }
    );

    if (result != ERR_OK)
    {
        busy = false;
        tcp_abort(pcb);
    }

    cyw43_arch_lwip_end();

    return result;
}