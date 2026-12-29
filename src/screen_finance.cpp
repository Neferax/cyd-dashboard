#include "screen_finance.h"
#include "ui_common.h"
#include "config.h"
#include "data_store.h"
#include "fonts/ui_fonts.h"
#include <math.h>

static void drawQuoteCard(int y, int h, const char* name, const char* symbol,
                          const FinanceQuote& q, bool indexQuote) {
    drawPanel(3, y, SCREEN_W - 6, h, COL_PANEL, COL_BORDER);
    spr.setFont(UI_FONT_9);
    spr.setTextColor(C(COL_GREY));
    spr.setCursor(10, y + 5);
    spr.print(name);
    spr.setTextColor(C(COL_GREY_L));
    int sw = spr.textWidth(symbol);
    spr.setCursor(SCREEN_W - 10 - sw, y + 5);
    spr.print(symbol);

    if (!q.valid) {
        spr.setTextColor(C(COL_AMBER));
        spr.setCursor(10, y + 27);
        spr.print("MARKTDATEN WERDEN GELADEN");
        return;
    }

    bool up = q.change >= 0.0f;
    uint32_t changeColor = up ? COL_GREEN : COL_RED;
    char price[20];
    if (indexQuote) snprintf(price, sizeof(price), "%.0f", q.price);
    else snprintf(price, sizeof(price), "%.2f", q.price);

    spr.setFont(UI_FONT_24);
    spr.setTextColor(C(COL_WHITE));
    spr.setCursor(10, y + 20);
    spr.print(price);

    char change[24];
    snprintf(change, sizeof(change), "%+.2f%%", q.changePct);
    spr.setFont(UI_FONT_12);
    spr.setTextColor(C(changeColor));
    int cw = spr.textWidth(change);
    spr.setCursor(SCREEN_W - 10 - cw, y + 30);
    spr.print(change);

    char delta[24];
    if (indexQuote) snprintf(delta, sizeof(delta), "%+.0f Punkte", q.change);
    else snprintf(delta, sizeof(delta), "%+.2f EUR", q.change);
    spr.setFont(UI_FONT_9);
    spr.setTextColor(C(changeColor));
    spr.setCursor(10, y + 52);
    spr.print(delta);

    if (q.histCount >= 2) {
        drawSparkline(118, y + 52, 190, 31, q.history, q.histCount,
                      changeColor, q.histCount);
    }
}

void drawScreenFinance() {
    FinanceData data;
    xSemaphoreTake(g_dataMutex, portMAX_DELAY);
    data = g_finance;
    xSemaphoreGive(g_dataMutex);

    spr.setFont(UI_FONT_9);
    spr.setTextColor(C(COL_GREY));
    spr.setCursor(5, CONTENT_Y + 2);
    spr.print("DEUTSCHER MARKT");
    spr.setTextColor(C(COL_ORANGE));
    const char* source = "TAGESKURSE";
    int sw = spr.textWidth(source);
    spr.setCursor(SCREEN_W - sw - 5, CONTENT_Y + 2);
    spr.print(source);

    drawQuoteCard( CONTENT_Y + 17, 91, "DAX PERFORMANCE INDEX", "^GDAXI",
                   data.dax, true);
    drawQuoteCard(CONTENT_Y + 113, 91, "DEUTSCHE TELEKOM", "DTE.DE",
                  data.telekom, false);

    spr.setFont(UI_FONT_9);
    spr.setTextColor(C(COL_GREY));
    const char* footer = "LETZTER VERFUEGBARER TAGES-SCHLUSSKURS";
    int fw = spr.textWidth(footer);
    spr.setCursor((SCREEN_W - fw) / 2, SCREEN_H - 11);
    spr.print(footer);
}
