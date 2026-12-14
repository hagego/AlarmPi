#ifndef __mqtt_h__
#define __mqtt_h__

// definition of MQTT related constants

// MQTT client name
extern const char* mqttClientName;

// MQTT topics
#define MQTT_PREFIX_DISPLAY "alarmpi/display/"
#define MQTT_PREFIX_DAEMON  "alarmpi/daemon/"


// topics to publish
extern const char* mqttTopicPublishConnected;                   // published after connect
extern const char* mqttTopicPublishAlive;                       // published periodically as alive signal
extern const char* mqttTopicPublishButtonLightOn;               // published when light on button is pushed
extern const char* mqttTopicPublishButtonLightOff;              // published when light on button is pushed
extern const char* mqttTopicPublishButtonVentilatorOn;          // published when ventilator on button is pushed
extern const char* mqttTopicPublishButtonVentilatorOff;         // published when ventilator off button is pushed
extern const char* mqttTopicPublishSkipAlarm;                   // published to skip the next alarm
extern const char* mqttTopicPublishSetAlarm;                    // published to set a new alarm time

// topics to subscribe
extern const char* mqttTopicSubscribeSecondsSinceMidnight;      // sets the local time (integer, seconds since midnight)
extern const char* mqttTopicSubscribeTemperature;               // sets the temperature (integer, degree celcious)
extern const char* mqttTopicSubscribeNextAlarm;                 // sets the next alarm display (integer, seconds since midnight)
extern const char* mqttTopicSubscribeWasteCollection;           // sets the waste collection display (string)

#endif // __mqtt_h__