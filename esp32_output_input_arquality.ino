#include <WebServer.h>
#include <WiFi.h>
#include <esp32cam.h>

const char* AP_SSID = "ESP32-Cam-Hotspot";
const char* AP_PASS = "12345678";

int GREEN_LED = 14;
int RED_LED = 13;
int YELLOW_LED = 15;
int AIR_QUALITY = 12;//32; // MQ-135 sensor analog pin12

String switch_data = "0";

WebServer server(80);

// Camera resolution
static auto hiRes = esp32cam::Resolution::find(800, 600);

// -------------------------------------------------
//   STREAM FUNCTION
// -------------------------------------------------
void serveStream() 
{
  auto frame = esp32cam::Camera.capture();
  if (!frame) {
    Serial.println("ERROR: CAMERA CAPTURE FAILED");
    server.send(503, "", "");
    return;
  }

  Serial.printf("FRAME OK: %dx%d  %d bytes\n",
                frame->getWidth(),
                frame->getHeight(),
                (int)frame->size());

  server.setContentLength(frame->size());
  server.sendHeader("X-switch_data", switch_data);
  server.send(200, "image/jpeg");

  WiFiClient client = server.client();
  frame->writeTo(client);
}

// -------------------------------------------------
//   AIR READ API (ANALOG MQ-135 SENSOR)
// -------------------------------------------------
void handleAirRead() 
{
  int AIR = digitalRead(AIR_QUALITY);          // Analog read from MQ-135
  switch_data = String(AIR);                  // Convert to string

  Serial.print("AIR QUALITY READ (analog): ");
  Serial.println(switch_data);

  server.send(200, "text/plain", switch_data);
}

// -------------------------------------------------
//   LED CONTROL API
// -------------------------------------------------
void handleLED() 
{
  if (!server.hasArg("led") || !server.hasArg("state")) {
    Serial.println("LED COMMAND ERROR: Missing args");
    server.send(400, "text/plain", "Missing args");
    return;
  }

  String led = server.arg("led");
  String state = server.arg("state");

  int pin = -1;
  if (led == "green")  pin = GREEN_LED;
  if (led == "red")    pin = RED_LED;
  if (led == "yellow") pin = YELLOW_LED;

  if (pin != -1) {
    digitalWrite(pin, state == "on" ? HIGH : LOW);
    Serial.print("LED CHANGE → ");
    Serial.print(led);
    Serial.print(" : ");
    Serial.println(state);
  } else {
    Serial.println("ERROR: Unknown LED name");
  }

  server.send(200, "text/plain", "OK");
}

// -------------------------------------------------
//   SETUP
// -------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("BOOTING...");

  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(AIR_QUALITY, INPUT); // Analog pin automatically configured

  // -------- CAMERA CONFIG ----------------
  esp32cam::Config cfg;
  cfg.setPins(esp32cam::pins::AiThinker);
  cfg.setResolution(hiRes);
  cfg.setBufferCount(2);
  cfg.setJpeg(80);

  bool ok = esp32cam::Camera.begin(cfg);
  Serial.println(ok ? "CAMERA OK" : "CAMERA FAIL");

  // -------- ACCESS POINT ------------------
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);

  Serial.println("HOTSPOT READY");
  Serial.print("SSID: ");
  Serial.println(AP_SSID);
  Serial.print("PASSWORD: ");
  Serial.println(AP_PASS);
  Serial.print("IP: ");
  Serial.println(WiFi.softAPIP());

  // -------- SERVER ROUTES ------------------
  server.on("/stream", HTTP_GET, serveStream);
  server.on("/air", HTTP_GET, handleAirRead);
  server.on("/led", HTTP_GET, handleLED);

  server.begin();

  Serial.println("SERVER STARTED");
}

// -------------------------------------------------
//   LOOP
// -------------------------------------------------
void loop() {
  server.handleClient();
}




// #include <WebServer.h>
// #include <WiFi.h>
// #include <esp32cam.h>

// const char* AP_SSID = "ESP32-Cam-Hotspot";
// const char* AP_PASS = "12345678";

