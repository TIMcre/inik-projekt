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

#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <WiFi.h>
#include <WebServer.h>
#include "zugangsdaten.h"

U8G2_SSD1306_64X48_ER_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);
Adafruit_AHTX0  aht;
Adafruit_BMP280 bmp;
WebServer server(80);        // 80 ist der uebliche Port fuer Webseiten

const int TASTER_SCHWARZ = 5;   // weiter
const int TASTER_ROT     = 4;   // zurueck zur ersten Seite
int menuIndex    = 0;
int letzterIndex = -1;

float temperatur = 0;        // Grad Celsius
float feuchte    = 0;        // Prozent relative Luftfeuchte 
float druck      = 0;        // Hektopascal                  
String nachricht = "";

unsigned long letzteMessung = 0;
const unsigned long MESS_ABSTAND = 2000;   // alle 2 Sekunden messen

// ---------- Eingabe ----------
void messen() {
  temperatur = bmp.readTemperature();

  // AUFGABE (Stelle 1 von 3): Luftfeuchte und Luftdruck messen
  // Die Luftfeuchte kommt vom AHT20 und wird anders abgeholt als die
  // Temperatur vom BMP280:
  //   sensors_event_t f, t;
  //   aht.getEvent(&f, &t);
  //   danach steht der Wert in f.relative_humidity
  // Den Luftdruck liefert bmp.readPressure() in Pascal.
  // Rechne ihn in Hektopascal um.
  sensors_event_t f, t;
  aht.getEvent(&f, &t);
  feuchte = f.relative_humidity;
  druck = bmp.readPressure() / 100.0;
}

// ---------- Ausgabe 1: Display ----------
void zeigeAufDisplay() {
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 10);
  display.print(temperatur, 1);
  display.print(" C");

  // AUFGABE (Stelle 2 von 3): Luftfeuchte in Zeile 2 (y = 21) und Luftdruck in Zeile 3
  // (y = 32) anzeigen - nach demselben Muster wie die Temperatur.
  display.setCursor(0, 21);
  display.print(feuchte, 0);
  display.print(" %");
  display.setCursor(0, 32);
  display.print(druck, 0);
  display.print(" hPa");

  display.setFont(u8g2_font_4x6_tf);   // kleine Schrift, damit die Adresse passt
  display.setCursor(0, 46);
  if (WiFi.status() == WL_CONNECTED) {
    display.print(WiFi.localIP());
  } else {
    display.print("kein WLAN");
  }
  display.sendBuffer();
}

// ---------- Ausgabe 2: Webseite ----------
// Wird jedes Mal aufgerufen, wenn ein Browser die Adresse der Box oeffnet.
void sendeSeite() {
  String seite = "<!DOCTYPE html><html><head>";
  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";
  seite += "<title>IniK-Box</title></head><body>";
  seite += "<h1>Meine IniK-Box</h1>";
  seite += "<p>Temperatur: " + String(temperatur, 1) + " &deg;C</p>";
  // AUFGABE (Stelle 3 von 3): je eine Zeile fuer Luftfeuchte und Luftdruck ergaenzen
  seite += "<p>Luftfeuchte: " + String(feuchte, 0) + " %</p>";
  seite += "<p>Luftdruck: " + String(druck, 0) + " hPa</p>";
  seite += "<p><a href='/weiter'>weiter</a> | <a href='/start'>zur ersten Seite</a></p>";
  seite += "<form action='/nachricht' method='post'><input name='text' maxlength='40'><button>Senden</button></form>";
  seite += "<p>Nachricht: " + nachricht + "</p>";
  if (feuchte < 30 || feuchte > 60) seite += "<p style='color:red'>Warnung: Luftfeuchte ausserhalb 30-60 %</p>";
  seite += "</body></html>";
  seite += "<p><a href='/ueber'>Über diese Box</a></p>";
  server.send(200, "text/html", seite);
}
void sendeUeber() {
  String seite = "<!DOCTYPE html><html><head>";
  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";
  seite += "<style>body { background: #beac4a; font-family: sans-serif; } h1 { color: #4f46e5; } h2 { color: #db2777; } h3 { color: #d16600; }</style>";
  seite += "<title>Über diese Box</title></head><body>";
  seite += R"(<h1>Über diese Box</h1>
  <img src="data:image/jpeg;base64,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" width="240" alt="Meine IniK-Box">
  <h2>Steckbrief</h2>
  <p>Klaviere verstimmen sich und das Holz kann reißen, wenn die Luft zu trocken oder zu feucht ist oder die Temperatur stark schwankt (gut: ca. 40-60 % Luftfeuchte, 18-22 °C), was in selten genutzten Räumen nicht auffällt.
  Davon profitieren Besitzende und Spielende des Klaviers, die Familie und Klavierstimmende (seltener Nachstimmen).
  Die erweiterte IniK-Box misst Temperatur und Luftfeuchte und steuert Lüften, Heizen, Be- und Entfeuchten automatisch.
  Anders als die Wetterstation aus dem Kaufhaus, die nur Werte anzeigt und sich nicht verändern lässt, ist die Box selbst programmierbar, greift ein und belegt per Langzeitgraph, dass die Werte im Zielbereich bleiben.</p>
  <h3>Ziele</h3>
  <ul>
  <li>Temperatur messen (vorhanden)</li>
  <li>Luftfeuchte messen (vorhanden)</li>
  <li>Daten anzeigen (vorhanden)</li>
  <li>Raum kühlen (zusätzlich: Lüfter oder Kühlgerät + Relais)</li>
  <li>Langzeitgraph (vorhanden)</li>
  <li>Warnung bei Grenzwert (vorhanden)</li>
  <li>Lüften (zusätzlich: Lüfter + Relais)</li>
  <li>Heizen (zusätzlich: Heizung + Relais)</li>
  <li>Befeuchten (zusätzlich: Luftbefeuchter + Relais)</li>
  <li>Entfeuchten (zusätzlich: Entfeuchter + Relais)</li>
  </ul>
  <p><a href='/'>Zurück zu den Messwerten</a></p>)";
  seite += "</body></html>";
  server.send(200, "text/html", seite);
}
void schalteWeiter() {
  menuIndex = (menuIndex + 1) % 4;
  server.sendHeader("Location", "/");
  server.send(303);
}

