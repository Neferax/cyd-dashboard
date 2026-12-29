#include "screen_calendar.h"
#include "data_store.h"
#include "settings.h"
#include "ui_common.h"
#include "config.h"
#include "fonts/ui_fonts.h"

void drawScreenCalendar() {
    CalendarData data;
    xSemaphoreTake(g_dataMutex, portMAX_DELAY);
    data = g_calendar;
    xSemaphoreGive(g_dataMutex);

    spr.setFont(UI_FONT_12);
    spr.setTextColor(C(COL_ORANGE));
    spr.setCursor(8, CONTENT_Y + 7);
    spr.print("FAMILIENKALENDER");

    spr.setFont(UI_FONT_9);
    spr.setTextColor(C(COL_GREY));
    spr.setCursor(8, CONTENT_Y + 25);
    if (!g_settings.calendarUrl[0]) {
        spr.print("Noch nicht eingerichtet");
        spr.setTextColor(C(COL_GREY_L));
        spr.setCursor(8, CONTENT_Y + 47);
        spr.print("Settings > Service: IP und Zugang");
        spr.setCursor(8, CONTENT_Y + 61);
        spr.print("im Browser oeffnen und Kalender");
        spr.setCursor(8, CONTENT_Y + 75);
        spr.print("URL + API-Key hinterlegen.");
        return;
    }
    if (!data.valid) {
        spr.setTextColor(C(COL_AMBER));
        spr.setCursor(8, CONTENT_Y + 55);
        spr.print("Kalenderdaten werden geladen...");
        return;
    }
    if (!data.count) {
        spr.setTextColor(C(COL_GREEN));
        spr.setCursor(8, CONTENT_Y + 62);
        spr.print("Keine kommenden Termine");
        return;
    }

    for (uint8_t i = 0; i < data.count; ++i) {
        const int y = CONTENT_Y + 34 + i * 27;
        spr.drawFastHLine(8, y + 23, SCREEN_W - 16, C(COL_BORDER));
        spr.setTextColor(C(COL_GREEN));
        spr.setCursor(9, y + 3);
        spr.print(data.events[i].when);
        spr.setTextColor(C(COL_WHITE));
        spr.setCursor(112, y + 3);
        String title(data.events[i].title);
        bool clipped = false;
        while (title.length() > 3 && spr.textWidth(title.c_str()) > SCREEN_W - 120) {
            title.remove(title.length() - 1);
            clipped = true;
        }
        spr.print(title);
        if (clipped) spr.print("...");
    }
}
