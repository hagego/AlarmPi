#include <Wire.h>
#include <Arduino.h>
#include <ArduinoOTA.h>
#include <U8g2lib.h>
#include "Arduino_GFX.h"
#include "TouchDrvGT911.hpp"
#include <SPI.h>
#include "WS_CH32_IO.h"
#include "HWCDC.h"
#include <BH1750.h>
#include <WiFi.h>
#include <PubSubClient.h>

#include "mqtt.h"
#include "UI.hpp"

// include WLAN authentification information
#include "WifiInfo.h"

#ifndef WIFI_SSID
#define WIFI_SSID "my_ssid"
#define WIFI_PSK  "my_psk"
#endif

//
// global objects
//

// luminance values
constexpr uint8_t LUMINANCE_DARK   = 230;
constexpr uint8_t LUMINANCE_MEDIUM = 200;
constexpr uint8_t LUMINANCE_HIGH   = 100; 

// MQTT broker IP address
const char* mqtt_server = "192.168.178.27";

// WiFi and MQTT clients
WiFiClient               wifiClient;
PubSubClient             mqttClient(wifiClient);
char                     mqttFullClientName[64];
char                     buffer[128];

// time of day separated into hours, minutes, seconds
uint8_t time_h=0,
        time_m=0,
        time_s=0;

HWCDC USBSerial;

TouchDrvGT911 GT911;
int16_t x[5], y[5];
uint8_t gt911_i2c_addr = 0;
bool gt911_available = false;

Arduino_DataBus *bus = new Arduino_SWSPI(
    GFX_NOT_DEFINED /* DC */, 42 /* CS */,
    2 /* SCK */, 1 /* MOSI */, GFX_NOT_DEFINED /* MISO */);

Arduino_ESP32RGBPanel *rgbpanel = new Arduino_ESP32RGBPanel(
    40 /* DE */, 39 /* VSYNC */, 38 /* HSYNC */, 41 /* PCLK */,
    46 /* R0 */, 3 /* R1 */, 8 /* R2 */, 18 /* R3 */, 17 /* R4 */,
    14 /* G0 */, 13 /* G1 */, 12 /* G2 */, 11 /* G3 */, 10 /* G4 */, 9 /* G5 */,
    5 /* B0 */, 45 /* B1 */, 48 /* B2 */, 47 /* B3 */, 21 /* B4 */,
    1 /* hsync_polarity */, 10 /* hsync_front_porch */, 8 /* hsync_pulse_width */, 50 /* hsync_back_porch */,
    1 /* vsync_polarity */, 10 /* vsync_front_porch */, 8 /* vsync_pulse_width */, 20 /* vsync_back_porch */,
         0,  GFX_NOT_DEFINED,  false,
       0,  0, 480*10 /*bounce_buffer_size_px */);
Arduino_RGB_Display *gfx = new Arduino_RGB_Display(
    480 /* width */, 480 /* height */, rgbpanel, 0 /* no rotation */, true /* auto_flush */,
    bus, GFX_NOT_DEFINED /* RST */, st7701_type1_init_operations, sizeof(st7701_type1_init_operations));

// BH1750 light sensor initialization
BH1750 lightMeter(0x23);

// UI object
UI ui(gfx,mqttClient);

void i2c_scan() {
  USBSerial.println("Scanning I2C bus...");
  byte error, address;
  int nDevices = 0;

  for (address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    error = Wire.endTransmission();

    if (error == 0) {
      USBSerial.print("I2C device found at address 0x");
      if (address < 16) {
        USBSerial.print("0");
      }
      USBSerial.println(address, HEX);
      nDevices++;
      
      if (address == GT911_SLAVE_ADDRESS_L || address == GT911_SLAVE_ADDRESS_H) {
        gt911_i2c_addr = address;
        USBSerial.print("Found GT911 candidate address: 0x");
        USBSerial.println(address, HEX);
      }
    } else if (error == 4) {
    }
  }

  if (nDevices == 0) {
    USBSerial.println("No I2C devices found");
  } else {
    USBSerial.println("I2C scan completed");
  }
}

bool init_gt911_with_probe(int sda_pin, int scl_pin) {
  Wire.begin(sda_pin, scl_pin);
  delay(100);
  
  i2c_scan();
  
  if (gt911_i2c_addr == 0) {
    USBSerial.println("GT911 not found in I2C scan");
    return false;
  }
  
  GT911.setPins(-1, -1);
  if (GT911.begin(Wire, gt911_i2c_addr, sda_pin, scl_pin)) {
    USBSerial.print("GT911 initialized successfully at address 0x");
    USBSerial.println(gt911_i2c_addr, HEX);
    return true;
  } else {
    USBSerial.print("Failed to initialize GT911 at address 0x");
    USBSerial.println(gt911_i2c_addr, HEX);
    return false;
  }
}

