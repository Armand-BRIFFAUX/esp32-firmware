#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>

// ======== A MODIFIER ========
const char *WIFI_SSID = "Revaw";
const char *WIFI_PASSWORD = "azertyuiop";
const char *MQTT_HOST = "mqtt-test.revaw.fr";
const int MQTT_PORT = 8883;
const char *MQTT_USER = "revaw";
const char *MQTT_PASSWORD = "mq1103tt";
// ============================

const char *CA_CERT = R"EOF(-----BEGIN CERTIFICATE-----
MIIEVjCCAj6gAwIBAgIQY5WTY8JOcIJxWRi/w9ftVjANBgkqhkiG9w0BAQsFADBP
MQswCQYDVQQGEwJVUzEpMCcGA1UEChMgSW50ZXJuZXQgU2VjdXJpdHkgUmVzZWFy
Y2ggR3JvdXAxFTATBgNVBAMTDElTUkcgUm9vdCBYMTAeFw0yNDAzMTMwMDAwMDBa
Fw0yNzAzMTIyMzU5NTlaMDIxCzAJBgNVBAYTAlVTMRYwFAYDVQQKEw1MZXQncyBF
bmNyeXB0MQswCQYDVQQDEwJFODB2MBAGByqGSM49AgEGBSuBBAAiA2IABNFl8l7c
S7QMApzSsvru6WyrOq44ofTUOTIzxULUzDMMNMchIJBwXOhiLxxxs0LXeb5GDcHb
R6EToMffgSZjO9SNHfY9gjMy9vQr5/WWOrQTZxh7az6NSNnq3u2ubT6HTKOB+DCB
9TAOBgNVHQ8BAf8EBAMCAYYwHQYDVR0lBBYwFAYIKwYBBQUHAwIGCCsGAQUFBwMB
MBIGA1UdEwEB/wQIMAYBAf8CAQAwHQYDVR0OBBYEFI8NE6L2Ln7RUGwzGDhdWY4j
cpHKMB8GA1UdIwQYMBaAFHm0WeZ7tuXkAXOACIjIGlj26ZtuMDIGCCsGAQUFBwEB
BCYwJDAiBggrBgEFBQcwAoYWaHR0cDovL3gxLmkubGVuY3Iub3JnLzATBgNVHSAE
DDAKMAgGBmeBDAECATAnBgNVHR8EIDAeMBygGqAYhhZodHRwOi8veDEuYy5sZW5j
ci5vcmcvMA0GCSqGSIb3DQEBCwUAA4ICAQBnE0hGINKsCYWi0Xx1ygxD5qihEjZ0
RI3tTZz1wuATH3ZwYPIp97kWEayanD1j0cDhIYzy4CkDo2jB8D5t0a6zZWzlr98d
AQFNh8uKJkIHdLShy+nUyeZxc5bNeMp1Lu0gSzE4McqfmNMvIpeiwWSYO9w82Ob8
otvXcO2JUYi3svHIWRm3+707DUbL51XMcY2iZdlCq4Wa9nbuk3WTU4gr6LY8MzVA
aDQG2+4U3eJ6qUF10bBnR1uuVyDYs9RhrwucRVnfuDj29CMLTsplM5f5wSV5hUpm
Uwp/vV7M4w4aGunt74koX71n4EdagCsL/Yk5+mAQU0+tue0JOfAV/R6t1k+Xk9s2
HMQFeoxppfzAVC04FdG9M+AC2JWxmFSt6BCuh3CEey3fE52Qrj9YM75rtvIjsm/1
Hl+u//Wqxnu1ZQ4jpa+VpuZiGOlWrqSP9eogdOhCGisnyewWJwRQOqK16wiGyZeR
xs/Bekw65vwSIaVkBruPiTfMOo0Zh4gVa8/qJgMbJbyrwwG97z/PRgmLKCDl8z3d
tA0Z7qq7fta0Gl24uyuB05dqI5J1LvAzKuWdIjT1tP8qCoxSE/xpix8hX2dt3h+/
jujUgFPFZ0EVZ0xSyBNRF3MboGZnYXFUxpNjTWPKpagDHJQmqrAcDmWJnMsFY3jS
u1igv3OefnWjSQ==
-----END CERTIFICATE-----
)EOF";

