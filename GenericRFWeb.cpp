#include "GenericRFWeb.h"
#include "Web.h"
static const char _encoding_text[] = "text/plain";
static const char _encoding_json[] = "application/json";
void registerGenericRF(WebServer &apiServer, Web &webServer, SomfyShadeController &somfy, char *buffer, size_t bufferSize) {
  apiServer.on("/rf/send", HTTP_POST, [&apiServer, &webServer, &somfy, buffer, bufferSize]() {
    if(!webServer.isAuthenticated(apiServer, true)) { apiServer.send(401); return; }
    String code = apiServer.arg("code");
    uint32_t value = 0;
    if(code.length() != 6) { apiServer.send(400, _encoding_text, "expected 6 hex digits"); return; }
    for(unsigned int i = 0; i < code.length(); i++) {
      char c = code[i];
      int n = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
      if(n < 0) { apiServer.send(400, _encoding_text, "invalid hex"); return; }
      value = (value << 4) | n;
    }
    bool ok = somfy.transceiver.sendGenericRF(value, 4);
    apiServer.send(ok ? 200 : 409, _encoding_text, ok ? "sent" : "radio busy or unavailable");
  });
  apiServer.on("/rf/learn", HTTP_POST, [&apiServer, &webServer, &somfy, buffer, bufferSize]() {
    if(!webServer.isAuthenticated(apiServer, true)) { apiServer.send(401); return; }
    bool ok = somfy.transceiver.startRawCapture();
    apiServer.send(ok ? 200 : 409, _encoding_text, ok ? "listening" : "radio busy or unavailable");
  });
  apiServer.on("/rf/stop", HTTP_POST, [&apiServer, &webServer, &somfy, buffer, bufferSize]() {
    if(!webServer.isAuthenticated(apiServer, true)) { apiServer.send(401); return; }
    somfy.transceiver.stopRawCapture();
    apiServer.send(200, _encoding_text, "stopped");
  });
  apiServer.on("/rf/status", HTTP_GET, [&apiServer, &webServer, &somfy, buffer, bufferSize]() {
    if(!webServer.isAuthenticated(apiServer, true)) { apiServer.send(401); return; }
    if(somfy.transceiver.rawActive()) {
      apiServer.send(200, _encoding_json, "{\"active\":true}");
      return;
    }
    int32_t pulses[512];
    uint16_t count = somfy.transceiver.rawResult(pulses, 512);
    JsonResponse resp;
    resp.beginResponse(&apiServer, buffer, bufferSize);
    resp.beginObject();
    resp.addElem("active", false);
    resp.addElem("count", count);
    resp.beginArray("pulses");
    for(uint16_t i = 0; i < count; i++) resp.addElem(pulses[i]);
    resp.endArray();
    resp.endObject();
    resp.endResponse();
  });
}