// int GREEN_LED = 14;
// int RED_LED = 13;
// int YELLOW_LED = 15;
// int AIR_QUALITY = 12;

// String switch_data = "0";

// WebServer server(80);

// // Camera resolution
// static auto hiRes = esp32cam::Resolution::find(800, 600);

// // -------------------------------------------------
// //   STREAM FUNCTION
// // -------------------------------------------------
// void serveStream() 
// {
//   auto frame = esp32cam::Camera.capture();
//   if (!frame) {
//     Serial.println("ERROR: CAMERA CAPTURE FAILED");
//     server.send(503, "", "");
//     return;
//   }

//   // Serial.printf("FRAME OK: %dx%d  %d bytes\n",
//   //               frame->getWidth(),
//   //               frame->getHeight(),
//   //               (int)frame->size());

//   server.setContentLength(frame->size());
//   server.sendHeader("X-switch_data", switch_data);
//   server.send(200, "image/jpeg");

//   WiFiClient client = server.client();
//   frame->writeTo(client);
// }

// // -------------------------------------------------
// //   AIR READ API
// // -------------------------------------------------
// void handleAirRead() 
// {
//   int AIR = analogRead(AIR_QUALITY);
//   switch_data = String(AIR);

//   Serial.print("AIR QUALITY READ: ");
//   Serial.println(switch_data);

//   server.send(200, "text/plain", switch_data);
// }

// // -------------------------------------------------
// //   LED CONTROL API
// // -------------------------------------------------
// void handleLED() 
// {
//   if (!server.hasArg("led") || !server.hasArg("state")) {
//     Serial.println("LED COMMAND ERROR: Missing args");
//     server.send(400, "text/plain", "Missing args");
//     return;
//   }

//   String led = server.arg("led");
//   String state = server.arg("state");

//   int pin = -1;
//   if (led == "green")  pin = GREEN_LED;
//   if (led == "red")    pin = RED_LED;
//   if (led == "yellow") pin = YELLOW_LED;

//   if (pin != -1) {
//     digitalWrite(pin, state == "on" ? HIGH : LOW);
//     Serial.print("LED CHANGE → ");
//     Serial.print(led);
//     Serial.print(" : ");
//     Serial.println(state);
//   } else {
//     Serial.println("ERROR: Unknown LED name");
//   }

//   server.send(200, "text/plain", "OK");
// }

// // -------------------------------------------------
// //   SETUP
// // -------------------------------------------------
// void setup() {
//   Serial.begin(115200);
//   delay(500);

//   Serial.println("BOOTING...");

//   pinMode(GREEN_LED, OUTPUT);
//   pinMode(RED_LED, OUTPUT);
//   pinMode(YELLOW_LED, OUTPUT);
//   pinMode(AIR_QUALITY, INPUT);

//   // -------- CAMERA CONFIG ----------------
//   esp32cam::Config cfg;
//   cfg.setPins(esp32cam::pins::AiThinker);
//   cfg.setResolution(hiRes);
//   cfg.setBufferCount(2);
//   cfg.setJpeg(80);

//   bool ok = esp32cam::Camera.begin(cfg);
//   Serial.println(ok ? "CAMERA OK" : "CAMERA FAIL");

//   // -------- ACCESS POINT ------------------
//   WiFi.mode(WIFI_AP);
//   WiFi.softAP(AP_SSID, AP_PASS);

//   Serial.println("HOTSPOT READY");
//   Serial.print("SSID: ");
//   Serial.println(AP_SSID);
//   Serial.print("PASSWORD: ");
//   Serial.println(AP_PASS);
//   Serial.print("IP: ");
//   Serial.println(WiFi.softAPIP());

//   // -------- SERVER ROUTES ------------------
//   server.on("/stream", HTTP_GET, serveStream);
//   server.on("/air", HTTP_GET, handleAirRead);
//   server.on("/led", HTTP_GET, handleLED);

//   server.begin();

//   Serial.println("SERVER STARTED");
// }

// // -------------------------------------------------
// //   LOOP
// // -------------------------------------------------
// void loop() {
//   server.handleClient();
// }
