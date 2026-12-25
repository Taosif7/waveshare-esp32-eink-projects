#pragma once

#include <IPAddress.h>
#include <stddef.h>
#include <stdint.h>

using WebMsgHandler = void (*)(const char *msg, size_t len);

bool web_begin();
void web_loop();
void web_broadcast(const char *message);
void web_set_handler(WebMsgHandler handler);
IPAddress web_ip();
bool web_has_client();