void schalteStart() {
  menuIndex = 0;
  server.sendHeader("Location", "/");
  server.send(303);
}

void nimmNachricht() {
  nachricht = server.arg("text");
  menuIndex = 3;               
  letzterIndex = -1;           
  server.sendHeader("Location", "/");
  server.send(303);
}

void zeigeWert(int i) {
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 20);
  if (i == 0) {
    display.print(temperatur, 1);
    display.print(" C");
  } else if (i == 1) {
    display.print(feuchte, 0);
    display.print(" %");
  } else if (i == 2) {
    display.print(druck, 0);
    display.print(" hPa");
  } else if (i == 3) {
    zeigeNachricht();
  }
  display.sendBuffer();
}

void zeigeNachricht() {
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);

  String rest = nachricht;

  while (rest.length() < 40) {
    rest += ' ';
  }

  for (int y = 10; y <= 40; y += 10) {
    int n = 1;
    while (n <= (int)rest.length() && display.getUTF8Width(rest.substring(0, n).c_str()) <= 64) {
      n++;
    }
    n--;

    display.setCursor(0, y);
    display.print(rest.substring(0, n));
    rest = rest.substring(n);
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin(8, 10);
  pinMode(TASTER_SCHWARZ, INPUT_PULLUP);
  pinMode(TASTER_ROT, INPUT_PULLUP);

  display.begin();
  display.enableUTF8Print();   // Umlaute
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 20);
  display.print("Verbinde");
  display.sendBuffer();

  if (!aht.begin())     Serial.println("AHT20 meldet sich nicht (0x38)");
  if (!bmp.begin(0x77)) Serial.println("BMP280 meldet sich nicht (0x77)");

  // ---------- WLAN ----------
  WiFi.mode(WIFI_AP);
  WiFi.softAP("IniK-Box-Timon", "KINDERGARTEN-TEILNEHMER-SCHNEE-GURKEN");
  nachricht = WiFi.softAPIP().toString();

  // ---------- Webserver starten ----------
  server.on("/", sendeSeite);   // Adresse "/" -> Funktion sendeSeite
  server.on("/ueber", sendeUeber);
  server.on("/weiter", schalteWeiter);
  server.on("/start", schalteStart);
  server.on("/nachricht", HTTP_POST, nimmNachricht);
  server.begin();

  messen();
  zeigeWert(menuIndex);
}

void loop() {
  server.handleClient();        // Hat ein Browser angefragt? Dann antworten.

  if (digitalRead(TASTER_SCHWARZ) == LOW) {
    menuIndex = (menuIndex + 1) % 4;
    delay(200);
  }
  if (digitalRead(TASTER_ROT) == LOW) {
    menuIndex = 0;
    delay(200);
  }
  if (menuIndex != letzterIndex) {
    zeigeWert(menuIndex);
    letzterIndex = menuIndex;
  }

  if (millis() - letzteMessung >= MESS_ABSTAND) {
    letzteMessung = millis();
    messen();
    zeigeWert(menuIndex);
  }
}
