#pragma once
#include <WebServer.h>
class Web;
class SomfyShadeController;
void registerGenericRF(WebServer &apiServer, Web &webServer, SomfyShadeController &somfy, char *buffer, size_t bufferSize);
