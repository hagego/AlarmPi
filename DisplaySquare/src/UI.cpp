#include <HWCDC.h>

#include "mqtt.h"
#include "UI.hpp"

extern HWCDC USBSerial;

constexpr static uint16_t TEXT_X             = 10;

constexpr static uint16_t TEXT_ALARM_Y       = 300;
constexpr static uint16_t TEXT_ALARM_HEIGHT  = 100;

// fonts used
extern "C" {
    const uint8_t *FONT_TIME   = u8g2_font_logisoso78_tn;   // time on main screen
    const uint8_t *FONT_HEADER = u8g2_font_logisoso58_tf;
    const uint8_t *FONT_TEXT   = u8g2_font_logisoso46_tf;
    const uint8_t *FONT_BUTTON = u8g2_font_logisoso32_tf;
}

//
// creates (x,y=0) or handles touch events on the main screen
//
void UI::handleMainScreen(uint16_t touchX, uint16_t touchY) {
    // Define text positions
    constexpr static uint16_t X_TEXT_LIGHT = 10;
    constexpr static uint16_t Y_TEXT_LIGHT = 385;
    constexpr static uint16_t X_TEXT_WIND  = 10;
    constexpr static uint16_t Y_TEXT_WIND  = 470;

    // Define button positions
    constexpr static uint16_t BUTTON_WIDTH   = 100;
    constexpr static uint16_t BUTTON_HEIGHT  = 50;
    constexpr static uint16_t X_BUTTON_ON    = 200;
    constexpr static uint16_t X_BUTTON_OFF   = 350;
    constexpr static uint16_t Y_BUTTON_LIGHT = Y_TEXT_LIGHT-BUTTON_HEIGHT;
    constexpr static uint16_t Y_BUTTON_WIND  = Y_TEXT_WIND-BUTTON_HEIGHT;

    static uint8_t counter = 0;
    char buffer[8];
    
    
    if(touchX==0) {
        // create screen
        currentScreen = MAIN;

        gfx->fillScreen(RGB565_BLACK);

        updateTime(99, 99);            // Initialize with default time
        setNextAlarmTime(nextAlarmDay, nextAlarmHour, nextAlarmMinute);
        updateAlarmTime();

        gfx->setFont(FONT_TEXT);

        gfx->setCursor(X_TEXT_LIGHT, Y_TEXT_LIGHT);
        gfx->setTextSize(1);
        gfx->print("Licht");

        gfx->setCursor(X_TEXT_WIND, Y_TEXT_WIND);
        gfx->setTextSize(1);
        gfx->printf("Wind");

        createButton(X_BUTTON_ON, Y_BUTTON_LIGHT, BUTTON_WIDTH, BUTTON_HEIGHT, "an", true);
        createButton(X_BUTTON_OFF, Y_BUTTON_LIGHT, BUTTON_WIDTH, BUTTON_HEIGHT, "aus", true);

        createButton(X_BUTTON_ON, Y_BUTTON_WIND, BUTTON_WIDTH, BUTTON_HEIGHT, "an", true);
        createButton(X_BUTTON_OFF, Y_BUTTON_WIND, BUTTON_WIDTH, BUTTON_HEIGHT, "aus", true);

        return;
    }

    // Handle touch events on the main screen here
    if(currentScreen != MAIN) {
        return;
    }

    if(touchX >= X_BUTTON_ON && touchX <= X_BUTTON_ON + BUTTON_WIDTH &&
       touchY >= Y_BUTTON_LIGHT && touchY <= Y_BUTTON_LIGHT + BUTTON_HEIGHT) {
        // Handle on button for light
        USBSerial.println("light on");
        mqttClient.publish(mqttTopicPublishButtonLightOn, utoa(counter++, buffer, 10));
    }
    if(touchX >= X_BUTTON_OFF && touchX <= X_BUTTON_OFF + BUTTON_WIDTH &&
       touchY >= Y_BUTTON_LIGHT && touchY <= Y_BUTTON_LIGHT + BUTTON_HEIGHT) {
        // Handle "aus" button for light
        USBSerial.println("light off");
        mqttClient.publish(mqttTopicPublishButtonLightOff, utoa(counter++, buffer, 10));
    }
    if(touchX >= X_BUTTON_ON && touchX <= X_BUTTON_ON + BUTTON_WIDTH &&
       touchY >= Y_BUTTON_WIND && touchY <= Y_BUTTON_WIND + BUTTON_HEIGHT) {
        // Handle "an" button for wind
        USBSerial.println("wind on");
        mqttClient.publish(mqttTopicPublishButtonVentilatorOn, utoa(counter++, buffer, 10));
    }
    if(touchX >= X_BUTTON_OFF && touchX <= X_BUTTON_OFF + BUTTON_WIDTH &&
       touchY >= Y_BUTTON_WIND && touchY <= Y_BUTTON_WIND + BUTTON_HEIGHT) {
        // Handle "aus" button for wind
        USBSerial.println("wind off");
        mqttClient.publish(mqttTopicPublishButtonVentilatorOff, utoa(counter++, buffer, 10));
    }
    if(touchY <= TEXT_ALARM_Y && touchY >= TEXT_ALARM_Y - TEXT_ALARM_HEIGHT) { 
        // Touched above the alarm text area
        USBSerial.println("Touched alarm text area");
        handleAlarmScreen(0, 0);
    }
}

