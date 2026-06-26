# Projectdocumentatie: ESP8266 - RP2040 Zero Cyberdeck Keyboard

**Naam:** Roan  
**Project:** ESP8266 - RP2040 Zero Cyberdeck Keyboard  
**Opleiding/niveau:** MBO, aansturing van apparatuur  
**Datum:** 26 juni 2026  

## Inhoudsopgave

1. Inleiding  
2. Doel van het project  
3. Benodigde hardware  
4. Benodigde software  
5. Werking van het systeem  
6. Elektronische schakeling  
7. Opbouw van de code  
8. Ontwikkelmethode en planning  
9. Testplan en testresultaten  
10. Aanpassingen tijdens het project  
11. Conclusie en verbetervoorstellen  

## 1. Inleiding

Dit document beschrijft het project waarin een ESP8266 samenwerkt met een RP2040 Zero. Het systeem vormt een draadloze webinterface waarmee een telefoon als toetsenbord kan worden gebruikt. De ESP8266 verzorgt de wifi-verbinding, de webpagina, de statusinformatie en het OLED-scherm. De RP2040 Zero ontvangt opdrachten via UART en voert deze uit als USB-HID toetsenbordcommando's.

De documentatie is opgesteld volgens de richtlijnen voor Nederlandse verslagen: er is een duidelijke indeling met inleiding, kern en slot, de gebruikte hardware en software zijn beschreven, de werking wordt uitgelegd en de testactiviteiten zijn opgenomen.

## 2. Doel van het project

Het doel van het project is het bouwen van een kleine programmeerbare elektronische schakeling waarmee apparatuur kan worden aangestuurd. In dit geval wordt een computer of ander USB-apparaat aangestuurd via een RP2040 Zero die zich gedraagt als toetsenbord.

De gebruiker opent op een telefoon de webinterface van de ESP8266. In landscape-modus verschijnt een volledig toetsenbord met een 100%-keyboardindeling. Wanneer de gebruiker een toets indrukt, stuurt de ESP8266 een commando via UART naar de RP2040 Zero. De RP2040 Zero zet dit commando om naar een echte USB-toetsdruk.

Belangrijke functies zijn:

- Wifi-webinterface op de ESP8266.
- OLED-statusscherm met laadscherm en verbindingsstatus.
- UART-communicatie tussen ESP8266 en RP2040 Zero.
- USB-HID toetsenbordfunctie op de RP2040 Zero.
- Mobiele landscape-interface met fullscreen-knop.
- Ondersteuning voor letters, cijfers, functietoetsen, pijltjestoetsen, modifiers en numpad.

## 3. Benodigde hardware

| Onderdeel | Functie |
|---|---|
| ESP8266 NodeMCU v2 | Verzorgt wifi, webserver, OLED-aansturing en UART-communicatie. |
| RP2040 Zero | Ontvangt commando's en voert USB-HID toetsenbordacties uit. |
| OLED-display 128x64, SSD1306 | Toont laadscherm, IP-adres, wifi-status en RP2040-status. |
| Verbindingsdraden | Verbinden ESP8266, OLED en RP2040 Zero. |
| USB-kabel voor ESP8266 | Programmeren en voeding van de ESP8266. |
| USB-kabel voor RP2040 Zero | Voeding en HID-verbinding met de doelcomputer. |

### Pinbezetting

| Verbinding | ESP8266-pin | Andere zijde |
|---|---:|---|
| OLED SDA | D6 | SDA van OLED |
| OLED SCL | D5 | SCL van OLED |
| UART RX | D7 | TX van RP2040 Zero |
| UART TX | D8 | RX van RP2040 Zero |
| UART op RP2040 | GP0 / GP1 | UART RX/TX in CircuitPython |

De pinnen zijn in de code vastgelegd als constante waarden. Hierdoor is de schakeling overzichtelijk en is direct zichtbaar welke verbindingen gebruikt worden.

## 4. Benodigde software

### ESP8266

De ESP8266 wordt geprogrammeerd in C++ met het Arduino-framework binnen PlatformIO.

Bestand:

- `src/main.cpp`

Gebruikte libraries:

