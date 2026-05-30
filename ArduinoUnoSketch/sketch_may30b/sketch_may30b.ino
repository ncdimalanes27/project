#include "esp_camera.h"
#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>

// Camera pin definition for AI Thinker module
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27

#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

// Simulation Button (Connect a button to GPIO 13 and GND)
#define BUTTON_PIN 13 

WebServer server(80);
String appIP = ""; // Dito mase-save ang IP ng phone mo

static const char* apSSID = "ESP32_SETUP";
static const char* apPassword = "12345678";

// Function para mag-send ng alert sa Mobile App
void sendFallAlert() {
  if (appIP == "") {
    Serial.println("App IP not set. Connect via app first.");
    return;
  }
  
  HTTPClient http;
  String serverPath = "http://" + appIP + ":8080/fall";
  
  Serial.print("Sending alert to: ");
  Serial.println(serverPath);
  
  http.begin(serverPath);
  int httpResponseCode = http.GET();
  
  if (httpResponseCode > 0) {
    Serial.printf("Alert sent! Response code: %d\n", httpResponseCode);
  } else {
    Serial.printf("Error occurred while sending alert: %d\n", httpResponseCode);
  }
  http.end();
}

void handleRoot() {
  String html = "<html><head><title>ESP32 Camera</title></head><body>"
                "<h2>ESP32 Camera is running</h2>"
                "<p>Stream: <a href='/stream'>/stream</a></p>"
                "<p>WiFi provisioning POST: /wifi</p>"
                "<button onclick=\"fetch('/test_alert')\">Test Alert to App</button>"
                "</body></html>";
  server.send(200, "text/html", html);
}

void handleWifiConfig() {
  if (server.method() != HTTP_POST) {
    server.send(405, "application/json", "{\"success\":false,\"msg\":\"Method not allowed\"}");
    return;
  }

  if (!server.hasArg("ssid") || !server.hasArg("password")) {
    server.send(400, "application/json", "{\"success\":false,\"msg\":\"missing ssid/password\"}");
    return;
  }

  String ssid = server.arg("ssid");
  String password = server.arg("password");
  
  // Kunin ang IP ng phone na nag-send ng request
  appIP = server.client().remoteIP().toString();

  Serial.printf("Received WiFi credentials: %s\n", ssid.c_str());
  Serial.printf("Mobile App IP registered: %s\n", appIP.c_str());
  
  server.send(200, "application/json", "{\"success\":true,\"msg\":\"connecting\"}");

  delay(1000);
  WiFi.mode(WIFI_AP_STA);
  WiFi.begin(ssid.c_str(), password.c_str());
}

void streamCamera() {
  WiFiClient client = server.client();
  String response = "HTTP/1.1 200 OK\r\n";
  response += "Content-Type: multipart/x-mixed-replace; boundary=frame\r\n\r\n";
  server.sendContent(response);

  while (true) {
    camera_fb_t * fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("Camera capture failed");
      return;
    }

    response = "--frame\r\n";
    response += "Content-Type: image/jpeg\r\n";
    response += "Content-Length: " + String(fb->len) + "\r\n\r\n";
    server.sendContent(response);
    client.write(fb->buf, fb->len);
    server.sendContent("\r\n");
    esp_camera_fb_return(fb);

    if (!client.connected()) break;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // Camera Setup
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size = FRAMESIZE_VGA;
  config.jpeg_quality = 12;
  config.fb_count = 2;

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed. Restarting...");
    delay(5000);
    ESP.restart();
  }

  // WiFi Setup
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(apSSID, apPassword);
  
  server.on("/", HTTP_GET, handleRoot);
  server.on("/wifi", HTTP_POST, handleWifiConfig);
  server.on("/stream", HTTP_GET, streamCamera);
  server.on("/test_alert", HTTP_GET, [](){
    sendFallAlert();
    server.send(200, "text/plain", "Alert sent to App");
  });
  
  server.begin();
  Serial.println("ESP32-CAM Ready.");
}

void loop() {
  server.handleClient();

  // Simulation: Kapag pinindot ang button, mag-sesend ng alert
  if (digitalRead(BUTTON_PIN) == LOW) {
    sendFallAlert();
    delay(2000); // Iwas double trigger
  }
}