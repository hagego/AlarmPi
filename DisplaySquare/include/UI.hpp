#ifndef UI_HPP
#define UI_HPP

#include <Arduino_GFX_Library.h>
#include <PubSubClient.h>

/**
 * AlarmPi Display
 * UI functions
 */
class UI {
  public:

    // screen types
    enum ScreenType {
      NONE,
      MAIN,
      ALARM
    };

    // constructor
    UI(Arduino_RGB_Display *gfx,PubSubClient& mqttClient)
      : gfx(gfx), mqttClient(mqttClient), nextAlarmDay(' '), nextAlarmHour(99), nextAlarmMinute(99) {}

    // sets next alarm time
    void setNextAlarmTime(char day, u_int8_t alarm_h, u_int8_t alarm_m);

    // creates (x,y=0) or handles touch events on the main screen
    void handleMainScreen(uint16_t touchX, uint16_t touchY);

    // creates (x,y=0) or handles touch events on the alarm screen
    void handleAlarmScreen(uint16_t touchX, uint16_t touchY);

    // updates time on the main screen
    void updateTime(u_int8_t time_h, u_int8_t time_m);

    // updates the alarm time on main and alarm screen
    void updateAlarmTime();

  private:

    ScreenType currentScreen = NONE;

    constexpr static u_int16_t SCREEN_WIDTH  = 480;
    constexpr static u_int16_t SCREEN_HEIGHT = 480;

    // Draws a button; text must fit inside the button on a single line.
    void createButton(int16_t x, int16_t y, int16_t width, int16_t height, const char *text, bool active=false, bool selected=false);

    Arduino_RGB_Display *gfx;
    PubSubClient& mqttClient;

    // next active alarm time
    char nextAlarmDay;            // h:today m:tomorrow or ' ' for none
    u_int8_t nextAlarmHour;       // 0-23, or 99 for none
    u_int8_t nextAlarmMinute;     // 0-59, or 99 for none

    // currently selected hour and minute button index for the alarm being set
    int8_t selectedAlarmHourIndex   = -1;
    int8_t selectedAlarmMinuteIndex = -1;
};

#endif // UI_HPP