//
// creates or handles touch events on the alarm screen
//
void UI::handleAlarmScreen(uint16_t touchX, uint16_t touchY) {
    // Define text positions for the alarm screen
    constexpr static uint16_t TEXT_HEADER_X = 150;
    constexpr static uint16_t TEXT_HEADER_Y = 100;
    constexpr static uint16_t BORDER_X      = 10;

    // Define button positions
    constexpr static uint16_t BUTTON_SKIP_WIDTH      = 200;
    constexpr static uint16_t BUTTON_SKIP_HEIGHT     = 50;
    constexpr static uint16_t BUTTON_SKIP_X          = 140;
    constexpr static uint16_t BUTTON_SKIP_Y          = 200;

    constexpr static uint16_t BUTTON_HOUR_WIDTH      = 50;
    constexpr static uint16_t BUTTON_HOUR_HEIGHT     = 50;
    constexpr static uint16_t BUTTON_HOUR_X          = 60;
    constexpr static uint16_t BUTTON_HOUR_Y          = 280;
    constexpr static uint16_t BUTTON_HOUR_COUNT      = 6;
    constexpr static uint16_t BUTTON_HOUR_START      = 4;
    constexpr static uint16_t BUTTON_HOUR_DISTANCE   = (SCREEN_WIDTH - BORDER_X - BUTTON_HOUR_X - BUTTON_HOUR_WIDTH * BUTTON_HOUR_COUNT) / (BUTTON_HOUR_COUNT - 1);

    constexpr static uint16_t BUTTON_MINUTE_WIDTH    = 50;
    constexpr static uint16_t BUTTON_MINUTE_HEIGHT   = 50;
    constexpr static uint16_t BUTTON_MINUTE_X        = 60;
    constexpr static uint16_t BUTTON_MINUTE_Y        = 340;
    constexpr static uint16_t BUTTON_MINUTE_COUNT    = 6;
    constexpr static uint16_t BUTTON_MINUTE_START    = 0;
    constexpr static uint16_t BUTTON_MINUTE_DISTANCE = (SCREEN_WIDTH - BORDER_X - BUTTON_MINUTE_X - BUTTON_MINUTE_WIDTH * BUTTON_MINUTE_COUNT) / (BUTTON_MINUTE_COUNT - 1);

    constexpr static uint16_t BUTTON_SET_WIDTH       = 200;
    constexpr static uint16_t BUTTON_SET_HEIGHT      = 50;
    constexpr static uint16_t BUTTON_SET_X           = 20;
    constexpr static uint16_t BUTTON_SET_Y           = 420;

    constexpr static uint16_t BUTTON_RETURN_WIDTH    = 200;
    constexpr static uint16_t BUTTON_RETURN_HEIGHT   = 50;
    constexpr static uint16_t BUTTON_RETURN_X        = 260;
    constexpr static uint16_t BUTTON_RETURN_Y        = 420;

    if(touchX==0) {
        // create alarm screen
        currentScreen = ALARM;

        gfx->fillScreen(RGB565_BLACK);

        gfx->setFont(FONT_HEADER);
        gfx->setTextColor(RGB565_BLUE);
        gfx->setTextSize(1);

        gfx->setCursor(TEXT_HEADER_X, TEXT_HEADER_Y);
        gfx->print("Wecker");

        updateAlarmTime();

        createButton(BUTTON_SKIP_X, BUTTON_SKIP_Y, BUTTON_SKIP_WIDTH, BUTTON_SKIP_HEIGHT, "Auslassen", nextAlarmHour != 99 && nextAlarmMinute != 99);
        createButton(BUTTON_SET_X, BUTTON_SET_Y, BUTTON_SET_WIDTH, BUTTON_SET_HEIGHT, "Stellen", false);
        createButton(BUTTON_RETURN_X, BUTTON_RETURN_Y, BUTTON_RETURN_WIDTH, BUTTON_RETURN_HEIGHT, "fertig", true);

        gfx->setFont(FONT_BUTTON);
        gfx->setTextColor(RGB565_WHITE);
        gfx->setCursor(BORDER_X, BUTTON_HOUR_Y+BUTTON_HOUR_HEIGHT-10);
        gfx->print("H");
        for(uint16_t i = 0; i < BUTTON_HOUR_COUNT; i++) {
            createButton(BUTTON_HOUR_X + i*BUTTON_HOUR_DISTANCE + i * BUTTON_HOUR_WIDTH, BUTTON_HOUR_Y, BUTTON_HOUR_WIDTH, BUTTON_HOUR_HEIGHT,
                String(i + BUTTON_HOUR_START).c_str(), true);
        }

        gfx->setCursor(BORDER_X, BUTTON_MINUTE_Y+BUTTON_MINUTE_HEIGHT-10);
        gfx->print("M");
        for(uint16_t i = 0; i < BUTTON_MINUTE_COUNT; i++) {
            createButton(BUTTON_MINUTE_X + i*BUTTON_MINUTE_DISTANCE + i * BUTTON_MINUTE_WIDTH, BUTTON_MINUTE_Y, BUTTON_MINUTE_WIDTH, BUTTON_MINUTE_HEIGHT,
                String(i*10 + BUTTON_MINUTE_START).c_str(), true);
        }

        return;
    }
    
    if(currentScreen != ALARM) {
        return;
    }

    // Add handling for alarm screen touch events here
    if(touchX >= BUTTON_RETURN_X && touchX <= BUTTON_RETURN_X + BUTTON_RETURN_WIDTH &&
       touchY >= BUTTON_RETURN_Y && touchY <= BUTTON_RETURN_Y + BUTTON_RETURN_HEIGHT) {
        // Handle "Zurück" button
        USBSerial.println("return");
        handleMainScreen(0, 0);

        return;
    }

    // check for hour buttons
    if(touchY >= BUTTON_HOUR_Y && touchY <= BUTTON_HOUR_Y + BUTTON_HOUR_HEIGHT) {
        for(uint16_t i = 0; i < BUTTON_HOUR_COUNT; i++) {
            if(touchX >= BUTTON_HOUR_X + i*BUTTON_HOUR_DISTANCE + i * BUTTON_HOUR_WIDTH &&
            touchX <= BUTTON_HOUR_X + i*BUTTON_HOUR_DISTANCE + i * BUTTON_HOUR_WIDTH + BUTTON_HOUR_WIDTH) {
                USBSerial.printf("hour selected: %d\n", i + BUTTON_HOUR_START);

                if(selectedAlarmHourIndex != -1) {
                    createButton(BUTTON_HOUR_X + selectedAlarmHourIndex*BUTTON_HOUR_DISTANCE + selectedAlarmHourIndex * BUTTON_HOUR_WIDTH, BUTTON_HOUR_Y, BUTTON_HOUR_WIDTH, BUTTON_HOUR_HEIGHT,
                                String(selectedAlarmHourIndex + BUTTON_HOUR_START).c_str(), true, false);
                }
                
                createButton(BUTTON_HOUR_X + i*BUTTON_HOUR_DISTANCE + i * BUTTON_HOUR_WIDTH, BUTTON_HOUR_Y, BUTTON_HOUR_WIDTH, BUTTON_HOUR_HEIGHT,
                            String(i + BUTTON_HOUR_START).c_str(), true, selectedAlarmHourIndex != i);
                selectedAlarmHourIndex = selectedAlarmHourIndex == i ? -1 : i;

                createButton(BUTTON_SET_X, BUTTON_SET_Y, BUTTON_SET_WIDTH, BUTTON_SET_HEIGHT, "Stellen", selectedAlarmHourIndex != -1 && selectedAlarmMinuteIndex != -1);
            }
        }
    }

    // check for minute buttons
    if(touchY >= BUTTON_MINUTE_Y && touchY <= BUTTON_MINUTE_Y + BUTTON_MINUTE_HEIGHT) {
        for(uint16_t i = 0; i < BUTTON_MINUTE_COUNT; i++) {
            if(touchX >= BUTTON_MINUTE_X + i*BUTTON_MINUTE_DISTANCE + i * BUTTON_MINUTE_WIDTH &&
            touchX <= BUTTON_MINUTE_X + i*BUTTON_MINUTE_DISTANCE + i * BUTTON_MINUTE_WIDTH + BUTTON_MINUTE_WIDTH ) {
                USBSerial.printf("minute selected: %d\n", i*10 + BUTTON_MINUTE_START);

                if(selectedAlarmMinuteIndex != -1) {
                    createButton(BUTTON_MINUTE_X + selectedAlarmMinuteIndex*BUTTON_MINUTE_DISTANCE + selectedAlarmMinuteIndex * BUTTON_MINUTE_WIDTH, BUTTON_MINUTE_Y, BUTTON_MINUTE_WIDTH, BUTTON_MINUTE_HEIGHT,
                                String(selectedAlarmMinuteIndex*10 + BUTTON_MINUTE_START).c_str(), true, false);
                }

                createButton(BUTTON_MINUTE_X + i*BUTTON_MINUTE_DISTANCE + i * BUTTON_MINUTE_WIDTH, BUTTON_MINUTE_Y, BUTTON_MINUTE_WIDTH, BUTTON_MINUTE_HEIGHT,
                                String(i*10 + BUTTON_MINUTE_START).c_str(), true, selectedAlarmMinuteIndex != i);
                selectedAlarmMinuteIndex = selectedAlarmMinuteIndex == i ? -1 : i;

                createButton(BUTTON_SET_X, BUTTON_SET_Y, BUTTON_SET_WIDTH, BUTTON_SET_HEIGHT, "Stellen", selectedAlarmHourIndex != -1 && selectedAlarmMinuteIndex != -1);
            }
        }
    }

    // check for set button
    if(touchX >= BUTTON_SET_X && touchX <= BUTTON_SET_X + BUTTON_SET_WIDTH &&
       touchY >= BUTTON_SET_Y && touchY <= BUTTON_SET_Y + BUTTON_SET_HEIGHT) {
        USBSerial.println("set button pressed");
        if(selectedAlarmHourIndex != -1 && selectedAlarmMinuteIndex != -1) {
            nextAlarmHour   = selectedAlarmHourIndex + BUTTON_HOUR_START;
            nextAlarmMinute = selectedAlarmMinuteIndex * 10 + BUTTON_MINUTE_START;

            createButton(BUTTON_HOUR_X + selectedAlarmHourIndex*BUTTON_HOUR_DISTANCE + selectedAlarmHourIndex * BUTTON_HOUR_WIDTH, BUTTON_HOUR_Y, BUTTON_HOUR_WIDTH, BUTTON_HOUR_HEIGHT,
                            String(selectedAlarmHourIndex + BUTTON_HOUR_START).c_str(), true, false);
            createButton(BUTTON_MINUTE_X + selectedAlarmMinuteIndex*BUTTON_MINUTE_DISTANCE + selectedAlarmMinuteIndex * BUTTON_MINUTE_WIDTH, BUTTON_MINUTE_Y, BUTTON_MINUTE_WIDTH, BUTTON_MINUTE_HEIGHT,
                            String(selectedAlarmMinuteIndex * 10 + BUTTON_MINUTE_START).c_str(), true, false);
            createButton(BUTTON_SET_X, BUTTON_SET_Y, BUTTON_SET_WIDTH, BUTTON_SET_HEIGHT, "Stellen", false);
            
            // update time on daemon. Update on display will be triggered once confirmation MQTT message is received
            char buffer[16];
            snprintf(buffer, sizeof(buffer), "%02d:%02d", nextAlarmHour, nextAlarmMinute);
            mqttClient.publish(mqttTopicPublishSetAlarm, buffer);

            selectedAlarmHourIndex   = -1;
            selectedAlarmMinuteIndex = -1;
            createButton(BUTTON_SKIP_X, BUTTON_SKIP_Y, BUTTON_SKIP_WIDTH, BUTTON_SKIP_HEIGHT, "Auslassen", true);
        }
    }

    // check for skip button
    if(touchX >= BUTTON_SKIP_X && touchX <= BUTTON_SKIP_X + BUTTON_SKIP_WIDTH &&
       touchY >= BUTTON_SKIP_Y && touchY <= BUTTON_SKIP_Y + BUTTON_SKIP_HEIGHT) {
        if(nextAlarmHour != 99 && nextAlarmMinute != 99) {
            USBSerial.println("skip button pressed");
            mqttClient.publish(mqttTopicPublishSkipAlarm, "on");

            createButton(BUTTON_SKIP_X, BUTTON_SKIP_Y, BUTTON_SKIP_WIDTH, BUTTON_SKIP_HEIGHT, "Auslassen", false);
        }
    }
}



