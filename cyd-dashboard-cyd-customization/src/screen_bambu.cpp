#include "screen_bambu.h"
#include "data_store.h"
#include "settings.h"
#include "ui_common.h"
#include "config.h"
#include "fonts/ui_fonts.h"
#include <string.h>

static uint8_t hexNibble(char c) {
    if (c >= '0' && c <= '9') return (uint8_t)(c - '0');
    if (c >= 'A' && c <= 'F') return (uint8_t)(c - 'A' + 10);
    if (c >= 'a' && c <= 'f') return (uint8_t)(c - 'a' + 10);
    return 0;
}

void drawScreenBambu() {
    BambuData data;
    xSemaphoreTake(g_dataMutex, portMAX_DELAY);
    data = g_bambu;
    xSemaphoreGive(g_dataMutex);

    spr.setFont(UI_FONT_12);
    spr.setTextColor(C(COL_ORANGE));
    spr.setCursor(8, CONTENT_Y + 7);
    spr.print("BAMBU LAB A1 MINI");

    spr.setFont(UI_FONT_9);
    if (!g_settings.bambuSerial[0] || !g_settings.bambuAccessCode[0]) {
        spr.setTextColor(C(COL_GREY));
        spr.setCursor(8, CONTENT_Y + 38);
        spr.print("Noch nicht eingerichtet");
        spr.setCursor(8, CONTENT_Y + 57);
        spr.print("Settings > Service: IP, Seriennummer");
        spr.setCursor(8, CONTENT_Y + 71);
        spr.print("und LAN-Zugangscode im Browser setzen.");
        return;
    }
    if (!data.valid) {
        const bool failed = g_fetchState[FSRC_BAMBU] == FS_FAIL;
        spr.setTextColor(failed ? C(COL_RED) : C(COL_AMBER));
        spr.setCursor(8, CONTENT_Y + 42);
        spr.print(failed ? "Keine MQTT-Antwort vom Drucker" : "Warte auf lokale Druckerdaten...");
        spr.setTextColor(C(COL_GREY));
        spr.setCursor(8, CONTENT_Y + 61);
        spr.print(failed ? "LAN-Modus, IP, Seriennummer und Code pruefen." : "Lokale MQTT-Verbindung / TLS 8883");
        return;
    }

    spr.setTextColor(C(COL_GREEN));
    spr.setCursor(8, CONTENT_Y + 27);
    spr.print(data.state[0] ? data.state : "UNKNOWN");
    spr.setTextColor(data.connected ? C(COL_GREEN) : C(COL_RED));
    spr.setCursor(258, CONTENT_Y + 27);
    spr.print(data.connected ? "LIVE" : "OFFLINE");

    spr.setTextColor(C(COL_WHITE));
    spr.setCursor(8, CONTENT_Y + 46);
    String job(data.job[0] ? data.job : "Kein aktiver Druck");
    if (spr.textWidth(job.c_str()) > SCREEN_W - 16) {
        while (job.length() > 3 && spr.textWidth(job.c_str()) > SCREEN_W - 28)
            job.remove(job.length() - 1);
        job += "...";
    }
    spr.print(job);

    spr.drawRoundRect(8, CONTENT_Y + 64, SCREEN_W - 16, 11, 3, C(COL_BORDER));
    int fill = (int)((SCREEN_W - 18) * (data.progress > 100 ? 100 : data.progress) / 100);
    if (fill > 0) spr.fillRoundRect(9, CONTENT_Y + 65, fill, 9, 2, C(COL_GREEN));
    spr.setTextColor(C(COL_WHITE));
    spr.setCursor(8, CONTENT_Y + 80);
    spr.printf("%u%%", (unsigned)data.progress);
    spr.setTextColor(C(COL_GREY));
    spr.setCursor(60, CONTENT_Y + 80);
    if (data.remainingMinutes)
        spr.printf("Restzeit %uh %02um", (unsigned)(data.remainingMinutes / 60), (unsigned)(data.remainingMinutes % 60));
    else
        spr.print("Restzeit --");

    spr.setTextColor(C(COL_BLUE));
    spr.setCursor(8, CONTENT_Y + 99);
    spr.printf("BETT %.0f/%.0f C", data.bedTemp, data.bedTarget);
    spr.setTextColor(C(COL_BLUE));
    spr.setCursor(168, CONTENT_Y + 99);
    spr.printf("DUESEN %.0f/%.0f C", data.nozzleTemp, data.nozzleTarget);

    spr.setTextColor(C(COL_ORANGE));
    spr.setCursor(8, CONTENT_Y + 119);
    spr.print("AMS LITE");
    for (uint8_t i = 0; i < BAMBU_TRAYS; ++i) {
        const int y = CONTENT_Y + 135 + i * 19;
        const BambuTray& tray = data.trays[i];
        spr.drawFastHLine(8, y + 16, SCREEN_W - 16, C(COL_BORDER));
        spr.setTextColor(C(COL_GREY));
        spr.setCursor(10, y + 3);
        spr.printf("S%u", (unsigned)(i + 1));
        uint32_t color = COL_BORDER;
        if (tray.color[0] && strlen(tray.color) >= 6) {
            uint8_t r = (hexNibble(tray.color[0]) << 4) | hexNibble(tray.color[1]);
            uint8_t g = (hexNibble(tray.color[2]) << 4) | hexNibble(tray.color[3]);
            uint8_t b = (hexNibble(tray.color[4]) << 4) | hexNibble(tray.color[5]);
            color = ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
        }
        spr.fillCircle(43, y + 8, 5, tray.valid ? C(color) : C(COL_BORDER));
        spr.setTextColor(tray.valid ? C(COL_WHITE) : C(COL_GREY));
        spr.setCursor(57, y + 3);
        spr.print(tray.valid ? tray.material : "Leer / keine Daten");
        if (tray.valid) {
            spr.setTextColor(C(COL_GREEN));
            spr.setCursor(SCREEN_W - 45, y + 3);
            spr.printf("%u%%", (unsigned)tray.remain);
        }
    }
}