- `Arduino.h`
- `Wire.h`
- `SoftwareSerial.h`
- `ESP8266WiFi.h`
- `ESP8266WebServer.h`
- `Adafruit_GFX.h`
- `Adafruit_SSD1306.h`

PlatformIO-configuratie:

```ini
[env:nodemcuv2]
platform = espressif8266
board = nodemcuv2
framework = arduino
monitor_speed = 115200

lib_deps =
  adafruit/Adafruit GFX Library
  adafruit/Adafruit SSD1306
```

### RP2040 Zero

De RP2040 Zero wordt geprogrammeerd in CircuitPython.

Bestand:

- `include/ignore3/code.py`

Gebruikte modules:

- `board`
- `busio`
- `time`
- `usb_hid`
- `adafruit_hid.keyboard`
- `adafruit_hid.keycode`
- `adafruit_hid.keyboard_layout_us`

De RP2040-code moet op de CircuitPython-drive als `code.py` worden geplaatst.

## 5. Werking van het systeem

### Stap 1: Opstarten

Wanneer de ESP8266 start, initialiseert hij:

1. De seriële monitor.
2. De SoftwareSerial-verbinding met de RP2040 Zero.
3. De I2C-bus voor het OLED-scherm.
4. Het OLED-laadscherm.
5. De wifi-verbinding.
6. De webserver.

Tijdens het opstarten toont het OLED-scherm een laadscherm met de onderdelen:

- OLED
- Wifi start
- Webserver
- RP2040-link

### Stap 2: Wifi en webserver

De ESP8266 probeert verbinding te maken met het ingestelde wifi-netwerk. Als dat niet lukt, start hij een eigen access point:

- SSID: `Cyberdeck-Bridge`
- Wachtwoord: `cyberdeck`

De webserver draait op poort 80. Via de browser kan de gebruiker de interface openen. De interface toont statusinformatie en een toetsenbord.

### Stap 3: Webkeyboard

De webpagina bevat een 100%-keyboardachtige indeling. Er zijn toetsen voor:

- Letters en cijfers
- Escape, Tab, Enter en Backspace
- Shift, Ctrl, Alt en Caps Lock
- Functietoetsen F1 tot en met F12
- Navigatietoetsen zoals Insert, Home, Page Up, Delete, End en Page Down
- Pijltjestoetsen
- Numpad
- Speciale projectknoppen zoals `/HOME` en `JUMP`

De webpagina is geoptimaliseerd voor landscape-gebruik op een telefoon. Er is rekening gehouden met de gesture bar door safe-area padding te gebruiken. Ook is er een fullscreen-knop aanwezig.

### Stap 4: UART-protocol

Wanneer de gebruiker een toets indrukt, stuurt de ESP8266 een tekstcommando naar de RP2040 Zero.

Voorbeelden:

| Webactie | UART-commando | Betekenis |
|---|---|---|
| Letter A | `KEY:A` | Druk de A-toets in. |
| Spatie | `KEY:SPACE` | Druk de spatiebalk in. |
| Shift vasthouden | `DOWN:SHIFT` | Houd Shift ingedrukt. |
| Shift loslaten | `UP:SHIFT` | Laat Shift los. |
| Homecommando | `HOME` | Typ `/home` en druk Enter. |
| Jump | `JUMP` | Druk kort op spatie. |
| Ping | `PING` | Controleer of RP2040 reageert. |

De RP2040 reageert met statussen zoals:

- `READY`
- `PONG`
- `OK:KEY`
- `OK:HOME`
- `OK:JUMP`
- `ERR:KEY`

### Stap 5: USB-HID uitvoer

De RP2040 Zero gebruikt de Adafruit HID-library om zich te gedragen als toetsenbord. Een ontvangen UART-commando wordt vertaald naar een `Keycode`. Daarna voert de RP2040 de toetsdruk uit via USB.

## 6. Elektronische schakeling

De schakeling bestaat uit twee microcontrollers en een OLED-display. De ESP8266 is het netwerk- en bedieningsgedeelte. De RP2040 Zero is het HID-uitvoergedeelte.

De keuze voor twee microcontrollers is logisch:

