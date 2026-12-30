#pragma once
#include <Arduino.h>
#include <freertos/semphr.h>

// ─── Weather ──────────────────────────────────────────────────────────────────
/** @brief One day's forecast row within WeatherData. */
struct DayForecast {
    char     day[4];      // "Mon"
    uint8_t  code;
    int8_t   maxT;
    int8_t   minT;
    float    precip;      // mm
    uint8_t  windMph;     // max wind speed mph
    uint16_t windDir;     // dominant wind direction, degrees (0=N, 90=E, 180=S, 270=W)
};

/** @brief Current conditions + 7-day forecast for the Weather screen (g_weather). */
struct WeatherData {
    bool     valid     = false;
    int8_t   temp      = 0;
    uint8_t  humidity  = 0;
    uint8_t  windMph   = 0;
    uint8_t  code      = 0;
    char     rainIn[16]= "?";
    int8_t   lightningHours = -1;   // hours until first thunder (-1 = none in 24h)
    uint8_t  lightningPct   = 0;    // % of next 24h hourly slots with WMO code ≥ 95
    DayForecast daily[7];
    uint8_t  dayCount  = 0;
};

// ─── News ─────────────────────────────────────────────────────────────────────
/** @brief One news headline and its thumbnail URL. */
struct NewsItem {
    char title[100];
    char thumbUrl[160];
};

/** @brief A news feed's items for the BBC/Apple screens (g_bbcNews/g_appleNews). */
struct NewsData {
    bool     valid = false;
    NewsItem items[4];   // screens show 1 hero + 3 sub-rows = 4 max
    uint8_t  count = 0;
};

// ─── Stock / index ────────────────────────────────────────────────────────────
#define TRACKER_POINTS 220

/** @brief Current price + weekly history for the Stocks Tracker screen (g_tracker). */
struct TrackerData {
    bool    valid     = false;
    float   price     = 0.0f;
    float   change    = 0.0f;
    float   changePct = 0.0f;
    float   history[TRACKER_POINTS];
    uint8_t histCount = 0;
};

// ─── DAX + Deutsche Telekom finance overview ──────────────────────────────────
#define FINANCE_POINTS 32
struct FinanceQuote {
    bool valid = false;
    float price = 0.0f;
    float change = 0.0f;
    float changePct = 0.0f;
    float history[FINANCE_POINTS] = {};
    uint8_t histCount = 0;
};
struct FinanceData {
    FinanceQuote dax;
    FinanceQuote telekom;
};
extern FinanceData g_finance;

// ─── Family calendar ─────────────────────────────────────────────────────────
#define CALENDAR_EVENTS 7
struct CalendarEvent {
    char when[16];       // "DD.MM HH:MM" or "DD.MM GANZ"
    char title[64];
};
struct CalendarData {
    bool valid = false;
    uint8_t count = 0;
    uint32_t lastSuccessMs = 0;
    CalendarEvent events[CALENDAR_EVENTS];
};
extern CalendarData g_calendar;

// ─── Bambu Lab A1 mini + AMS Lite ────────────────────────────────────────────
#define BAMBU_TRAYS 4
struct BambuTray {
    char material[16] = {};
    char color[9] = {};
    uint8_t remain = 0;
    bool valid = false;
};
struct BambuData {
    bool valid = false;
    bool connected = false;
    char state[16] = {};
    char job[64] = {};
    uint8_t progress = 0;
    uint16_t remainingMinutes = 0;
    float nozzleTemp = 0.0f;
    float nozzleTarget = 0.0f;
    float bedTemp = 0.0f;
    float bedTarget = 0.0f;
    uint32_t lastSuccessMs = 0;
    BambuTray trays[BAMBU_TRAYS];
};
extern BambuData g_bambu;

// ─── ISS position + upcoming orbit track ─────────────────────────────────────
/** @brief ISS position, predicted ground track, next-pass details, and orbital
 *         propagation parameters for the Grey Line screen (g_iss). */
struct ISSData {
    bool  valid      = false;
    float lat        = 0.0f;
    float lon        = 0.0f;
    // 32 points × 180 s ≈ one full orbit (~96 min) of ground-track prediction
    float trackLat[32];
    float trackLon[32];
    int   trackCount = 0;

