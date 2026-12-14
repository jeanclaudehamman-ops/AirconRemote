/*
  Aircon remote - Arduino UNO R4 WiFi + IR LED + LG aircon
  ---------------------------------------------------------
  The only part you may want to edit: your aircon remote's ON and OFF
  codes, in the box marked "PUT YOUR AIRCON REMOTE CODES IN HERE".
  Before uploading, put your own secret topic in SECRET_TOPIC below
  (the same one you type into the app's settings).

  FIRST START (Wi-Fi setup):
    1. On your phone, connect to the Wi-Fi network "Aircon-Setup".
    2. Open http://192.168.4.1 in the phone's browser.
    3. Enter your home Wi-Fi name and password and tap Save.
    The Arduino restarts and remembers your Wi-Fi from then on.
    If it can't connect to your Wi-Fi later (new router or password),
    "Aircon-Setup" appears again so you can enter the new details.

  Libraries (Arduino IDE > Library Manager):
    - IRremote           by Armin Joachimsmeyer
    - ArduinoMqttClient  by Arduino

  Wiring:
    IR LED:  Pin 13 -> 100R resistor -> IR LED long leg (+) ; short leg (-) -> GND
    Button:  one leg -> Pin 2 ; other leg -> GND
             (each press switches the aircon/TV, same as the app)
*/

#include <WiFiS3.h>
#include <EEPROM.h>
#include <ArduinoMqttClient.h>
#define DISABLE_CODE_FOR_RECEIVER
#include <IRremote.hpp>

// ---------- Settings ----------
// Your secret topic. The app's "Secret topic" must be exactly the same.
const char SECRET_TOPIC[] = "aircon-CHANGE-ME-to-your-own-secret";   // <-- put your own secret topic here (same as in the app)

const char MQTT_HOST[] = "broker.emqx.io";   // free public broker
const int  MQTT_PORT   = 8883;               // encrypted (TLS)

const uint8_t IR_PIN     = 13;   // IR LED (+ leg via 100R). Pin 13 is also the board's "L" light,
                                 // so you can see it flicker when a signal is sent.
const uint8_t BUTTON_PIN = 2;    // push button: one leg to pin 2, other leg to GND

// =====================================================================
//  >>>>>>>>>>  PUT YOUR AIRCON REMOTE CODES IN HERE  <<<<<<<<<<
// =====================================================================
//  How to get your codes:
//   1. Connect your IR receiver to the Arduino and open
//      File > Examples > IRremote > ReceiveDump. Upload it.
//   2. Open the Serial Monitor (115200 baud), point your aircon remote
//      at the receiver and press ON. Then press OFF.
//   3. For each press it prints a line like:
//        Protocol=LG Address=0x88 Command=0x95 ...
//      Copy the Address and Command numbers into the boxes below.
//   4. If it says Protocol=LG2, set USE_LG2 to true.
//      If it says Protocol=UNKNOWN, use OPTION B (raw codes) instead.
//
//  The numbers below are standard LG codes, so it may already work
//  without changing anything.
// ---------------------------------------------------------------------

// ----- OPTION A: decoded codes (normal) -----
const uint8_t  ON_ADDRESS  = 0x88;     // <-- PUT "Address" from your ON button here
const uint16_t ON_COMMAND  = 0x0095;   // <-- PUT "Command" from your ON button here

const uint8_t  OFF_ADDRESS = 0x88;     // <-- PUT "Address" from your OFF button here
const uint16_t OFF_COMMAND = 0xC005;   // <-- PUT "Command" from your OFF button here

const bool     USE_LG2     = false;    // <-- true if it printed Protocol=LG2

// ----- OPTION B: raw codes (only if Protocol=UNKNOWN) -----
//  ReceiveDump also prints a line like:
//    uint16_t rawData[59] = {3080,9870, 530,1520, ...};
//  Copy ONLY the numbers between { and } into the matching box below,
//  then set USE_RAW to true.
const bool USE_RAW = false;            // <-- set to true to send the raw codes below

