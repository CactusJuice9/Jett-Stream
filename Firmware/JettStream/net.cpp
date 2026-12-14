#include "net.h"
#include "settings.h"
#include "motors.h"
#include "tcode.h"
#include "lovense.h"
#include "config.h"
#include "webpage.h"
#include <WiFi.h>
#include <WiFiUdp.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <mbedtls/sha1.h>
#include <mbedtls/base64.h>

namespace Net {

static WebServer web(80);
static WiFiUDP udp;
static bool started = false, apOn = false, mdnsOn = false;
static uint32_t staStart = 0;
static IPAddress replyIp;
static uint16_t replyPort = 0;
static String apName;

// ------------------------------------------------------------------ TCode over WebSocket (ws://<host>/ws)
// MultiFunPlayer's "WebSocket" output (TCodeESP32's default). The built-in web server hands the
// connection over: /ws answers the upgrade itself and keeps the socket; frames are parsed here.
struct WsClient {
  NetworkClient c;
  bool used = false;
  uint8_t buf[1024];
  size_t n = 0;
  uint32_t lastRx = 0;
};
static const int WS_MAX = 2;
static WsClient ws[WS_MAX];
static WsClient* wsCur = nullptr;    // client whose message is being processed (for replies)

static void wsSend(WsClient& w, uint8_t opcode, const uint8_t* data, size_t len) {
  uint8_t h[4];
  size_t hl = 2;
  h[0] = 0x80 | opcode;
  if (len < 126) h[1] = (uint8_t)len;
  else { h[1] = 126; h[2] = len >> 8; h[3] = len & 0xFF; hl = 4; }
  w.c.write(h, hl);
  if (len) w.c.write(data, len);
}
static void wsReply(const String& s) { if (wsCur) wsSend(*wsCur, 1, (const uint8_t*)s.c_str(), s.length()); }

static void wsClose(WsClient& w, const char* why) {
  if (!w.used) return;
  w.c.stop();
  w.used = false;
  w.n = 0;
  if (cfg.debug >= 1) Serial.printf("[NET] WebSocket client closed (%s)\n", why);
}

static void hWebSocket() {
  String key = web.header("Sec-WebSocket-Key");
  if (!key.length() || web.header("Upgrade").indexOf("ebsocket") < 0) {
    web.send(400, "text/plain", "WebSocket endpoint: connect with ws://");
    return;
  }
  int slot = -1;
  for (int i = 0; i < WS_MAX; i++) if (!ws[i].used || !ws[i].c.connected()) { slot = i; break; }
  if (slot < 0) { web.send(503, "text/plain", "too many WebSocket clients"); return; }
  if (ws[slot].used) wsClose(ws[slot], "replaced");

  String src = key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
  uint8_t sha[20];
  mbedtls_sha1((const unsigned char*)src.c_str(), src.length(), sha);
  unsigned char acc[32];
  size_t olen = 0;
  mbedtls_base64_encode(acc, sizeof(acc), &olen, sha, 20);
  acc[olen] = 0;

  WsClient& w = ws[slot];
  w.c = web.client();                 // keep the socket: the web server only drops its own reference
  w.c.setNoDelay(true);
  w.c.print(String("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                   "Sec-WebSocket-Accept: ") + (const char*)acc + "\r\n\r\n");
  w.used = true;
  w.n = 0;
  w.lastRx = millis();
  Serial.printf("[NET] WebSocket TCode client connected from %s\n", w.c.remoteIP().toString().c_str());
}

static void wsText(WsClient& w, const uint8_t* p, size_t len) {
  String all;
  all.reserve(len);
  for (size_t i = 0; i < len; i++) all += (char)p[i];
  wsCur = &w;
  int start = 0;
  while (start < (int)all.length()) {
    int nl = all.indexOf('\n', start);
    String l = all.substring(start, nl < 0 ? all.length() : nl);
    l.trim();
    if (l.length()) TCode::line(l, wsReply);
    if (nl < 0) break;
    start = nl + 1;
  }
  wsCur = nullptr;
}

static void wsLoop() {
  for (int i = 0; i < WS_MAX; i++) {
    WsClient& w = ws[i];
    if (!w.used) continue;
    if (!w.c.connected()) { wsClose(w, "disconnected"); continue; }
    int av = w.c.available();
    while (av > 0 && w.n < sizeof(w.buf)) {
      int r = w.c.read(w.buf + w.n, min((size_t)av, sizeof(w.buf) - w.n));
      if (r <= 0) break;
      w.n += r;
      av = w.c.available();
      w.lastRx = millis();
    }
    // parse every complete frame in the buffer
    while (w.n >= 2) {
      uint8_t op = w.buf[0] & 0x0F;
      bool masked = w.buf[1] & 0x80;
      size_t len = w.buf[1] & 0x7F, hl = 2;
      if (len == 126) { if (w.n < 4) break; len = (w.buf[2] << 8) | w.buf[3]; hl = 4; }
      else if (len == 127) { wsClose(w, "frame too large"); break; }
      if (masked) hl += 4;
      if (hl + len > sizeof(w.buf)) { wsClose(w, "frame too large"); break; }
      if (w.n < hl + len) break;
      uint8_t* p = w.buf + hl;
      if (masked) { const uint8_t* mk = w.buf + hl - 4; for (size_t k = 0; k < len; k++) p[k] ^= mk[k & 3]; }
      if (op == 1 || op == 2 || op == 0) wsText(w, p, len);
      else if (op == 9) wsSend(w, 10, p, len);                 // ping -> pong
      else if (op == 8) { wsSend(w, 8, p, len < 2 ? len : 2); wsClose(w, "closed by client"); break; }
      size_t used = hl + len;
      memmove(w.buf, w.buf + used, w.n - used);
      w.n -= used;
    }
  }
}

static void udpReply(const String& s) {
  udp.beginPacket(replyIp, replyPort);
  udp.print(s);
  udp.endPacket();
}

static void startAp() {
  if (apOn) return;
  WiFi.mode(cfg.ssid.length() ? WIFI_AP_STA : WIFI_AP);
  String pw = cfg.apPass.length() >= 8 ? cfg.apPass : String(DEF_AP_PASS);
  WiFi.softAP(apName.c_str(), pw.c_str());
  apOn = true;
  Serial.printf("[NET] setup hotspot '%s' (password '%s') -> http://%s\n", apName.c_str(),
                pw == DEF_AP_PASS ? pw.c_str() : "(custom)", WiFi.softAPIP().toString().c_str());
}

String status() {
  String s;
  if (!started) return "off";
  if (WiFi.status() == WL_CONNECTED) s = "'" + cfg.ssid + "' " + WiFi.localIP().toString() + " (" + cfg.hostname + ".local)";
  else if (cfg.ssid.length()) s = "connecting to '" + cfg.ssid + "'";
  else s = "no WiFi configured";
  if (apOn) s += " | hotspot '" + apName + "' " + WiFi.softAPIP().toString();
  return s;
}

// ------------------------------------------------------------------ web handlers
static void hStatus() {
  uint32_t tcAt = Motors::lastActivity(Motors::SRC_TCODE);
  long tcAge = tcAt ? (long)(millis() - tcAt) : -1;
  String j = "{\"app\":" + String(Lovense::connected() ? "true" : "false") +
             ",\"tcAge\":" + tcAge + ",\"lock\":" + Motors::lockMode() +
             ",\"switch\":" + (cfg.switchPin >= 0 ? "true" : "false") +
             ",\"m\":[" + String(Motors::level(0), 3) + "," + String(Motors::level(1), 3) + "]" +
             ",\"p\":[" + String(Motors::powerPct(0)) + "," + String(Motors::powerPct(1)) + "]" +
             ",\"o\":[\"" + Motors::srcName(Motors::owner(0)) + "\",\"" + Motors::srcName(Motors::owner(1)) + "\"]" +
             ",\"toy\":" + cfg.toy + ",\"host\":\"" + cfg.hostname + "\",\"udp\":" + cfg.udpPort + ",\"wifi\":\"" + status() + "\",\"version\":\"" JETT_VERSION "\"}";
  web.send(200, "application/json", j);
}

static void hSet() {
  String msg;
  Settings::set(web.arg("key"), web.arg("value"), msg);
  Serial.println("[WEB] " + msg);
  web.send(msg.startsWith("OK") ? 200 : 400, "text/plain", msg);
}

static void hMotor() {
  int m = web.arg("m").toInt();
  float v = web.arg("v").toFloat();
  Motors::set(m, v, 0, Motors::SRC_LOCAL);
  web.send(200, "text/plain", "OK");
}

static void hUploadDone() {
  bool ok = !Update.hasError();
  web.send(ok ? 200 : 500, "text/plain", ok ? "Update OK - rebooting" : String("Update failed: ") + Update.errorString());
  if (ok) { delay(500); ESP.restart(); }
}

static void hUpload() {
  HTTPUpload& up = web.upload();
  if (up.status == UPLOAD_FILE_START) {
    Motors::stopAll("firmware update");
    Serial.printf("[WEB] firmware upload: %s\n", up.filename.c_str());
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) Serial.printf("[WEB] update begin failed: %s\n", Update.errorString());
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (Update.isRunning() && Update.write(up.buf, up.currentSize) != up.currentSize)
      Serial.printf("[WEB] update write failed: %s\n", Update.errorString());
  } else if (up.status == UPLOAD_FILE_END) {
    if (Update.end(true)) Serial.printf("[WEB] update OK, %u bytes\n", (unsigned)up.totalSize);
    else Serial.printf("[WEB] update failed: %s\n", Update.errorString());
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
  }
}

// ------------------------------------------------------------------ setup / loop
void begin() {
  if (!cfg.wifi) { Serial.println("[NET] WiFi disabled (setting wifi = 0)"); return; }
  apName = "Jett-Stream-Setup";
  WiFi.persistent(false);
  WiFi.setHostname(cfg.hostname.c_str());
  if (cfg.ssid.length()) {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str());
    staStart = millis();
    Serial.printf("[NET] connecting to '%s'...\n", cfg.ssid.c_str());
  } else {
    Serial.println("[NET] no WiFi configured: !set ssid <name> + !set pass <password>, or use the hotspot");
    startAp();
  }

  web.on("/", HTTP_GET, [] { web.send_P(200, "text/html", WEB_PAGE); });
  web.on("/api/status", HTTP_GET, hStatus);
  web.on("/api/settings", HTTP_GET, [] { web.send(200, "application/json", Settings::json()); });
  web.on("/api/set", HTTP_POST, hSet);
  web.on("/api/motor", HTTP_GET, hMotor);
  web.on("/api/stop", HTTP_GET, [] { Motors::stopAll("web page"); web.send(200, "text/plain", "OK"); });
  web.on("/api/reboot", HTTP_GET, [] {
    web.send(200, "text/plain", "rebooting");
    delay(200);
    Lovense::disconnectApp();
    ESP.restart();
  });
  web.on("/update", HTTP_POST, hUploadDone, hUpload);
  web.on("/ws", HTTP_GET, hWebSocket);
  const char* hdrs[] = {"Upgrade", "Sec-WebSocket-Key"};
  web.collectHeaders(hdrs, 2);
  web.onNotFound([] { web.sendHeader("Location", "/"); web.send(302, "text/plain", ""); });
  web.begin();
  udp.begin(cfg.udpPort);
  started = true;
}

void loop() {
  if (!started) return;
  web.handleClient();
  wsLoop();

  // station connected: start mDNS once; can't connect for 30 s: also open the setup hotspot
  if (WiFi.status() == WL_CONNECTED) {
    if (!mdnsOn) {
      Serial.printf("[NET] WiFi connected: http://%s  (http://%s.local)  TCode: UDP port %d, ws://%s.local/ws\n",
                    WiFi.localIP().toString().c_str(), cfg.hostname.c_str(), cfg.udpPort, cfg.hostname.c_str());
      if (MDNS.begin(cfg.hostname.c_str())) {
        MDNS.addService("http", "tcp", 80);
        MDNS.addService("tcode", "udp", cfg.udpPort);
        mdnsOn = true;
      }
    }
  } else if (cfg.ssid.length() && !apOn && millis() - staStart > 30000) {
    Serial.println("[NET] can't reach the WiFi network - opening the setup hotspot too");
    startAp();
  }

  // TCode over UDP: each packet holds one or more newline-separated lines
  int n = udp.parsePacket();
  while (n > 0) {
    static char buf[512];
    int len = udp.read(buf, sizeof(buf) - 1);
    if (len > 0) {
      buf[len] = 0;
      replyIp = udp.remoteIP();
      replyPort = udp.remotePort();
      char* save = nullptr;
      for (char* l = strtok_r(buf, "\r\n", &save); l; l = strtok_r(nullptr, "\r\n", &save)) TCode::line(String(l), udpReply);
    }
    n = udp.parsePacket();
  }
}

}  // namespace Net