    // Next visible pass from QTH (MIN_EL = 5°), computed in fetchISS()
    bool    passValid      = false;
    bool    passNow        = false;   // ISS is currently above horizon
    int32_t passRiseSec    = 0;       // UNIX time of rise (or now if passNow)
    int32_t passSetSec     = 0;       // UNIX time of set
    int16_t passRiseAz     = 0;       // rise azimuth, degrees 0-359
    int16_t passSetAz      = 0;       // set azimuth, degrees 0-359
    int8_t  passMaxEl      = 0;       // peak elevation during pass, degrees
    float   passMidLat     = 0.0f;   // ISS latitude  at pass midpoint (for illumination)
    float   passMidLon     = 0.0f;   // ISS longitude at pass midpoint
    float   currentAz      = 0.0f;   // current azimuth   from QTH (degrees, valid when passNow)
    float   currentEl      = 0.0f;   // current elevation from QTH (degrees, valid when passNow)
    float   rangeRateKmps  = 0.0f;   // range rate km/s (+ve = approaching, valid when passNow)

    // Orbital parameters saved at fetch time — used to propagate position analytically
    // each draw frame so az/el/Doppler update smoothly between 30-s API polls.
    int32_t orbitEpoch     = 0;      // Unix time of last fetch
    float   orbitU0        = 0.0f;   // mean anomaly argument at epoch
    float   orbitLambda0   = 0.0f;   // orbital longitude offset at epoch
    float   orbitLon0      = 0.0f;   // ISS longitude at epoch (degrees)
};

// ─── Timezone auto-detect (looked up from Open-Meteo on location save) ───────
/** @brief Result of an auto-detect-timezone lookup (g_tzLookup). */
struct TzLookupResult {
    bool  valid  = false;   // result ready (success or failure)
    bool  failed = false;   // true = lookup failed or no match found
    char  tzName[32] = "";  // matched TZ_LIST human-readable name
    char  tzPosix[48] = ""; // matched TZ_LIST POSIX string
};

extern TzLookupResult   g_tzLookup;
extern volatile bool    g_tzLookupReq;   // true = lookup requested
extern volatile float   g_tzLookupLat;
extern volatile float   g_tzLookupLon;

// ─── AdGuard Home ──────────────────────────────────────────────────────────────
/** @brief DNS statistics returned by AdGuard Home /control/stats. */
struct AdGuardData {
    bool     valid = false;
    bool     running = false;
    uint32_t totalQueries = 0;
    uint32_t blockedQueries = 0;
    uint32_t allowedQueries = 0;
    float    blockedPercent = 0.0f;
    uint32_t lastSuccessMs = 0;
    int      httpCode = 0;
};
extern AdGuardData g_adguard;

// ─── Fetch state tracking ─────────────────────────────────────────────────────
// Written by the fetch task, read by the main loop for status reporting.
// Individual uint8_t writes on a 32-bit CPU are atomic, so no mutex needed.
/** @brief Per-source fetch status (written by the fetch task, read by the loop). */
enum FetchState : uint8_t {
    FS_IDLE   = 0,  // never attempted since boot
    FS_ACTIVE,      // fetch is currently running
    FS_OK,          // last fetch completed successfully
    FS_FAIL,        // last fetch failed (all retries exhausted)
};

/** @brief Index of each data source into the g_fetchState array. */
enum FetchSrc : uint8_t {
    FSRC_WEATHER = 0,
    FSRC_ISS,
    FSRC_BBC,
    FSRC_APPLE,
    FSRC_TRACKER,
    FSRC_ADGUARD,
    FSRC_FINANCE,
    FSRC_CALENDAR,
    FSRC_BAMBU,
    FSRC_COUNT
};

extern volatile FetchState g_fetchState[FSRC_COUNT];

// ─── Globals (defined in main.cpp) ───────────────────────────────────────────
extern WeatherData      g_weather;
extern NewsData         g_bbcNews;
extern NewsData         g_appleNews;
extern TrackerData      g_tracker;
extern FinanceData      g_finance;
extern BambuData        g_bambu;
extern ISSData          g_iss;
extern SemaphoreHandle_t g_dataMutex;
