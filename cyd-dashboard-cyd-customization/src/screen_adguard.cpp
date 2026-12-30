#include "screen_adguard.h"
#include "ui_common.h"
#include "config.h"
#include "data_store.h"
#include "settings.h"
#include "fonts/ui_fonts.h"

static void formatCount(char* out, size_t len, uint32_t value) {
    if (value >= 1000000000UL) snprintf(out, len, "%.2fB", value / 1000000000.0);
    else if (value >= 1000000UL) snprintf(out, len, "%.2fM", value / 1000000.0);
    else if (value >= 1000UL) snprintf(out, len, "%.1fK", value / 1000.0);
    else snprintf(out, len, "%lu", (unsigned long)value);
}

void drawScreenAdGuard() {
    AdGuardData data;
    xSemaphoreTake(g_dataMutex, portMAX_DELAY);
    data = g_adguard;
    xSemaphoreGive(g_dataMutex);

    const int left = 5, gap = 5;
    const int tileW = (SCREEN_W - 2 * left - 2 * gap) / 3;
    const int tileY = CONTENT_Y + 38, tileH = 64;

    spr.setFont(UI_FONT_12);
    spr.setTextColor(C(COL_ORANGE));
    spr.setCursor(left + 2, CONTENT_Y + 5);
    spr.print("ADGUARD HOME");

    spr.setFont(UI_FONT_9);
    spr.setTextColor(C(COL_GREY));
    char endpoint[72];
    snprintf(endpoint, sizeof(endpoint), "%s:%u", g_settings.adguardHost,
             (unsigned)g_settings.adguardPort);
    int ew = spr.textWidth(endpoint);
    spr.setCursor(SCREEN_W - ew - 7, CONTENT_Y + 8);
    spr.print(endpoint);

    const char* status = !data.valid ? "WAITING FOR DATA"
                        : data.running ? "ADGUARD ONLINE"
                                       : "API UNREACHABLE";
    uint32_t statusCol = !data.valid ? COL_AMBER
                         : data.running ? COL_GREEN : COL_RED;
    spr.fillRoundRect(left, CONTENT_Y + 22, SCREEN_W - 2 * left, 12, 3, C(COL_PANEL));
    spr.fillCircle(left + 8, CONTENT_Y + 28, 3, C(statusCol));
    spr.setTextColor(C(statusCol));
    spr.setCursor(left + 16, CONTENT_Y + 24);
    spr.print(status);

    char total[16], blocked[16], allowed[16];
    formatCount(total, sizeof(total), data.totalQueries);
    formatCount(blocked, sizeof(blocked), data.blockedQueries);
    formatCount(allowed, sizeof(allowed), data.allowedQueries);
    const char* labels[3] = {"DNS QUERIES", "BLOCKED", "ALLOWED"};
    const char* values[3] = {total, blocked, allowed};
    const uint32_t colors[3] = {COL_WHITE, COL_RED, COL_GREEN};

    for (int i = 0; i < 3; i++) {
        int x = left + i * (tileW + gap);
        drawPanel(x, tileY, tileW, tileH, COL_PANEL, COL_BORDER);
        spr.setFont(UI_FONT_9);
        spr.setTextColor(C(COL_GREY));
        int lw = spr.textWidth(labels[i]);
        spr.setCursor(x + (tileW - lw) / 2, tileY + 10);
        spr.print(labels[i]);
        spr.setFont(UI_FONT_18);
        spr.setTextColor(C(colors[i]));
        int vw = spr.textWidth(values[i]);
        spr.setCursor(x + (tileW - vw) / 2, tileY + 30);
        spr.print(values[i]);
    }

    const int infoY = tileY + tileH + 12;
    spr.setFont(UI_FONT_12);
    spr.setTextColor(C(COL_GREY_L));
    spr.setCursor(left + 3, infoY);
    spr.print("BLOCK RATE");

    char pct[16];
    snprintf(pct, sizeof(pct), "%.1f%%", data.blockedPercent);
    spr.setFont(UI_FONT_24);
    spr.setTextColor(C(data.blockedPercent >= 10.0f ? COL_ORANGE : COL_GREEN));
    spr.setCursor(left + 3, infoY + 16);
    spr.print(pct);

    spr.setFont(UI_FONT_9);
    spr.setTextColor(C(COL_GREY));
    if (data.lastSuccessMs) {
        uint32_t age = (millis() - data.lastSuccessMs) / 1000UL;
        char ageText[32];
        if (age < 60) snprintf(ageText, sizeof(ageText), "Updated %lus ago", (unsigned long)age);
        else snprintf(ageText, sizeof(ageText), "Updated %lum ago", (unsigned long)(age / 60));
        spr.setCursor(SCREEN_W - spr.textWidth(ageText) - 8, infoY + 31);
        spr.print(ageText);
    } else {
        const char* msg = data.httpCode == 401 ? "Authentication required"
                        : data.httpCode == 403 ? "Access denied"
                        : data.httpCode ? "No valid API response"
                                        : "Waiting for first response";
        spr.setCursor(SCREEN_W - spr.textWidth(msg) - 8, infoY + 31);
        spr.print(msg);
    }

    spr.setTextColor(C(COL_GREY));
    spr.setCursor(left + 3, SCREEN_H - 13);
    spr.printf("HTTP %d", data.httpCode);
}
