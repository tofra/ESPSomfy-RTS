# GenericRF v1
Based on ESPSomfy-RTS v2.4.6 and the working RF v2 patches.
GenericRF.cpp owns pulse capture, filtering and 24-bit PWM transmission.
GenericRFWeb.cpp registers the four authenticated REST routes.
Somfy.cpp retains radio ownership, frequency restoration and interrupt lifecycle.
POST /rf/send?code=61C408 accepts exactly six hex digits, four repeats.
POST /rf/learn captures for up to five seconds; GET /rf/status returns pulses;
POST /rf/stop stops capture. No persistent configuration changes.
Upgrade by porting the small Somfy.cpp/Somfy.h/Web.cpp hooks to the new upstream
release, retaining the module files. Build and test Somfy and RF before OTA.
The 40-bit transmitter is intentionally removed. Raw capture remains generic.
