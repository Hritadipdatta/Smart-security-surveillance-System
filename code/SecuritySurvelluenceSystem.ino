#define BLYNK_TEMPLATE_ID "TMPL3L1WdChtc"
#define BLYNK_TEMPLATE_NAME "camera"
#define BLYNK_AUTH_TOKEN "Wz6wcFnkORNIXwsORRuoWBYTWQ-23N2l"

#define BLYNK_PRINT Serial

#include "esp32cam.h"
#include "OV2640.h"
#include <WiFi.h>
#include <WebServer.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>  

// Select camera model
#define CAMERA_MODEL_AI_THINKER
#include "camera_pins.h"



// WiFi and Blynk settings
#define SSID1 "HiBro"
#define PWD1 "66666666"
#define PIR_SENSOR 14  // Define PIR sensor pin here
#define BUZZER_PIN 12  // Define buzzer pin here

char auth[] = BLYNK_AUTH_TOKEN;

OV2640 cam;
WebServer server(80);

const char HEADER[] = "HTTP/1.1 200 OK\r\n" \
                      "Access-Control-Allow-Origin: *\r\n" \
                      "Content-Type: multipart/x-mixed-replace; boundary=123456789000000000000987654321\r\n";
const char BOUNDARY[] = "\r\n--123456789000000000000987654321\r\n";
const char CTNTTYPE[] = "Content-Type: image/jpeg\r\nContent-Length: ";
const int hdrLen = strlen(HEADER);
const int bdrLen = strlen(BOUNDARY);
const int cntLen = strlen(CTNTTYPE);
BlynkTimer timer;
int flag = 0;

void notifyOnTheft() // Notification
{
  int isTheftAlert = digitalRead(PIR_SENSOR);
  Serial.println(isTheftAlert);
  if (isTheftAlert == 1) {
    Serial.println("Theft Alert in Home");
    Blynk.logEvent("motion_detected", "Motion detected");

    digitalWrite(BUZZER_PIN, HIGH);  // Turn on the buzzer
    delay(500);                      // Buzz for 0.5 seconds
    digitalWrite(BUZZER_PIN, LOW);   // Turn off the buzzer

    flag = 1;
  } else if (isTheftAlert == 0) {
    flag = 0;
  }
}

void handle_jpg_stream(void) {
  char buf[32];
  int s;

  WiFiClient client = server.client();
  client.write(HEADER, hdrLen);
  client.write(BOUNDARY, bdrLen);

  while (true) {
    if (!client.connected()) break;
    cam.run();
    s = cam.getSize();
    client.write(CTNTTYPE, cntLen);
    sprintf(buf, "%d\r\n\r\n", s);
    client.write(buf, strlen(buf));
    client.write((char *)cam.getfb(), s);
    client.write(BOUNDARY, bdrLen);
  }
}

const char JHEADER[] = "HTTP/1.1 200 OK\r\n" \
                       "Content-disposition: inline; filename=capture.jpg\r\n" \
                       "Content-type: image/jpeg\r\n\r\n";
const int jhdLen = strlen(JHEADER);

void handle_jpg(void) {
  WiFiClient client = server.client();
  if (!client.connected()) return;
  cam.run();
  client.write(JHEADER, jhdLen);
  client.write((char *)cam.getfb(), cam.getSize());
}

void handleNotFound() {
  String message = "Server is running!\n\n";
  message += "URI: ";
  message += server.uri();
  message += "\nMethod: ";
  message += (server.method() == HTTP_GET) ? "GET" : "POST";
  message += "\nArguments: ";
  message += server.args();
  message += "\n";
  server.send(200, "text / plain", message);
}

void setup() {
  pinMode(PIR_SENSOR, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);  // Set buzzer pin as output
  digitalWrite(BUZZER_PIN, LOW);  // Ensure buzzer is off initially
  
  Serial.begin(115200);

  // Blynk setup
  Blynk.begin(auth, SSID1, PWD1);
  timer.setInterval(1000L, notifyOnTheft);

  // Camera configuration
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

  // Frame parameters
  config.frame_size = FRAMESIZE_QVGA;
  config.jpeg_quality = 12;
  config.fb_count = 2;

  cam.init(config);

  // WiFi setup
  IPAddress ip;
  WiFi.mode(WIFI_STA);
  WiFi.begin(SSID1, PWD1);
  while (WiFi.status() != WL_CONNECTED) {
    delay(200);
    Serial.print(F("."));
  }
  ip = WiFi.localIP();
  Serial.println(F("WiFi connected"));
  Serial.println("");
  Serial.println(ip);

  // Stream Link
  String streamLink = "http://" + ip.toString() + "/mjpeg/1";
  Serial.print("Stream Link: ");
  Serial.println(streamLink);

  // Send stream link to Blynk virtual pin V4 as a string
  Blynk.virtualWrite(V4, streamLink);  // Send stream link to virtual pin V4
  
  // Initialize server routes
  server.on("/mjpeg/1", HTTP_GET, handle_jpg_stream);
  server.on("/jpg", HTTP_GET, handle_jpg);
  server.onNotFound(handleNotFound);
  server.begin();
}

void loop() {
  server.handleClient();
  Blynk.run();
  timer.run();
}
