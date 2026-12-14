// definition of MQTT related constants

#include "mqtt.h"

// MQTT client name
const char* mqttClientName = "alarmpidisplay";

// topics to publish
const char* mqttTopicPublishConnected               = MQTT_PREFIX_DISPLAY "connected";                   // published after connect
const char* mqttTopicPublishAlive                   = MQTT_PREFIX_DISPLAY "alive";                       // published periodically as alive signal
const char* mqttTopicPublishButtonLightOn           = MQTT_PREFIX_DISPLAY "buttonLightOn";               // published when light on button is pushed
const char* mqttTopicPublishButtonLightOff          = MQTT_PREFIX_DISPLAY "buttonLightOff";              // published when light on button is pushed
const char* mqttTopicPublishButtonVentilatorOn      = MQTT_PREFIX_DISPLAY "buttonVentilatorOn";          // published when ventilator on button is pushed
const char* mqttTopicPublishButtonVentilatorOff     = MQTT_PREFIX_DISPLAY "buttonVentilatorOff";         // published when ventilator off button is pushed

const char* mqttTopicPublishSkipAlarm               = MQTT_PREFIX_DAEMON  "skipAlarm";                   // published to skip the next alarm
const char* mqttTopicPublishSetAlarm                = MQTT_PREFIX_DAEMON  "setAlarm";                    // published to set a new alarm time

// topics to subscribe
const char* mqttTopicSubscribeSecondsSinceMidnight  = MQTT_PREFIX_DISPLAY "secondsSinceMidnight";   // sets the local time (integer, seconds since midnight)
const char* mqttTopicSubscribeTemperature           = MQTT_PREFIX_DISPLAY "temperature";            // sets the temperature (integer, degree celcious)
const char* mqttTopicSubscribeBacklight             = MQTT_PREFIX_DISPLAY "backlight";              // sets the backlight brightness in percent
const char* mqttTopicSubscribeLight                 = MQTT_PREFIX_DISPLAY "light";                  // sets the status of the light (on/off)
const char* mqttTopicSubscribeNextAlarm             = MQTT_PREFIX_DISPLAY "nextAlarmTime";          // sets the next alarm display (string)
const char* mqttTopicSubscribeWasteCollection       = MQTT_PREFIX_DISPLAY "wasteCollection";        // sets the waste collection display (string)

