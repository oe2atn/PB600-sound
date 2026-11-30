// =======================================================================================================
// PB600 SOUND: Einstellungen über USB (Web Serial, Seite "PB600 Sound Setup")
// =======================================================================================================
//
// Zeilenprotokoll, 115200 Baud. Alle Antworten beginnen mit "PB:", andere Ausgaben ignoriert die Seite.
//   ?            -> PB:CFG {json}          aktuelle Werte, Grenzen, Standardwerte
//   S key wert   -> PB:OK key wert         Wert setzen und sofort anwenden (noch nicht gespeichert)
//   W            -> PB:SAVED               im ESP32 speichern (bleibt nach dem Ausschalten)
//   R            -> PB:CFG {json}          gespeicherte Werte neu laden
//   D            -> PB:CFG {json}          Werkseinstellungen anwenden (erst mit W gespeichert)
//   C F / C R    -> PB:CFG {json}          aktuellen Gas-Ausschlag als Endpunkt vorwärts / rückwärts übernehmen
//   L1 / L0      -> PB:LIVE {json} alle 100 ms an / aus
//   A1 / A0      -> PB:WIFI 1 / 0          WLAN-Einstellseite an / aus
//   T gas fn     -> PB:TEST 1              Testmodus ohne Empfänger: Gas- und FN-Puls in µs vorgeben (ab 2.0)
//   T0           -> PB:TEST 0              Testmodus aus (geht auch von selbst aus, 3 s ohne T-Befehl)
//
// WLAN-Einstellseite (ab 1.8): 5x hupen innerhalb von 6 s (LB + linker Stick hoch) schaltet das WLAN
// "PB600-Sound" (Passwort "pb600sound") ein bzw. wieder aus. Seite: http://192.168.4.1 (öffnet sich am Handy
// meist von selbst). Nach 10 Minuten ohne Zugriff und nach jedem Neustart ist das WLAN aus.
// Rückmeldung über den Rückfahrpieper: ein langer Ton = WLAN an, zwei kurze = WLAN aus.
// Werkbank (ab 2.0): Kommt 8 s nach dem Einschalten kein Gas-Signal vom Empfänger, geht das WLAN von selbst an.
//
#pragma once
#ifdef PB600_CONFIG
#include <Preferences.h>
#include <esp_system.h>
#include <WebServer.h>
#include <DNSServer.h>
#include "pb600Page.h"

#define PB600_FW_VERSION "2.1"
#define PB_AP_SSID "PB600-Sound"
#define PB_AP_PASS "pb600sound"
#define PB_AP_TIMEOUT (10UL * 60UL * 1000UL) // WLAN aus nach 10 min ohne Zugriff
#define PB_GESTURE_N 5                        // so oft hupen ...
#define PB_GESTURE_MS 6000                    // ... innerhalb dieser Zeit
#define PB_TEST_TIMEOUT 3000                  // ms ohne Testbefehl, dann ist der Testmodus wieder aus
#define PB_BENCH_MS 8000                      // ohne Empfänger-Signal geht das WLAN nach dieser Zeit von selbst an

enum { K_MASTER, K_IDLE, K_FULL, K_START, K_STOP, K_HORN, K_BEEP, K_RPM, K_RISE, K_FALL, K_FWD, K_REV, K_COUNT };
static const char *const PB_KEY[K_COUNT] = {"master", "idle", "full", "start", "stop", "horn", "beep", "rpm", "rise", "fall", "fwd", "rev"};
static const int16_t PB_MIN[K_COUNT] = {0, 0, 0, 0, 0, 0, 0, 100, 1, 1, 1600, 1000};
static const int16_t PB_MAX[K_COUNT] = {300, 200, 250, 200, 200, 250, 250, 200, 10, 20, 2000, 1400};
static int16_t pbDef[K_COUNT];
static int16_t pbCfg[K_COUNT];
static Preferences pbPrefs;
static bool pbLive = false;
static bool pbStarted = false;
static bool pbPrefsOk = false;
static char pbLine[48];
static uint8_t pbLen = 0;

static void pbApply()
{
  masterVolume = pbCfg[K_MASTER];
  engineIdleVolumePercentage = pbCfg[K_IDLE];
  fullThrottleVolumePercentage = pbCfg[K_FULL];
  startVolumePercentage = pbCfg[K_START];
  shutdownVolumePercentage = pbCfg[K_STOP];
  hornVolumePercentage = pbCfg[K_HORN];
  reversingVolumePercentage = pbCfg[K_BEEP];
  MAX_RPM_PERCENTAGE = pbCfg[K_RPM];
  minSampleInterval = 4000000 / sampleRate * 100 / MAX_RPM_PERCENTAGE;
  acc = pbCfg[K_RISE];
  dec = pbCfg[K_FALL];
  pulseMax[3] = pbCfg[K_FWD]; // Gas-Endpunkte: Vollgas vorwärts / rückwärts = 100 %
  pulseMin[3] = pbCfg[K_REV];
}

