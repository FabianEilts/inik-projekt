/*
  IniK-Box - Messwerte auf dem Display und auf einer eigenen Webseite
  Informatik im Kontext, WiSe 26/27

  Hardware: Carenuity C3 Mini auf der Platine IniK-Box v1.3
  In der Arduino IDE als Board "LOLIN C3 MINI" auswaehlen.

  Pin         Funktion
  ----------  ------------------------------------------
  GPIO 8      SDA (I2C) - Sensor und Display
  GPIO 10     SCL (I2C) - Sensor und Display

  Bauteile am I2C-Bus und ihre Adressen
  BMP280   0x76   Luftdruck und Temperatur
  AHT20    0x38   Luftfeuchte und Temperatur
  Display  0x3C   OLED, 64 x 48 Pixel

  Benoetigte Bibliotheken (Bibliotheksverwalter der Arduino IDE):
  U8g2, Adafruit AHTX0, Adafruit BMP280 Library
  WiFi und WebServer gehoeren zum ESP32-Boardpaket und muessen nicht
  installiert werden.

  WLAN-Name und Passwort stehen in der Datei zugangsdaten.h, nicht hier.
  Trag dort dein WLAN ein. Damit die Datei nicht in dein Repository kommt,
  traegst du zugangsdaten.h in die Datei .gitignore deines Repositorys ein.

  Aufbau nach dem EVA-Prinzip:
  messen()          Eingabe      - Werte vom Sensor holen
  zeigeAufDisplay() Ausgabe 1    - Werte auf das Display
  sendeSeite()      Ausgabe 2    - Werte als Webseite an den Browser

  Vorgegeben ist nur die Temperatur. Luftfeuchte und Luftdruck ergaenzt
  du selbst - an den drei Stellen, die mit AUFGABE markiert sind.

  Fuer die Zusatzaufgabe (Warnung per Blinken): Die RGB-LED sitzt an
  GPIO 7 und wird mit der Bibliothek Adafruit NeoPixel angesteuert -
  wie im Sketch inikBoxBlinkTaster aus Uebungszettel 05.
*/

#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <WiFi.h>
#include <WebServer.h>
#include "zugangsdaten.h"
#include "ueberSeite.h"
#include "boxPicture.h"

U8G2_SSD1306_64X48_ER_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);
Adafruit_AHTX0  aht;
Adafruit_BMP280 bmp;
WebServer server(80);        // 80 ist der uebliche Port fuer Webseiten

const int TASTER_SCHWARZ = 5;   // weiter
const int TASTER_ROT     = 4;   // zurueck

float temperatur = 0;        // Grad Celsius
float feuchte    = 0;        // Prozent relative Luftfeuchte - noch nicht gemessen
float druck      = 0;        // Hektopascal                  - noch nicht gemessen

unsigned long letzteMessung = 0;
const unsigned long MESS_ABSTAND = 2000;   // alle 2 Sekunden messen

int totalMenuPages = 3;
int menuIndex = 0;
int letzterIndex = -1;

String websiteText = "";

// ---------- Eingabe ----------
void messen() {
  temperatur = bmp.readTemperature();

  sensors_event_t f, t;
  aht.getEvent(&f, &t);

  feuchte = f.relative_humidity;
  druck = bmp.readPressure() / 100.0;
}

// ---------- Ausgabe 1: Display ----------
void zeigeAufDisplay() {
  display.clearBuffer();

  display.setFont(u8g2_font_5x8_tf);
  display.setCursor(0, 10);
  display.print(menuIndex + 1);
  display.print(" / ");
  display.print(totalMenuPages);

  display.setFont(u8g2_font_6x10_tf);
  if (menuIndex == 0) {
    display.setCursor(0, 20);
    display.print("Temperatur");
    display.setCursor(0, 30);
    display.print(temperatur, 1);
    display.print(" C");
  } else if (menuIndex == 1) {
    display.setCursor(0, 20);
    display.print("Luftfeuchte");
    display.setCursor(0, 30);
    display.print(feuchte, 1);
    display.print(" %");
  } else if (menuIndex == 2) {
    display.setCursor(0, 20);
    display.print("Luftdruck");
    display.setCursor(0, 30);
    display.print(druck, 1);
    display.print(" hPa");
  } else if (menuIndex == 3) {
    display.setCursor(0, 20);
    display.print("Nachricht: ");
    if (display.getUTF8Width(websiteText.c_str()) > 10) {
      String firstLine = websiteText.substring(0, 10);
      String secondLine = websiteText.substring(10, 20);
    
      display.setCursor(0, 30);
      display.print(firstLine);

      if (display.getUTF8Width(secondLine.c_str()) > 10) {
        secondLine.setCharAt(7, '[');
        secondLine.setCharAt(8, '.');
        secondLine.setCharAt(9, ']');
      }

      display.setCursor(0, 40);
      display.print(secondLine);
    } else {
      display.setCursor(0, 30);
      display.print(websiteText);
    }
  }

  display.setFont(u8g2_font_4x6_tf);   // kleine Schrift, damit die Adresse passt
  display.setCursor(0, 46);
  display.print(WiFi.softAPIP());
  display.sendBuffer();
}

