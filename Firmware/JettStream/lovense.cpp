#include "lovense.h"
#include "settings.h"
#include "motors.h"
#include <NimBLEDevice.h>
#include <deque>

namespace Lovense {

static NimBLEServer* server = nullptr;
static NimBLECharacteristic* txChr = nullptr;
static volatile bool isConnected = false;
static volatile bool connectEvt = false, disconnectEvt = false;
static volatile int discReason = 0;
static String idStr;

// BLE callbacks run in the NimBLE task: they only copy data into a FreeRTOS queue,
// everything else happens in loop().
struct RxMsg { uint16_t n; char s[244]; };
static QueueHandle_t rxQ = nullptr;
static std::deque<String> txQ;           // only touched from loop()
static uint32_t lastTx = 0;

// ring buffer of recent app traffic (!lvlog)
static const int LOGN = 120;
static String trafficLog[LOGN];
static int logHead = 0, logCount = 0;
static void logTraffic(const char* dir, const String& s) {
  trafficLog[logHead] = String(millis()) + " " + dir + " " + s;
  logHead = (logHead + 1) % LOGN;
  if (logCount < LOGN) logCount++;
}
void printLog() {
  Serial.println("---- recent Lovense app traffic (ms since boot) ----");
  for (int i = 0; i < logCount; i++) Serial.println("  " + trafficLog[(logHead - logCount + i + LOGN) % LOGN]);
  if (!logCount) Serial.println("  (none)");
}

bool connected() { return isConnected; }
const char* toyName() { return cfg.toy == 1 ? "Diamo" : "Edge"; }
String typeCode() { return cfg.lvType.length() ? cfg.lvType : String(cfg.toy == 1 ? "R" : "P"); }

void disconnectApp() {
  if (!server || !isConnected) return;
  for (uint16_t h : server->getPeerDevices()) server->disconnect(h);
  uint32_t t0 = millis();
  while (isConnected && millis() - t0 < 1000) delay(10);
  Serial.println("[LV] app disconnected by Jett-Stream");
}
String toyId() { return idStr; }

class RxCB : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* c, NimBLEConnInfo&) override {
    if (!rxQ) return;
    std::string v = c->getValue();
    RxMsg msg;
    msg.n = v.size() < sizeof(msg.s) - 1 ? v.size() : sizeof(msg.s) - 1;
    memcpy(msg.s, v.data(), msg.n);
    msg.s[msg.n] = 0;
    xQueueSend(rxQ, &msg, 0);
  }
};
static RxCB rxCB;

class ServerCB : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer*, NimBLEConnInfo&) override { isConnected = true; connectEvt = true; }
  void onDisconnect(NimBLEServer*, NimBLEConnInfo&, int reason) override {
    isConnected = false; discReason = reason; disconnectEvt = true;
  }
};
static ServerCB serverCB;

static String deriveUuid(const String& svc, const char* idx) {   // xxxx0001-... -> xxxx0002-...
  String u = svc;
  if (u.length() >= 8) for (int i = 0; i < 4; i++) u.setCharAt(4 + i, idx[i]);
  return u;
}

static void reply(const String& s, bool injected) {
  if (injected) { Serial.printf("[LV-SIM] reply: %s\n", s.c_str()); return; }
  if (!s.startsWith("OK")) logTraffic("<-", s);
  txQ.push_back(s);
  if (cfg.debug >= 2) Serial.printf("[LV->APP] %s\n", s.c_str());
}

static int argInt(const String& cmd) {               // value after the first ':'
  int c = cmd.indexOf(':');
  if (c < 0) return -1;
  String v = cmd.substring(c + 1);
  v.trim();
  if (!v.length() || !isdigit(v[0])) return -1;
  return v.toInt();
}

static void vibe(int motor, int lvl) {               // motor -1 = both; lvl 0..20
  float f = constrain(lvl, 0, 20) / 20.0f;
  bool ok = true;
  if (motor < 0) { ok = Motors::set(0, f, 0, Motors::SRC_LOVENSE); Motors::set(1, f, 0, Motors::SRC_LOVENSE); }
  else ok = Motors::set(motor, f, 0, Motors::SRC_LOVENSE);
  if (!ok && cfg.debug >= 1) Serial.println("[LV] ignored: Lovense is locked out (source setting / switch)");
}