const uint16_t ON_RAW[] = {
  0  // <-- PUT the numbers from your ON button here (replace the 0)
};
const uint16_t OFF_RAW[] = {
  0  // <-- PUT the numbers from your OFF button here (replace the 0)
};

// ----- OPTION C: code from your own IR sketch (looks like F847374A) -----
//  Put the code your own IR sketch printed here. Keep "0x" in front,
//  e.g. 0xF847374A. If ON and OFF are the same button, put the same code twice.
//  Then set USE_MY_CODE to true.
const bool     USE_MY_CODE = true;         // <-- set to true after you put your code in

const uint32_t MY_ON_CODE  = 0xE0E040BF;   // <-- PUT YOUR ON CODE HERE
const uint32_t MY_OFF_CODE = 0xE0E040BF;   // <-- PUT YOUR OFF CODE HERE (same as ON if one power button)
// =====================================================================
//  >>>>>>>>>>  END OF THE PART YOU EDIT  <<<<<<<<<<
// =====================================================================

const char SETUP_AP_NAME[] = "Aircon-Setup";
const unsigned long WIFI_TIMEOUT_MS   = 30000;   // give up joining Wi-Fi after 30 s
const unsigned long PORTAL_TIMEOUT_MS = 600000;  // setup page waits 10 min, then retries
// ------------------------------

const String TOPIC_SET    = String(SECRET_TOPIC) + "/set";
const String TOPIC_STATE  = String(SECRET_TOPIC) + "/state";
const String TOPIC_STATUS = String(SECRET_TOPIC) + "/status";

struct WifiConfig {
  uint32_t magic;
  char ssid[33];
  char pass[65];
};
const uint32_t CONFIG_MAGIC = 0xA1C0A1C0;
WifiConfig wifiCfg;

WiFiSSLClient net;
MqttClient mqtt(net);
bool acIsOn = false;   // what the Arduino last sent

// ---------- Saved Wi-Fi ----------
bool loadWifiConfig() {
  EEPROM.get(0, wifiCfg);
  wifiCfg.ssid[32] = '\0';
  wifiCfg.pass[64] = '\0';
  return wifiCfg.magic == CONFIG_MAGIC && wifiCfg.ssid[0] != '\0';
}

void saveWifiConfig(const String& ssid, const String& pass) {
  memset(&wifiCfg, 0, sizeof(wifiCfg));
  wifiCfg.magic = CONFIG_MAGIC;
  ssid.toCharArray(wifiCfg.ssid, sizeof(wifiCfg.ssid));
  pass.toCharArray(wifiCfg.pass, sizeof(wifiCfg.pass));
  EEPROM.put(0, wifiCfg);
}

// ---------- Setup page ----------
String urlDecode(const String& in) {
  String out;
  for (unsigned int i = 0; i < in.length(); i++) {
    char c = in[i];
    if (c == '+') {
      out += ' ';
    } else if (c == '%' && i + 2 < in.length()) {
      char hex[3] = { in[i + 1], in[i + 2], '\0' };
      out += (char)strtol(hex, NULL, 16);
      i += 2;
    } else {
      out += c;
    }
  }
  return out;
}

String formValue(const String& body, const String& key) {
  String all = "&" + body + "&";
  String find = "&" + key + "=";
  int start = all.indexOf(find);
  if (start < 0) return "";
  start += find.length();
  int end = all.indexOf('&', start);
  return urlDecode(all.substring(start, end));
}