// Antworten gehen an USB (Serial) oder in einen Text für die WLAN-Seite
class PbText : public Print
{
public:
  String s;
  size_t write(uint8_t c) override
  {
    s += (char)c;
    return 1;
  }
};

static void pbPrintCfg(Print &out)
{
  out.printf("PB:CFG {\"fw\":\"%s\"", PB600_FW_VERSION);
  for (uint8_t k = 0; k < K_COUNT; k++)
    out.printf(",\"%s\":[%d,%d,%d,%d]", PB_KEY[k], pbCfg[k], PB_MIN[k], PB_MAX[k], pbDef[k]);
  out.print("}\n");
}

// Gespeichert wird ein einziger Block (Version + alle Werte): ein Schreibvorgang statt 13.
struct PbStore
{
  uint16_t ver;
  int16_t v[K_COUNT];
};
#define PB_STORE_VER 2

// Flash-Zugriffe nur bei angehaltener Sound-Wiedergabe (siehe RCES "disableAllInterrupts")
static void pbAudio(bool on)
{
  if (variableTimer == NULL || fixedTimer == NULL)
    return;
  if (on)
  {
    timerWrite(variableTimer, 0); // Zähler zurück, damit der Alarm sicher wieder auslöst
    timerWrite(fixedTimer, 0);
    timerAlarmEnable(variableTimer);
    timerAlarmEnable(fixedTimer);
  }
  else
  {
    timerAlarmDisable(variableTimer);
    timerAlarmDisable(fixedTimer);
  }
}

static void pbLoad()
{
  for (uint8_t k = 0; k < K_COUNT; k++)
    pbCfg[k] = pbDef[k];
  PbStore st;
  pbAudio(false);
  size_t n = pbPrefs.getBytes("cfg", &st, sizeof(st));
  pbAudio(true);
  if (n == sizeof(st) && st.ver == PB_STORE_VER)
    for (uint8_t k = 0; k < K_COUNT; k++)
      pbCfg[k] = constrain(st.v[k], PB_MIN[k], PB_MAX[k]);
  pbApply();
}

static bool pbSave()
{
  PbStore st;
  st.ver = PB_STORE_VER;
  for (uint8_t k = 0; k < K_COUNT; k++)
    st.v[k] = pbCfg[k];
  pbAudio(false);
  size_t n = pbPrefs.putBytes("cfg", &st, sizeof(st));
  PbStore chk;
  size_t r = pbPrefs.getBytes("cfg", &chk, sizeof(chk));
  pbAudio(true);
  bool ok = n == sizeof(st) && r == sizeof(chk) && !memcmp(&st, &chk, sizeof(st));
  Serial.printf("PB:DBG save put=%u get=%u ok=%d free=%u\n", (unsigned)n, (unsigned)r, ok, (unsigned)pbPrefs.freeEntries());
  return ok;
}

static void pb600ConfigBegin()
{
  // Werkseinstellungen (ab 1.9, von Tom im Freien abgestimmt)
  pbDef[K_MASTER] = 130;
  pbDef[K_IDLE] = 110;
  pbDef[K_FULL] = 150;
  pbDef[K_START] = 130;
  pbDef[K_STOP] = 120;
  pbDef[K_HORN] = 90;
  pbDef[K_BEEP] = 130;
  pbDef[K_RPM] = 140;
  pbDef[K_RISE] = 3;
  pbDef[K_FALL] = 3;
  pbDef[K_FWD] = pulseMax[3];
  pbDef[K_REV] = pulseMin[3];
  pbAudio(false);
  pbPrefsOk = pbPrefs.begin("pb600", false);
  pbAudio(true);
  pbLoad();
  Serial.printf("PB:READY %s %d\n", PB600_FW_VERSION, (int)esp_reset_reason());
}

static void pbCommand(char *c, Print &out);

// ---------- Signal-Ton über den Rückfahrpieper ----------
static uint16_t pbBeepPlan[6];   // abwechselnd Ton / Pause in ms
static uint8_t pbBeepIdx = 0, pbBeepLen = 0;
static unsigned long pbBeepT0 = 0;
static void pbSignal(uint8_t n, uint16_t on, uint16_t pause)
{
  pbBeepLen = 0;
  for (uint8_t i = 0; i < n && pbBeepLen < 5; i++)
  {
    pbBeepPlan[pbBeepLen++] = on;
    if (i < n - 1)
      pbBeepPlan[pbBeepLen++] = pause;
  }
  pbBeepIdx = 0;
  pbBeepT0 = millis();
  pbBeep = true;
}
static void pbSignalLoop()
{
  if (pbBeepIdx >= pbBeepLen)
    return;
  if (millis() - pbBeepT0 >= pbBeepPlan[pbBeepIdx])
  {
    pbBeepIdx++;
    pbBeepT0 = millis();
    pbBeep = (pbBeepIdx < pbBeepLen) && !(pbBeepIdx & 1);
  }
}