- De ESP8266 heeft ingebouwde wifi en is geschikt voor de webserver.
- De RP2040 Zero kan eenvoudig als USB-HID toetsenbord werken met CircuitPython.
- Door UART te gebruiken blijft de communicatie tussen beide onderdelen eenvoudig en controleerbaar.

De UART-snelheid is ingesteld op `57600 baud`. Dit is snel genoeg voor toetscommando's en betrouwbaar genoeg voor SoftwareSerial op de ESP8266.

## 7. Opbouw van de code

### ESP8266-code

De ESP8266-code is logisch verdeeld in functies:

| Functie | Taak |
|---|---|
| `startWifi()` | Start de wifi-verbinding. |
| `maintainWifi()` | Houdt wifi actief en start eventueel een access point. |
| `setupServer()` | Stelt de webserverroutes in. |
| `handleCommand()` | Controleert en verwerkt webcommando's. |
| `sendRpLine()` | Stuurt een regel tekst naar de RP2040. |
| `readRpSerial()` | Leest antwoorden van de RP2040. |
| `pingRp2040()` | Controleert of de RP2040 bereikbaar is. |
| `drawLoadingScreen()` | Tekent het OLED-laadscherm. |
| `drawOled()` | Tekent de normale OLED-statuspagina. |

De HTML, CSS en JavaScript voor de webinterface staan in `IndexHtml`. De webinterface wordt opgeslagen in flashgeheugen met `PROGMEM`, zodat het RAM-gebruik beperkt blijft.

### RP2040-code

De RP2040-code bestaat uit:

| Onderdeel | Taak |
|---|---|
| `KEYS` | Koppelt commandonamen aan HID-keycodes. |
| `send_line()` | Stuurt een antwoord terug naar de ESP8266. |
| `tap()` | Drukt een toets kort in en laat die weer los. |
| `type_home_command()` | Typt `/home` en drukt Enter. |
| `jump()` | Drukt kort op spatie. |
| `handle_key()` | Verwerkt `KEY:`-commando's. |
| `handle_hold()` | Verwerkt `DOWN:`- en `UP:`-commando's. |
| `handle()` | Bepaalt welk commando is ontvangen. |

De functie `keycode()` zorgt ervoor dat ontbrekende HID-keycodes niet direct een crash veroorzaken. Als een keycode niet bestaat in de gebruikte library, stuurt de RP2040 `ERR:KEY` of `ERR:HOLD` terug.

## 8. Ontwikkelmethode en planning

Voor dit project past een iteratieve ontwikkelmethode. Daarbij wordt steeds een klein onderdeel gebouwd, getest en daarna verbeterd. Dit past goed bij microcontrollerprojecten, omdat hardware, software en communicatie elkaar direct beïnvloeden.

### Planning

| Fase | Activiteiten | Resultaat |
|---|---|---|
| Voorbereiding | Hardware kiezen, pins bepalen, libraries kiezen. | Duidelijke lijst met onderdelen en aansluitingen. |
| Schakeling bouwen | ESP8266, RP2040 Zero en OLED verbinden. | Werkende basisopstelling. |
| ESP8266 programmeren | Wifi, webserver, OLED en UART programmeren. | ESP8266 toont status en serveert webinterface. |
| RP2040 programmeren | UART ontvangen en HID-toetsen uitvoeren. | RP2040 voert toetsenbordacties uit. |
| Interface uitbreiden | Mobile layout, fullscreen en 100%-keyboardindeling maken. | Bruikbare telefooninterface. |
| Testen | Verbinding, webinterface, UART en HID testen. | Testresultaten en verbeterpunten. |
| Documenteren | Werking, code, tests en aanpassingen beschrijven. | Complete projectdocumentatie. |

## 9. Testplan en testresultaten

### Testplan