void sendPage(WiFiClient& client, const char* message) {
  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/html; charset=utf-8");
  client.println("Connection: close");
  client.println();
  client.println("<!DOCTYPE html><html><head><meta charset='utf-8'>"
                 "<meta name='viewport' content='width=device-width,initial-scale=1'>"
                 "<title>Aircon setup</title><style>"
                 "body{font-family:system-ui,sans-serif;background:#0e1116;color:#f2f4f7;margin:0;padding:24px}"
                 "h1{font-size:28px;margin:0 0 8px}p{color:#8b93a1}"
                 "label{display:block;margin:16px 0 6px;color:#8b93a1}"
                 "input{width:100%;box-sizing:border-box;height:48px;border-radius:12px;border:1px solid #262c36;"
                 "background:#171b22;color:#f2f4f7;font-size:16px;padding:0 14px}"
                 "button{margin-top:24px;width:100%;height:52px;border:0;border-radius:14px;background:#0a5cff;"
                 "color:#fff;font-size:18px;font-weight:700}</style></head><body>"
                 "<h1>Aircon setup</h1>");
  client.print("<p>");
  client.print(message);
  client.println("</p>"
                 "<form method='POST' action='/save'>"
                 "<label for='s'>Home Wi-Fi name</label><input id='s' name='s' maxlength='32' autocapitalize='off' autocorrect='off' required>"
                 "<label for='p'>Wi-Fi password</label><input id='p' name='p' type='password' maxlength='64'>"
                 "<button type='submit'>Save</button></form></body></html>");
}

void runSetupPortal() {
  Serial.println();
  Serial.println("=== Wi-Fi setup ===");
  Serial.print("On your phone, join the Wi-Fi \"");
  Serial.print(SETUP_AP_NAME);
  Serial.println("\" and open http://192.168.4.1");

  WiFi.disconnect();
  if (WiFi.beginAP(SETUP_AP_NAME) != WL_AP_LISTENING) {
    Serial.println("Could not start the setup network. Restarting...");
    delay(3000);
    NVIC_SystemReset();
  }
  delay(2000);

  WiFiServer server(80);
  server.begin();
  unsigned long started = millis();

  while (millis() - started < PORTAL_TIMEOUT_MS) {
    WiFiClient client = server.available();
    if (!client) { delay(10); continue; }

    String requestLine = client.readStringUntil('\n');
    int contentLength = 0;
    while (client.connected()) {
      String header = client.readStringUntil('\n');
      header.trim();
      if (header.length() == 0) break;
      String lower = header;
      lower.toLowerCase();
      if (lower.startsWith("content-length:")) contentLength = header.substring(15).toInt();
    }

    if (requestLine.startsWith("POST /save")) {
      String body;
      unsigned long t = millis();
      while ((int)body.length() < contentLength && millis() - t < 3000) {
        if (client.available()) body += (char)client.read();
      }
      String ssid = formValue(body, "s");
      String pass = formValue(body, "p");
      if (ssid.length() > 0) {
        saveWifiConfig(ssid, pass);
        sendPage(client, "Saved. The Arduino is restarting and joining your Wi-Fi. You can close this page.");
        client.stop();
        Serial.print("Saved Wi-Fi: ");
        Serial.println(ssid);
        delay(1500);
        NVIC_SystemReset();
      }
      sendPage(client, "Please enter your Wi-Fi name.");
    } else {
      sendPage(client, "Enter your home Wi-Fi so the Arduino can reach the Aircon app.");
    }
    delay(50);
    client.stop();
  }

  Serial.println("Setup timed out. Restarting to try the saved Wi-Fi again...");
  delay(1000);
  NVIC_SystemReset();
}

// ---------- Wi-Fi and cloud ----------
bool joinWifi() {
  Serial.print("Joining Wi-Fi ");
  Serial.println(wifiCfg.ssid);
  unsigned long started = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - started < WIFI_TIMEOUT_MS) {
    WiFi.begin(wifiCfg.ssid, wifiCfg.pass);
    delay(3000);
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Wi-Fi OK, IP: ");
    Serial.println(WiFi.localIP());
    return true;
  }
  return false;
}

void publishRetained(const String& topic, const char* msg) {
  mqtt.beginMessage(topic, true, 1);
  mqtt.print(msg);
  mqtt.endMessage();
}