// ---------- Ausgabe 2: Webseite ----------
// Wird jedes Mal aufgerufen, wenn ein Browser die Adresse der Box oeffnet.
void sendeSeite() {
  String seite = "<!DOCTYPE html><html><head>";
  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";
  //seite += "<meta http-equiv='refresh' content='10'>";   // alle 10 s neu laden
  seite += "<title>IniK-Box</title></head><body>";
  seite += "<h1>Meine IniK-Box</h1>";
  seite += "<p>Temperatur: " + String(temperatur, 1) + " &deg;C</p>";

  seite += "<p>Luftfeuchte: " + String(feuchte, 1) + " %</p>";

  if (feuchte < 30 || feuchte > 60) {
    seite += "<p style='color:red'>Warnung: Luftfeuchte ausserhalb des Bereichs 30-60%</p>";
  }

  seite += "<p>Luftdruck: " + String(druck, 1) + " hPa</p>";

  seite += "<p><a href='/start'>Start</a> | <a href='/weiter'>Weiter</a></p>";

  if (websiteText != "") {
    seite += "<p>Nachricht auf der Box: " + websiteText + "</p>";
  }

  seite += "<form action='/nachricht' method='post'><input name='text' maxlength='40'><button>Senden</button></form>";

  seite += "<p><a href='/ueber'>Über die IniK-Box</a></p>";

  seite += "</body></html>";
  server.send(200, "text/html", seite);
}

void pageUp() {
  menuIndex = (menuIndex + 1) % totalMenuPages;
}

void pageStart() {
  menuIndex = 0;
}

void handlePageUp() {
  pageUp();
  server.sendHeader("Location", "/");
  server.send(303);
}

void handlePageStart() {
  pageStart();
  server.sendHeader("Location", "/");
  server.send(303);
}

void nimmNachricht() {
  websiteText = server.arg("text");
  
  totalMenuPages = 4;
  menuIndex = 3;

  server.sendHeader("Location", "/");
  server.send(303);
}

void sendeUeber() {
  String seite = "<!DOCTYPE html><html><head>";
  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";
  seite += ueberSeiteStyle();
  seite += "<title>IniK-Box</title></head><body>";
  seite += boxImage();
  seite += "<h1>Über diese Box</h1>";
  seite += "<h2>Steckbrief</h2>";
  seite += "<p>Zu hohe Luftfeuchtigkeit und schlechte Durchlüftung im Schlafzimmer verschlechtern den Schlaf und begünstigen Schimmel, was sich ohne Luftqualitätsmessung oder zentrale Anbindung oft zu spät zeigt. Davon profitiert vor allem man selbst durch besseren Schlaf sowie Vermieter und Allergiker durch weniger Schimmel und verbrauchte Luft. Die erweiterte Box erfasst Temperatur, Luftfeuchtigkeit und CO2 in Echtzeit, zeigt Werte und Warnungen direkt an, schlägt Alarm und überträgt alles per Matter-over-Thread ins Home-Assistant-Dashboard. Im Gegensatz zur Kaufhaus-Wetterstation verbindet sie damit Luftqualität, Smart-Home-Anbindung und Warnungen mit flexibler Eigenbau-Anpassbarkeit</p>";
  seite += "<h2>Ziele</h2>";
  seite += "<p><ul><li>Aktuelle Temperatur und Luftfeuchtigkeit in Echtzeit messen</li><li>Gemessene Daten über ein Display ausgeben</li><li>Akustische Warnung bei Schwellwert-Überschreitung ausgeben und Warnung aufs Handy</li><li>Luftqualität messen und bewerten</li><li>Messwerte zentral in Home Assistant abrufen</li></ul></p>";
  seite += "<p><a href='/'>Zurück zur Startseite</a></p>";
  seite += "</body></html>";
  server.send(200, "text/html", seite);
}

void initializeWebserver() {
  server.on("/", sendeSeite);
  server.on("/weiter", handlePageUp);
  server.on("/start", handlePageStart);
  server.on("/nachricht", HTTP_POST, nimmNachricht);
  server.on("/ueber", sendeUeber);
  server.begin();
}

void setup() {
  Serial.begin(115200);
  Wire.begin(8, 10);
  pinMode(TASTER_SCHWARZ, INPUT_PULLUP);
  pinMode(TASTER_ROT, INPUT_PULLUP);

  display.begin();
  display.enableUTF8Print();
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 20);
  display.print("Verbinde");
  display.sendBuffer();

  if (!aht.begin())     Serial.println("AHT20 meldet sich nicht (0x38)");
  if (!bmp.begin(0x77)) Serial.println("BMP280 meldet sich nicht (0x77)");

  WiFi.mode(WIFI_AP);
  WiFi.softAP(WLAN_NAME, WLAN_PASSWORT);

  initializeWebserver();

  messen();
  zeigeAufDisplay();
}

void loop() {
  server.handleClient();        // Hat ein Browser angefragt? Dann antworten.

  if (digitalRead(TASTER_SCHWARZ) == LOW) {
    pageUp();
    delay(200);
  }
  if (digitalRead(TASTER_ROT) == LOW) {
    pageStart();
    delay(200);
  }
  if (menuIndex != letzterIndex) {
    letzterIndex = menuIndex;
  }

  if (millis() - letzteMessung >= MESS_ABSTAND) {
    letzteMessung = millis();
    messen();
  }
  zeigeAufDisplay();
}