// ---------- WLAN-Einstellseite ----------
static WebServer pbWeb(80);
static DNSServer pbDns;
static bool pbWifiOn = false, pbWifiOffReq = false;
static unsigned long pbWifiLast = 0;

static void pbWebRoot()
{
  pbWifiLast = millis();
  pbWeb.sendHeader("Cache-Control", "no-store");
  pbWeb.send_P(200, "text/html; charset=utf-8", PB_PAGE);
}

static void pbWebCmd()
{
  pbWifiLast = millis();
  String q = pbWeb.arg("q");
  pbWeb.sendHeader("Cache-Control", "no-store");
  if (q == "live")
  {
    char b[112];
    snprintf(b, sizeof(b), "{\"thr\":%d,\"fn\":%d,\"t\":%d,\"rpm\":%d,\"run\":%d,\"test\":%d}",
             pulseWidthRaw3[3], pulseWidthRaw3[4], currentThrottle, currentRpm, engineRunning ? 1 : 0, pbTest ? 1 : 0);
    pbWeb.send(200, "application/json", b);
    return;
  }
  if (q == "off")
  {
    pbWeb.send(200, "text/plain", "PB:WIFI 0\n");
    pbWifiOffReq = true; // erst nach der Antwort abschalten
    return;
  }
  char c[48];
  q.toCharArray(c, sizeof(c));
  PbText out;
  pbCommand(c, out);
  pbWeb.send(200, "text/plain; charset=utf-8", out.s);
}

static void pbWebOther()
{ // Captive Portal: alles auf die Einstellseite umleiten
  pbWifiLast = millis();
  pbWeb.sendHeader("Location", "http://192.168.4.1/", true);
  pbWeb.send(302, "text/plain", "");
}

static void pbWifi(bool on)
{
  if (on == pbWifiOn)
  {
    Serial.printf("PB:WIFI %d\n", pbWifiOn);
    return;
  }
  if (on)
  {
    WiFi.mode(WIFI_AP);
    WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
    WiFi.softAP(PB_AP_SSID, PB_AP_PASS, 6, 0, 2);
    WiFi.setTxPower(WIFI_POWER_11dBm);
    pbDns.setErrorReplyCode(DNSReplyCode::NoError);
    pbDns.start(53, "*", IPAddress(192, 168, 4, 1));
    static bool routes = false;
    if (!routes)
    {
      pbWeb.on("/", pbWebRoot);
      pbWeb.on("/c", pbWebCmd);
      pbWeb.onNotFound(pbWebOther);
      routes = true;
    }
    pbWeb.begin();
    pbWifiOn = true;
    pbWifiLast = millis();
    pbSignal(1, 1200, 0); // ein langer Ton = WLAN an
  }
  else
  {
    pbWeb.stop();
    pbDns.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_OFF);
    pbWifiOn = false;
    pbSignal(2, 250, 200); // zwei kurze Töne = WLAN aus
  }
  Serial.printf("PB:WIFI %d\n", pbWifiOn);
}

// 5x hupen (FN-Kanal hoch) innerhalb von PB_GESTURE_MS schaltet das WLAN um
static void pbGestureLoop()
{
  static unsigned long t[PB_GESTURE_N];
  static uint8_t n = 0;
  static bool high = false;
  int16_t fn = pulseWidthRaw3[4];
  if (fn < 800 || fn > 2200)
    return; // kein gültiges Signal
  if (!high && fn > 1900)
  {
    high = true;
    for (uint8_t i = PB_GESTURE_N - 1; i > 0; i--)
      t[i] = t[i - 1];
    t[0] = millis();
    if (n < PB_GESTURE_N)
      n++;
    if (n >= PB_GESTURE_N && t[0] - t[PB_GESTURE_N - 1] <= PB_GESTURE_MS)
    {
      n = 0;
      pbWifi(!pbWifiOn);
    }
  }
  else if (high && fn < 1700)
    high = false;
}


// ---------- Testmodus ohne Empfänger ----------
static unsigned long pbTestLast = 0;
static void pbTestEnd()
{
  if (!pbTest)
    return;
  pbTest = false;
  pbTestThr = 1500;
  pbTestFn = 1500;
  // ohne Empfänger bleibt sonst der letzte Testwert stehen: Gas und FN auf Neutral, Motor abstellen
  pulseWidthRaw[THROTTLE] = 1500;
  pulseWidthRaw[HORN] = 1500;
  engineOn = false;
}