void connectCloud() {
  mqtt.setId(String(SECRET_TOPIC) + "-r4");
  mqtt.setKeepAliveInterval(30 * 1000L);

  // If the Arduino drops off, the broker tells the app it is offline.
  mqtt.beginWill(TOPIC_STATUS, true, 1);
  mqtt.print("offline");
  mqtt.endWill();

  while (!mqtt.connect(MQTT_HOST, MQTT_PORT)) {
    Serial.print("Cloud connection failed, error ");
    Serial.println(mqtt.connectError());
    if (WiFi.status() != WL_CONNECTED) joinWifi();
    delay(5000);
  }
  Serial.println("Cloud connected. Ready for the app.");
  mqtt.subscribe(TOPIC_SET, 1);
  publishRetained(TOPIC_STATUS, "online");
}

// ---------- Aircon ----------
void sendAircon(bool on) {
  if (USE_MY_CODE) {
    uint32_t code = on ? MY_ON_CODE : MY_OFF_CODE;
    if ((code >> 20) == 0x88) {
      IrSender.sendLGRaw(code);                       // LG codes start with 88
    } else if ((code >> 24) == ((code >> 16) & 0xFF)) {
      IrSender.sendSamsungMSB(code, 32);              // Samsung codes repeat their first byte, e.g. E0E0....
    } else {
      IrSender.sendNECMSB(code, 32);                  // standard 32-bit code
    }
    return;
  }
  if (USE_RAW) {
    if (on) IrSender.sendRaw(ON_RAW,  sizeof(ON_RAW)  / sizeof(ON_RAW[0]),  38);
    else    IrSender.sendRaw(OFF_RAW, sizeof(OFF_RAW) / sizeof(OFF_RAW[0]), 38);
    return;
  }
  uint8_t  address = on ? ON_ADDRESS : OFF_ADDRESS;
  uint16_t command = on ? ON_COMMAND : OFF_COMMAND;
  if (USE_LG2) IrSender.sendLG2(address, command, 0);
  else         IrSender.sendLG(address, command, 0);
}

void handleCommand(String msg) {
  msg.trim();
  msg.toUpperCase();
  if (msg == "ON") {
    acIsOn = true;
    sendAircon(true);
    publishRetained(TOPIC_STATE, "ON");
    Serial.println("Aircon ON sent");
  } else if (msg == "OFF") {
    acIsOn = false;
    sendAircon(false);
    publishRetained(TOPIC_STATE, "OFF");
    Serial.println("Aircon OFF sent");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  IrSender.begin(IR_PIN, DISABLE_LED_FEEDBACK, 0);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  if (!loadWifiConfig()) {
    Serial.println("No Wi-Fi saved yet.");
    runSetupPortal();          // restarts the board when done
  }
  if (!joinWifi()) {
    Serial.println("Could not join the saved Wi-Fi.");
    runSetupPortal();          // restarts the board when done
  }
  connectCloud();
}

// Push button: each press switches the aircon (works like the app).
void checkButton() {
  static bool lastPressed = false;
  static unsigned long lastChange = 0;
  bool pressed = digitalRead(BUTTON_PIN) == LOW;
  if (pressed != lastPressed && millis() - lastChange > 50) {
    lastChange = millis();
    lastPressed = pressed;
    if (pressed) {
      acIsOn = !acIsOn;
      sendAircon(acIsOn);
      Serial.println(acIsOn ? "Button: ON sent" : "Button: OFF sent");
      if (mqtt.connected()) publishRetained(TOPIC_STATE, acIsOn ? "ON" : "OFF");
    }
  }
}

void loop() {
  checkButton();
  if (WiFi.status() != WL_CONNECTED) {
    if (!joinWifi()) {
      delay(5000);
      return;
    }
  }
  if (!mqtt.connected()) connectCloud();

  int size = mqtt.parseMessage();   // also keeps the connection alive
  if (size > 0 && mqtt.messageTopic() == TOPIC_SET) {
    String msg;
    while (mqtt.available()) msg += (char)mqtt.read();
    handleCommand(msg);
  }
}