// LEDs
#define LED_RED 5
#define LED_YEL 4
#define LED_GRN 2
#define LED_BLU 13

// Boutons
#define BTN_RED 18
#define BTN_YEL 19
#define BTN_GRN 16
#define BTN_BLU 17

#define TIMEOUT_MS 10000

// MQTT
WiFiClientSecure espClient;
PubSubClient mqtt(espClient);

// État : accès autorisé ou non
bool accesAutorise = false;

unsigned long heureAcces = 0;

// États précédents des boutons (pour détecter le front descendant)
bool lastBtnRed = HIGH;
bool lastBtnYel = HIGH;
bool lastBtnGrn = HIGH;
bool lastBtnBlu = HIGH;

void allumerLED(int pin)
{
  digitalWrite(LED_RED, LOW);
  digitalWrite(LED_YEL, LOW);
  digitalWrite(LED_GRN, LOW);
  digitalWrite(LED_BLU, LOW);
  digitalWrite(pin, HIGH);
}

void eteindreTout()
{
  digitalWrite(LED_RED, LOW);
  digitalWrite(LED_YEL, LOW);
  digitalWrite(LED_GRN, LOW);
  digitalWrite(LED_BLU, LOW);
}

void callback(char *topic, byte *payload, unsigned int length)
{
  String message = "";
  for (int i = 0; i < length; i++)
    message += (char)payload[i];

  Serial.println("MQTT reçu : " + message);

  if (String(topic) == "rfid/badge" && message == "valide")
  {
    accesAutorise = true;
    heureAcces = millis();
    Serial.println("Accès autorisé ! Boutons débloqués.");
  }
}

void connecterWifi()
{
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connexion WiFi");
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi OK : " + WiFi.localIP().toString());
}

void connecterMQTT()
{
  while (!mqtt.connected())
  {
    if (mqtt.connect("ESP32_LEDS", MQTT_USER, MQTT_PASSWORD))
    {
      Serial.println("MQTT connecté !");
      mqtt.subscribe("rfid/badge");
    }
    else
    {
      Serial.println("Echec MQTT, retry...");
      delay(2000);
    }
  }
}

void setup()
{
  Serial.begin(115200);

  // LEDs
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_YEL, OUTPUT);
  pinMode(LED_GRN, OUTPUT);
  pinMode(LED_BLU, OUTPUT);
  eteindreTout();

  // Boutons
  pinMode(BTN_RED, INPUT_PULLUP);
  pinMode(BTN_YEL, INPUT_PULLUP);
  pinMode(BTN_GRN, INPUT_PULLUP);
  pinMode(BTN_BLU, INPUT_PULLUP);

  // WiFi + MQTT
  connecterWifi();
  espClient.setCACert(CA_CERT);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(callback);
  connecterMQTT();

  Serial.println("En attente du badge RFID...");
}

void loop()
{
  if (!mqtt.connected())
    connecterMQTT();
  mqtt.loop();

  // Si pas encore autorisé, on ignore les boutons
  if (!accesAutorise)
    return;

  if (millis() - heureAcces > TIMEOUT_MS)
  {
    accesAutorise = false;
    eteindreTout();
    Serial.println("Timeout ! Accès révoqué.");
    return;
  }

  // Lecture des boutons avec détection de front descendant
  bool btnRed = digitalRead(BTN_RED);
  bool btnYel = digitalRead(BTN_YEL);
  bool btnGrn = digitalRead(BTN_GRN);
  bool btnBlu = digitalRead(BTN_BLU);

  if (lastBtnRed == HIGH && btnRed == LOW)
  {
    allumerLED(LED_RED);
    Serial.println("LED Rouge allumée");
  }
  if (lastBtnYel == HIGH && btnYel == LOW)
  {
    allumerLED(LED_YEL);
    Serial.println("LED Jaune allumée");
  }
  if (lastBtnGrn == HIGH && btnGrn == LOW)
  {
    allumerLED(LED_GRN);
    Serial.println("LED Verte allumée");
  }
  if (lastBtnBlu == HIGH && btnBlu == LOW)
  {
    allumerLED(LED_BLU);
    Serial.println("LED Bleue allumée");
  }

  lastBtnRed = btnRed;
  lastBtnYel = btnYel;
  lastBtnGrn = btnGrn;
  lastBtnBlu = btnBlu;

  delay(20);
}