//
// Updates the time display on the main screen
//
void UI::updateTime(u_int8_t time_h, u_int8_t time_m) {
    if(currentScreen != MAIN)  {
        return;
    }

    gfx->fillRect(0, 0, SCREEN_WIDTH, 200, RGB565_BLACK);
    gfx->setFont(FONT_TIME);
    gfx->setCursor(5, 200);
    gfx->setTextColor(RGB565_BLUE);
    gfx->setTextSize(2);

    if(time_h == 99 || time_m == 99) {
        gfx->print("--:--");
        return;
    }
    gfx->printf("%02d:%02d", time_h, time_m);
}


//
// Updates the alarm time display on main or alarm screen
//
void UI::updateAlarmTime() {
    USBSerial.printf("updateAlarmTime\n");

    if(currentScreen == MAIN)  {
        gfx->fillRect(0, TEXT_ALARM_Y-TEXT_ALARM_HEIGHT, SCREEN_WIDTH, TEXT_ALARM_HEIGHT, RGB565_BLACK);
        gfx->setFont(FONT_TEXT);
        gfx->setTextColor(RGB565_RED);

        gfx->setCursor(TEXT_X, TEXT_ALARM_Y);
        gfx->setTextSize(1);
        if(nextAlarmHour == 99 || nextAlarmMinute == 99) {
            
            gfx->print("Wecker  --:--");
            return;
        }
        gfx->printf("Wecker %c %02d:%02d", nextAlarmDay, nextAlarmHour, nextAlarmMinute);
    }
    else {
        // alarm screen
        constexpr static uint16_t TEXT_ALARM_X       = 50;
        constexpr static uint16_t TEXT_ALARM_Y       = 170;
        constexpr static uint16_t TEXT_ALARM_HEIGHT  = 80;

        gfx->fillRect(0, TEXT_ALARM_Y-TEXT_ALARM_HEIGHT + 15, SCREEN_WIDTH, TEXT_ALARM_HEIGHT, RGB565_BLACK);
        gfx->setFont(FONT_TEXT);
        gfx->setTextColor(RGB565_RED);

        gfx->setCursor(TEXT_ALARM_X, TEXT_ALARM_Y);
        gfx->setTextSize(1);

        if(nextAlarmHour == 99 || nextAlarmMinute == 99) {
            gfx->print("nicht gestellt");
        }
        else {
            gfx->printf("%s %02d:%02d", nextAlarmDay=='h' ? "heute" : "morgen", nextAlarmHour, nextAlarmMinute);
        }
    }


}

//
// Creates a button at the specified position with the given dimensions and text
//
void UI::createButton(int16_t x, int16_t y, int16_t width, int16_t height, const char *text, bool active, bool selected) {
    gfx->fillRoundRect(x, y, width, height, 8, selected ? RGB565_WHITE : RGB565_BLUE);
    gfx->drawRoundRect(x, y, width, height, 8, RGB565_WHITE);

    gfx->setFont(FONT_BUTTON);
    gfx->setTextSize(1);
    gfx->setTextColor(active ? RGB565_WHITE : RGB565_GRAY);

    if(selected) {
        gfx->setTextColor(RGB565_BLUE);
    }

    int16_t textX, textY;
    uint16_t textWidth, textHeight;
    gfx->getTextBounds(text, 0, 0, &textX, &textY, &textWidth, &textHeight);
    gfx->setCursor(x + (width - textWidth) / 2 - textX,
                   y + (height - textHeight) / 2 - textY);
    gfx->print(text);
}

//
// Sets the next alarm time without updating the display
//
void UI::setNextAlarmTime(char day, u_int8_t alarm_h, u_int8_t alarm_m) {
    nextAlarmDay    = day;
    nextAlarmHour   = alarm_h;
    nextAlarmMinute = alarm_m;
}