// MQTT callback function
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  USBSerial.printf("MQTT Message arrived [%s] length=%d value=",topic,length);
  for (int i = 0; i < length; i++) {
    USBSerial.print((char)payload[i]);
  }
  USBSerial.println();

  char payloadString[length+1];
  strncpy(payloadString,(char*)payload,length);
  payloadString[length] = 0;
    
  if(strcmp(topic,mqttTopicSubscribeSecondsSinceMidnight)==0) {
    uint32_t secondsSinceMidnight = atol(payloadString);
    USBSerial.printf("received seconds since midnight: %ld\n",secondsSinceMidnight);

    // send old time as alive signal as response
    sprintf(buffer,"%ld",time_h*3600UL+time_m*60UL+time_s);
    USBSerial.println("sending alive ping");
    mqttClient.publish(mqttTopicPublishAlive, buffer);

    if(secondsSinceMidnight>86400) {
      secondsSinceMidnight = 86400;
    }
    time_h = secondsSinceMidnight/3600;
    time_m = (secondsSinceMidnight-time_h*3600)/60;
    time_s = (secondsSinceMidnight-time_h*3600-time_m*60);
    ui.updateTime(time_h,time_m);
  }

  if(strcmp(topic,mqttTopicSubscribeNextAlarm)==0) {
    if(length==0 || strncmp(payloadString,"none",4)==0) {
      ui.setNextAlarmTime(' ', 99, 99);
      ui.updateAlarmTime();
      return;
    }

    // parse next alarm time from string (HH:MM)
    int offset = 0;
    int hour   = 0;
    int minute = 0;
    char day   = ' ';

    if(strncmp(payloadString,"today",4)==0) {
      offset = 5; // skip "today" and the following space if present
      day = 'h';  // today
    }
    if(strncmp(payloadString,"tomorrow",4)==0) {
      offset = 9; // skip "tomorrow" and the following space if present
      day = 'm';  // tomorrow
    }

    if (sscanf(payloadString+offset, "%d:%d", &hour, &minute) == 2) {
      ui.setNextAlarmTime(day,hour, minute);
      ui.updateAlarmTime();
    }

    return;
  }

  if(strcmp(topic,mqttTopicSubscribeTemperature)==0) {
    int8_t temperature = atoi(payloadString);
    USBSerial.printf("received temperature: %d\n",temperature);
  //  ui.displayTemperature(temperature);

    return;
  }
}


void setup() {
  USBSerial.begin(115200);

  if (!WS_CH32_IO::begin(Wire, WS_CH32_IO::DEFAULT_I2C_SDA, WS_CH32_IO::DEFAULT_I2C_SCL,
                         WS_CH32_IO::DEFAULT_I2C_FREQ, &USBSerial)) {
    USBSerial.println("CH32V003 IO expander init failed");
  }

  // Initialize BH1750 light sensor
  if (lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE)) {
    USBSerial.println("BH1750 Advanced begin");
  } else {
    USBSerial.println("Error initialising BH1750");
  }


  // Connect to WiFi network
  WiFi.mode(WIFI_STA);
  WiFi.hostname("AlarmPiSquareDisplay");
  USBSerial.printf(F("Connecting to SID %s\n"), WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PSK);

  static int COUNTER_MAX = 100;
  int counter = 0;
  while (WiFi.status() != WL_CONNECTED && counter<COUNTER_MAX) {
    delay(200);
    USBSerial.print(".");
    counter++;
  }

  if(counter>=COUNTER_MAX) {
    USBSerial.println(F("Connection failed - restarting"));
    ESP.restart();
  }

  USBSerial.printf(F("\nConnected to WiFi, IP address=%s\n"), WiFi.localIP().toString().c_str());

  // connect to MQTT broker
  mqttClient.setServer(mqtt_server, 1883);
  mqttClient.setCallback(mqttCallback);
  
  sprintf(mqttFullClientName,"%s-%s",mqttClientName,WiFi.localIP().toString().c_str());
  USBSerial.printf("Attempting MQTT connection to broker at %s as client %s\n",mqtt_server,mqttFullClientName);
    
  // Attempt to connect
  if (mqttClient.connect(mqttFullClientName)) {
    USBSerial.printf("connected to MQTT broker at %s as client %s\n",mqtt_server,mqttFullClientName);

    // subscribe to topics
    mqttClient.subscribe(MQTT_PREFIX_DISPLAY "#");

    // Once connected, publish an announcement...
    mqttClient.publish(mqttTopicPublishConnected, buffer);
  }
  else {
    USBSerial.println(F("connection failed"));
  }

  // Initialize OTA updates
  ArduinoOTA.setHostname("alarmpi-display");
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.onError([](ota_error_t error) {
    USBSerial.printf("OTA error: %u\n", error);
  });
  ArduinoOTA.begin();


  WS_CH32_IO::setPwm(Wire,100); // 230

  gfx->begin();
  gfx->fillScreen(RGB565_BLACK);

  gt911_available = init_gt911_with_probe(15, 7);
  if (gt911_available) {
    USBSerial.println("GT911 found");
    GT911.setHomeButtonCallback([](void *user_data) {
      USBSerial.println("Home button pressed!");
    },
                                NULL);
    GT911.setMaxTouchPoint(1); // max is 5
  } else {
    USBSerial.println("GT911 not found; running in LCD-only mode for ESP32-S3-LCD-4.");

  }

  // Initialize the main screen
  ui.handleMainScreen(0, 0);
}

