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
    s_server.requestAuthentication(DIGEST_AUTH, "CYD Dashboard Setup");
    return false;
}

static String htmlPage(const String& message = "") {
    String page;
    page.reserve(3000);
    page += F("<!doctype html><html lang='de'><head><meta charset='utf-8'>"
              "<meta name='viewport' content='width=device-width,initial-scale=1'>"
              "<meta name='color-scheme' content='dark'><title>CYD Dashboard Setup</title>"
              "<style>body{font:16px sans-serif;max-width:680px;margin:2em auto;padding:0 1em;"
              "background:#10141c;color:#eee}section{background:#192230;padding:16px;margin:18px 0;border-radius:9px}"
              "input{box-sizing:border-box;width:100%;padding:12px;margin:6px 0 16px;background:#202938;"
              "color:#fff;border:1px solid #536078;border-radius:6px}button{padding:12px 20px;"
              "background:#ff6b00;color:#fff;border:0;border-radius:6px}small{color:#aaa}</style></head><body>"
              "<h2>CYD Dashboard – Gerätekonfiguration</h2>");
    if (message.length()) { page += F("<p>"); page += message; page += F("</p>"); }
    page += F("<section><h3>Familienkalender</h3><form method='post' action='/calendar'>"
              "<label>Google Apps Script Web-App-URL</label>"
              "<input name='url' type='url' maxlength='255' required placeholder='https://script.google.com/macros/s/.../exec'>"
              "<label>API-Schlüssel</label><input name='key' type='password' maxlength='95' required>"
              "<button type='submit'>Kalender speichern</button></form></section>");
    page += F("<section><h3>Bambu Lab A1 mini – lokale Verbindung</h3>"
              "<form method='post' action='/bambu'>"
              "<label>IP-Adresse oder Hostname</label><input name='host' maxlength='47' required value='");
    page += g_settings.bambuHost;
    page += F("'>"
              "<label>Seriennummer</label><input name='serial' maxlength='23' required>"
              "<label>LAN-Zugangscode (8 Ziffern)</label><input name='code' type='password' "
              "inputmode='numeric' pattern='[0-9]{8}' minlength='8' maxlength='8' required>"
              "<button type='submit'>Drucker speichern</button></form></section>");
    page += F("<small>Die Zugangsdaten werden nur lokal im Gerätespeicher abgelegt. "
              "Die Konfigurationsseite nutzt HTTP und ist nicht transportverschlüsselt. "
              "Nur in einem vertrauenswürdigen Heimnetz verwenden; keine Portfreigabe einrichten.</small>"
              "</body></html>");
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
    bool keyValid = key.length() >= 8 && key.length() < sizeof(g_settings.calendarKey);
    for (size_t i = 0; keyValid && i < key.length(); ++i) {
        char ch = key[i];
        keyValid = isalnum((unsigned char)ch) || ch == '-' || ch == '_';
    }
    if (!url.startsWith("https://script.google.com/macros/s/") ||
        !url.endsWith("/exec") || url.length() >= sizeof(g_settings.calendarUrl) ||
        !keyValid) {
        s_server.send(400, "text/html; charset=utf-8",
                      htmlPage("Ungültige Kalender-URL oder API-Schlüssel."));
        return;
    }
    strlcpy(g_settings.calendarUrl, url.c_str(), sizeof(g_settings.calendarUrl));
    strlcpy(g_settings.calendarKey, key.c_str(), sizeof(g_settings.calendarKey));
    settingsSave();
    s_server.send(200, "text/html; charset=utf-8",
                  htmlPage("Kalender-Zugangsdaten wurden lokal gespeichert."));
}

static void handleBambuPost() {
    if (!authorized()) return;
    String host = s_server.arg("host");
    String serial = s_server.arg("serial");
    String code = s_server.arg("code");
    host.trim(); serial.trim(); code.trim();
    bool hostValid = host.length() > 0 && host.length() < sizeof(g_settings.bambuHost);
    for (size_t i = 0; hostValid && i < host.length(); ++i) {
        char ch = host[i];
        hostValid = isalnum((unsigned char)ch) || ch == '.' || ch == '-';
    }
    bool serialValid = serial.length() >= 8 && serial.length() < sizeof(g_settings.bambuSerial);
    for (size_t i = 0; serialValid && i < serial.length(); ++i)
        serialValid = isalnum((unsigned char)serial[i]);
    bool codeValid = code.length() == 8;
    for (size_t i = 0; codeValid && i < code.length(); ++i)
        codeValid = isdigit((unsigned char)code[i]);
    if (!hostValid || !serialValid || !codeValid) {
        s_server.send(400, "text/html; charset=utf-8",
                      htmlPage("Druckerdaten ungültig. Zugangscode muss aus genau 8 Ziffern bestehen."));
        return;
    }
    strlcpy(g_settings.bambuHost, host.c_str(), sizeof(g_settings.bambuHost));
    strlcpy(g_settings.bambuSerial, serial.c_str(), sizeof(g_settings.bambuSerial));
    strlcpy(g_settings.bambuAccessCode, code.c_str(), sizeof(g_settings.bambuAccessCode));
    settingsSave();
    s_server.send(200, "text/html; charset=utf-8",
                  htmlPage("Bambu-Verbindungsdaten wurden lokal gespeichert."));
}

void calendarConfigBegin() {
    if (s_started) return;
    ensurePassword();
    s_server.on("/", HTTP_GET, handleRoot);
    s_server.on("/calendar", HTTP_POST, handleCalendarPost);
    s_server.on("/bambu", HTTP_POST, handleBambuPost);
    s_server.onNotFound([]() { s_server.send(404, "text/plain", "Not found"); });
    s_server.begin();
    s_started = true;
    Serial.println("[device-config] authenticated local portal ready on port 80");
}

void calendarConfigHandleClient() {
    if (s_started) s_server.handleClient();
}