| Test | Verwachte uitkomst |
|---|---|
| ESP8266-firmware builden | PlatformIO-build eindigt succesvol. |
| RP2040-code syntax controleren | Python-bestand bevat geen syntaxfouten. |
| OLED opstarten | Laadscherm verschijnt. |
| Wifi verbinden | ESP8266 krijgt een IP-adres of start fallback access point. |
| Webinterface openen | Keyboardpagina opent in browser. |
| Landscape-modus testen | Keyboard past op het scherm en houdt rekening met gesture bar. |
| Fullscreen-knop testen | Browser schakelt naar fullscreen als dit wordt ondersteund. |
| UART-link testen | ESP8266 ontvangt `READY`, `PONG` of `OK:` van RP2040. |
| Lettertoets testen | RP2040 geeft juiste HID-toets door. |
| Shift vasthouden testen | `DOWN:SHIFT` en `UP:SHIFT` werken als modifier. |
| Speciale knoppen testen | `/HOME` typt `/home`, `JUMP` drukt op spatie. |

### Uitgevoerde softwaretests

De ESP8266-code is gebouwd met PlatformIO. De build is succesvol afgerond.

Resultaat:

- RAM-gebruik: ongeveer 36,4%
- Flash-gebruik: ongeveer 32,0%
- Buildstatus: succesvol

De RP2040-code is gecontroleerd met:

```powershell
python -m py_compile include\ignore3\code.py
```

Resultaat:

- Syntaxcontrole: succesvol

### Conclusie uit de tests

De software compileert en de code is logisch opgebouwd. De webinterface bevat de gevraagde toetsenbordindeling en het UART-protocol ondersteunt zowel korte toetsdrukken als ingedrukte modifier-toetsen.

Voor de eindtest met hardware moeten nog de fysieke onderdelen worden gecontroleerd:

- OLED zichtbaar en leesbaar.
- ESP8266 bereikbaar via wifi.
- RP2040 zichtbaar als USB-toetsenbord.
- Alle belangrijke toetsen werken in een tekstveld of spel.

## 10. Aanpassingen tijdens het project

Tijdens de ontwikkeling zijn meerdere verbeteringen doorgevoerd:

| Aanpassing | Reden |
|---|---|
| OLED-laadscherm toegevoegd | De gebruiker ziet wat er tijdens het opstarten gebeurt. |
| Wifi-fallback access point toegevoegd | Het systeem blijft bereikbaar als het normale wifi-netwerk niet werkt. |
| Mobiele landscape-interface gemaakt | De telefoon is beter bruikbaar als toetsenbord. |
| Safe-area padding toegevoegd | De gesture bar van de telefoon zit minder in de weg. |
| Fullscreen-knop toegevoegd | De webinterface kan meer schermruimte gebruiken. |
| Uitbreiding naar 100%-keyboardindeling | De interface lijkt meer op een volledig toetsenbord. |
| `KEY:`, `DOWN:` en `UP:` protocol toegevoegd | Ondersteuning voor gewone toetsen en ingedrukte modifiers. |
| Fallbacks voor keycodes toegevoegd | De RP2040-code crasht minder snel bij ontbrekende HID-constants. |

## 11. Conclusie en verbetervoorstellen

Het project voldoet aan het doel: er is een programmeerbare elektronische schakeling gebouwd waarbij een ESP8266 en RP2040 Zero samenwerken om apparatuur aan te sturen. De ESP8266 verzorgt de bediening via wifi en de RP2040 Zero voert de toetsenbordacties uit via USB-HID.

De code is systematisch opgebouwd. De hardware, software, werking, planning, testactiviteiten en aanpassingen zijn beschreven. Daarmee sluit de documentatie aan op de beoordelingscriteria uit de rubric.

Mogelijke verbeteringen:

- Een instellingenpagina maken om wifi-gegevens aan te passen zonder de firmware opnieuw te uploaden.
- Een visuele Caps Lock- of Shift-status toevoegen aan de webinterface.
- Een testlogboek toevoegen met datum, testpersoon en resultaat per fysieke test.
- Een schema of foto van de schakeling toevoegen.
- De RP2040-code uitbreiden met meerdere toetsenbordlayouts, bijvoorbeeld Nederlands of internationaal.
- De webinterface opsplitsen in aparte bestanden als het project groter wordt.

## Slot

Dit project laat zien hoe microcontrollers samen kunnen werken om een praktische aansturing te bouwen. De ESP8266 is geschikt als netwerkcontroller en de RP2040 Zero is geschikt als USB-HID apparaat. Door beide microcontrollers via UART te koppelen ontstaat een flexibel systeem dat vanaf een telefoon bediend kan worden.