static void handleOne(String raw, bool injected) {
  raw.trim();
  if (!raw.length()) return;
  // A ",<tag>" suffix must be echoed back before the ';' of the reply.
  String cmd = raw, tag = "";
  int comma = raw.indexOf(',');
  if (comma >= 0) { cmd = raw.substring(0, comma); tag = raw.substring(comma); }
  Motors::noteActivity(Motors::SRC_LOVENSE);
  if (!injected) logTraffic("->", raw);
  bool stream = cmd.startsWith("Vibrate") || cmd == "Battery";
  if (cfg.debug >= 2 || (cfg.debug >= 1 && !stream) || injected) Serial.printf("[APP->LV] %s\n", raw.c_str());

  if (cmd == "DeviceType") {
    reply(typeCode() + ":" + cfg.lvFw + ":" + idStr + ";", injected);
  } else if (cmd == "Battery") {
    reply("100" + tag + ";", injected);
  } else if (cmd == "Status") {
    reply("2" + tag + ";", injected);
  } else if (cmd == "PowerOff") {
    reply("OK" + tag + ";", injected);
    Motors::stopSource(Motors::SRC_LOVENSE, "app PowerOff");
  } else if (cmd.startsWith("Vibrate1:") || cmd.startsWith("Vibrate2:") || cmd.startsWith("Vibrate:")) {
    int lvl = argInt(cmd);
    reply("OK" + tag + ";", injected);
    // Diamo has one motor: every Vibrate command drives both (each with its own scale / offset)
    if (lvl >= 0) vibe(cfg.toy != 0 ? -1 : cmd[7] == '1' ? 0 : cmd[7] == '2' ? 1 : -1, lvl);
  } else if (cmd == "GetLight") {
    reply("Light:1" + tag + ";", injected);
  } else if (cmd == "GetAS") {
    reply("AutoSwith:0:0" + tag + ";", injected);
  } else {
    // Real toys answer unsupported commands with "unkown,<command>;" (sic - Lovense's spelling).
    reply("unkown," + raw + ";", injected);
    if (cfg.debug >= 1) Serial.printf("[LV] unsupported command '%s' (answered unkown)\n", raw.c_str());
  }
}

static void handleWrite(const char* s, bool injected) {
  String all = s;
  int start = 0;
  while (start < (int)all.length()) {
    int semi = all.indexOf(';', start);
    if (semi < 0) { handleOne(all.substring(start), injected); break; }
    handleOne(all.substring(start, semi), injected);
    start = semi + 1;
  }
}

void inject(const String& cmds) { handleWrite(cmds.c_str(), true); }

void begin() {
  rxQ = xQueueCreate(24, sizeof(RxMsg));

  std::string a = NimBLEDevice::getAddress().toString();   // "aa:bb:cc:dd:ee:ff"
  idStr = "";
  for (char ch : a) if (ch != ':') idStr += (char)toupper(ch);
  if (cfg.lvId.length() == 12) { idStr = cfg.lvId; idStr.toUpperCase(); }

  server = NimBLEDevice::createServer();
  server->setCallbacks(&serverCB);
  server->advertiseOnDisconnect(true);

  String svcU = cfg.lvSvc;
  NimBLEService* svc = server->createService(svcU.c_str());
  NimBLECharacteristic* rx = svc->createCharacteristic(deriveUuid(svcU, "0002").c_str(),
                                                       NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
  rx->setCallbacks(&rxCB);
  txChr = svc->createCharacteristic(deriveUuid(svcU, "0003").c_str(), NIMBLE_PROPERTY::NOTIFY);
  server->start();

  NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
  NimBLEAdvertisementData ad, sr;
  ad.setFlags(BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP);
  ad.addServiceUUID(NimBLEUUID(svcU.c_str()));
  sr.setName(cfg.lvName.c_str());
  adv->setAdvertisementData(ad);
  adv->setScanResponseData(sr);
  adv->enableScanResponse(true);
  adv->start();
  Serial.printf("[LV] advertising as '%s' = Lovense %s (type %s, id %s)\n", cfg.lvName.c_str(), toyName(), typeCode().c_str(), idStr.c_str());
}

void loop() {
  if (connectEvt) { connectEvt = false; logTraffic("**", "app connected"); Serial.println("[LV] Lovense app CONNECTED"); }
  if (disconnectEvt) {
    disconnectEvt = false;
    txQ.clear();
    logTraffic("**", "app disconnected, reason " + String(discReason));
    Serial.printf("[LV] Lovense app disconnected (reason %d)\n", discReason);
    Motors::stopSource(Motors::SRC_LOVENSE, "app disconnected");
    NimBLEDevice::startAdvertising();
  }

  RxMsg msg;
  int budget = 8;
  while (budget-- && rxQ && xQueueReceive(rxQ, &msg, 0) == pdTRUE) handleWrite(msg.s, false);

  // replies are paced so a burst never overruns the phone
  if (!txQ.empty() && millis() - lastTx >= 8) {
    if (isConnected && txChr) {
      const String& s = txQ.front();
      txChr->notify((const uint8_t*)s.c_str(), s.length());
    }
    txQ.pop_front();
    lastTx = millis();
  }
}

}  // namespace Lovense
