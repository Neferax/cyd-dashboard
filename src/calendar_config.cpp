#include "calendar_config.h"
#include <Arduino.h>
#include <WebServer.h>
#include <esp_system.h>
#include <ctype.h>
#include <string.h>
#include "settings.h"

static WebServer s_server(80);
static char s_password[17] = {};
static bool s_started = false;

static void ensurePassword() {
    if (g_settings.calendarConfigPassword[0]) {
        strlcpy(s_password, g_settings.calendarConfigPassword, sizeof(s_password));
        return;
    }
    static const char hex[] = "0123456789ABCDEF";
    for (size_t i = 0; i < 16; ++i)
        s_password[i] = hex[esp_random() & 0x0F];
    s_password[16] = '\0';
    strlcpy(g_settings.calendarConfigPassword, s_password,
            sizeof(g_settings.calendarConfigPassword));
    settingsSave();
}

const char* calendarConfigPassword() {
    ensurePassword();
    return s_password;
}

static bool authorized() {
    ensurePassword();
    if (s_server.authenticate("admin", s_password)) return true;
    s_server.requestAuthentication(DIGEST_AUTH, "CYD Calendar Setup");
    return false;
}

static String htmlPage(const String& message = "") {
    String page;
    page.reserve(1800);
    page += F("<!doctype html><html lang='de'><meta charset='utf-8'>"
              "<meta name='viewport' content='width=device-width,initial-scale=1'>"
              "<title>CYD Dashboard – Kalender</title>"
              "<style>body{font:16px sans-serif;max-width:620px;margin:2em auto;padding:0 1em;"
              "background:#10141c;color:#eee}input{box-sizing:border-box;width:100%;padding:12px;"
              "margin:6px 0 16px;background:#202938;color:#fff;border:1px solid #536078;border-radius:6px}"
              "button{padding:12px 20px;background:#ff6b00;color:#fff;border:0;border-radius:6px}"
              "small{color:#aaa}</style><h2>CYD Dashboard – Familienkalender</h2>");
    if (message.length()) { page += F("<p>"); page += message; page += F("</p>"); }
    page += F("<form method='post' action='/calendar'>"
              "<label>Google Apps Script Web-App-URL</label>"
              "<input name='url' type='url' maxlength='255' required placeholder='https://script.google.com/macros/s/.../exec'>"
              "<label>API-Schlüssel</label><input name='key' type='password' maxlength='95' required>"
              "<button type='submit'>Speichern</button></form>"
              "<small>Die Zugangsdaten werden nur lokal im Gerätespeicher abgelegt. "
              "Die Verbindung zur Konfigurationsseite erfolgt unverschlüsselt im Heimnetz. "
              "Nur in einem vertrauenswürdigen WLAN verwenden.</small></html>");
    return page;
}

static void handleRoot() {
    if (!authorized()) return;
    s_server.send(200, "text/html; charset=utf-8", htmlPage());
}

static void handleCalendarPost() {
    if (!authorized()) return;
    String url = s_server.arg("url");
    String key = s_server.arg("key");
    url.trim(); key.trim();
    if (!url.startsWith("https://script.google.com/macros/s/") ||
        !url.endsWith("/exec") || url.length() >= sizeof(g_settings.calendarUrl) ||
        key.length() < 8 || key.length() >= sizeof(g_settings.calendarKey)) {
        s_server.send(400, "text/html; charset=utf-8",
                      htmlPage("Ungültige URL oder API-Schlüssel. Bitte Eingaben prüfen."));
        return;
    }
    strlcpy(g_settings.calendarUrl, url.c_str(), sizeof(g_settings.calendarUrl));
    strlcpy(g_settings.calendarKey, key.c_str(), sizeof(g_settings.calendarKey));
    settingsSave();
    s_server.send(200, "text/html; charset=utf-8",
                  htmlPage("Kalender-Zugangsdaten wurden lokal gespeichert."));
}

void calendarConfigBegin() {
    if (s_started) return;
    ensurePassword();
    s_server.on("/", HTTP_GET, handleRoot);
    s_server.on("/calendar", HTTP_POST, handleCalendarPost);
    s_server.onNotFound([]() { s_server.send(404, "text/plain", "Not found"); });
    s_server.begin();
    s_started = true;
    Serial.println("[calendar-config] authenticated local portal ready on port 80");
}

void calendarConfigHandleClient() {
    if (s_started) s_server.handleClient();
}