uint8_t loopCounter = 0;
uint8_t loopCounterDisplayOn = 0;

void loop() {
  ArduinoOTA.handle();

  if (!gt911_available) {
    delay(100);
    return;
  }

  // reconnect to WIFI if needed
  while (WiFi.status() != WL_CONNECTED){
    USBSerial.println("WIFI disconnected");
    WiFi.begin(WIFI_SSID, WIFI_PSK);
    uint8_t timeout = 60;
    while (timeout && (WiFi.status() != WL_CONNECTED)) {
      timeout--;
      delay(1000);
    }
    if(WiFi.status() == WL_CONNECTED) {
      USBSerial.println("WIFI reconnected");

      if (mqttClient.connect(mqttFullClientName)) {
        USBSerial.printf("reconnected in loop() to MQTT broker at %s as client %s",mqtt_server,mqttFullClientName);

        // subscribe to topics again
        mqttClient.subscribe(MQTT_PREFIX_DISPLAY "#");
        mqttClient.subscribe(MQTT_PREFIX_DAEMON "#");

        // Once connected, publish an announcement...
        mqttClient.publish(mqttTopicPublishConnected, buffer);
      }
    }
    else {
      USBSerial.println("WIFI reconnect failed. Rebooting...");
      // reboot
      ESP.restart();
    }
  }

  // check for MQTT messages
  if( !mqttClient.loop()) {
    ESP.restart();
  }


  loopCounter++;
  if(loopCounter>=10) {
    // 1 second passed
    loopCounter = 0;

    // adjust time
    time_s++;

    // decrement display-on counter if active
    if(loopCounterDisplayOn>0) {
      loopCounterDisplayOn--;
    }

    if(time_s>=60) {
      // new minute
      time_s=0;
      time_m++;

      USBSerial.printf("new minute start: %d\n", time_m);

      // check MQTT client state and feed watchdog if connected
      if(!mqttClient.connected()) {
        ESP.restart();
      }

      if(time_m>=60) {
        time_m=0;
        time_h++;
        if(time_h>=24) {
          time_h=0;
        }
      }
      ui.updateTime(time_h,time_m);

      
      if(loopCounterDisplayOn==0) {
        // check illuminance
        if (lightMeter.measurementReady()) {
          float lux = lightMeter.readLightLevel();
          USBSerial.printf("Luminance: %.1f lx\n", lux);

          if(lux>20) {
            WS_CH32_IO::setPwm(Wire,LUMINANCE_HIGH);
          }
          else {
            if(lux>5) {
              WS_CH32_IO::setPwm(Wire,LUMINANCE_MEDIUM);
            }
            else {
              WS_CH32_IO::setPwm(Wire,LUMINANCE_DARK);
            }
          }
        }
      }
    }
  }

  // sleep for 98ms
  delay(98);

  static bool wasPressed = false;

  TouchPoints touchPoints = GT911.getTouchPoints();
  bool isPressed = touchPoints.hasPoints();
  if (isPressed && !wasPressed) {
    // keep display on for 10s
    WS_CH32_IO::setPwm(Wire,LUMINANCE_HIGH);
    loopCounterDisplayOn = 100; // 10s assuming loop runs every 100ms

    for (int i = 0; i < touchPoints.getPointCount(); ++i) {
      int16_t touchX = touchPoints.getPoint(i).x;
      int16_t touchY = touchPoints.getPoint(i).y;

      switch (gfx->getRotation()) {
        case 0:
          break;
        case 1:
          touchX = touchPoints.getPoint(i).y;
          touchY = gfx->height() - touchPoints.getPoint(i).x;
          break;
        case 2:
          touchX = gfx->width() - touchPoints.getPoint(i).x;
          touchY = gfx->height() - touchPoints.getPoint(i).y;
          break;
        case 3:
          touchX = gfx->width() - touchPoints.getPoint(i).y;
          touchY = touchPoints.getPoint(i).x;
          break;
      }
      USBSerial.printf("touch detected X[%d]:%d Y[%d]:%d\n", i, touchPoints.getPoint(i).x, i, touchPoints.getPoint(i).y);

      ui.handleMainScreen(touchX, touchY);
      ui.handleAlarmScreen(touchX, touchY);
      ui.updateTime(time_h,time_m);
    }
  }
  wasPressed = isPressed;
}