static void pbCommand(char *c, Print &out)
{
  while (*c == ' ')
    c++;
  switch (c[0])
  {
  case '?':
    pbPrintCfg(out);
    break;
  case 'S':
  {
    char key[12];
    int val;
    if (sscanf(c + 1, " %11s %d", key, &val) == 2)
      for (uint8_t k = 0; k < K_COUNT; k++)
        if (!strcmp(key, PB_KEY[k]))
        {
          pbCfg[k] = constrain(val, PB_MIN[k], PB_MAX[k]);
          pbApply();
          out.printf("PB:OK %s %d\n", PB_KEY[k], pbCfg[k]);
          return;
        }
    out.print("PB:ERR set\n");
    break;
  }
  case 'W':
    out.print("PB:SAVING\n");
    out.flush();
    if (!pbPrefsOk)
    {
      pbAudio(false);
      pbPrefsOk = pbPrefs.begin("pb600", false);
      pbAudio(true);
    }
    if (pbPrefsOk && pbSave())
      out.print("PB:SAVED\n");
    else
      out.printf("PB:ERR save %d\n", pbPrefsOk ? 2 : 1);
    break;
  case 'R':
    pbLoad();
    pbPrintCfg(out);
    break;
  case 'D':
    for (uint8_t k = 0; k < K_COUNT; k++)
      pbCfg[k] = pbDef[k];
    pbApply();
    pbPrintCfg(out);
    break;
  case 'C':
  {
    char which = 0;
    sscanf(c + 1, " %c", &which);
    int16_t p = pulseWidthRaw3[3];
    if (which == 'F' && p >= PB_MIN[K_FWD] && p <= PB_MAX[K_FWD])
      pbCfg[K_FWD] = p;
    else if (which == 'R' && p >= PB_MIN[K_REV] && p <= PB_MAX[K_REV])
      pbCfg[K_REV] = p;
    else
    {
      out.printf("PB:ERR cal %d\n", p);
      break;
    }
    pbApply();
    pbPrintCfg(out);
    break;
  }
  case 'L':
    pbLive = (c[1] == '1');
    out.printf("PB:LIVEMODE %d\n", pbLive);
    break;
  case 'A':
    pbWifi(c[1] == '1');
    break;
  case 'T':
  { // Testmodus ohne Empfänger: "T <gas µs> <fn µs>", "T0" = aus
    int thr, fn;
    if (sscanf(c + 1, " %d %d", &thr, &fn) == 2)
    {
      pbTestThr = constrain(thr, 900, 2100);
      pbTestFn = constrain(fn, 900, 2100);
      pbTestLast = millis();
      pbTest = true;
      out.print("PB:TEST 1\n");
    }
    else
    {
      pbTestEnd();
      out.print("PB:TEST 0\n");
    }
    break;
  }
  default:
    out.print("PB:ERR cmd\n");
  }
}

void pb600ConfigLoop()
{
  if (!pbStarted)
  { // erst im ersten loop(): setup() hat dann alle Werte berechnet
    pbStarted = true;
    pb600ConfigBegin();
  }
  while (Serial.available() > 0)
  {
    char ch = Serial.read();
    if (ch == '\n' || ch == '\r')
    {
      if (pbLen)
      {
        pbLine[pbLen] = 0;
        pbCommand(pbLine, Serial);
        pbLen = 0;
      }
    }
    else if (pbLen < sizeof(pbLine) - 1)
      pbLine[pbLen++] = ch;
    else
      pbLen = 0; // Müll verwerfen
  }
  pbGestureLoop();
  pbSignalLoop();
  if (pbTest && millis() - pbTestLast > PB_TEST_TIMEOUT)
  { // Seite geschlossen oder Verbindung weg: Testmodus beenden, Motor aus
    pbTestEnd();
    Serial.print("PB:TEST 0\n");
  }
  static bool pbBenchChecked = false;
  if (!pbBenchChecked && millis() > PB_BENCH_MS)
  { // kein Empfänger angesteckt (Werkbank): WLAN einmal von selbst einschalten
    pbBenchChecked = true;
    if (pbRxCount < 100)
      pbWifi(true);
  }
  if (pbWifiOn)
  {
    pbDns.processNextRequest();
    pbWeb.handleClient();
    if (pbWifiOffReq || millis() - pbWifiLast > PB_AP_TIMEOUT)
    {
      pbWifiOffReq = false;
      pbWifi(false);
    }
  }
  static unsigned long lastLive;
  if (pbLive && millis() - lastLive > 100)
  {
    lastLive = millis();
    Serial.printf("PB:LIVE {\"thr\":%d,\"fn\":%d,\"t\":%d,\"rpm\":%d,\"run\":%d,\"test\":%d}\n",
                  pulseWidthRaw3[3], pulseWidthRaw3[4], currentThrottle, currentRpm, engineRunning ? 1 : 0, pbTest ? 1 : 0);
  }
}
#endif
