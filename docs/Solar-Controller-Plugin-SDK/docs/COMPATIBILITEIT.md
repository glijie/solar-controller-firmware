# Compatibiliteit — getest vs mogelijk vs niet centraal ondersteund
## Getest op host met Core .04 (2027)
- Kemo 1.0.3: oorspronkelijke 1000 Hz, 8-bit, dichtstbijzijnde PWM-afronding, lokale hold en externe TTL.
- RobotDyn 1.0.3: originele GPIO's, timing/diagnose/stop, bestaande beperkingen (TEMP niet bewaakt, FAN-opdracht continu hoog). Geen nieuwe claims van hardwareveiligheid.
- GP8630N 1.0.2: 4–20 mA, 16-bit, I2C, oorspronkelijke filters/inschakelgrens, herstel. I2C-verlies kan fysieke waarde vasthouden.
- SDK-demo: nieuwe ID, eigen velden en GPIO-claims, lifecycle, correct 0% echte output, diagnose, blob checksum, compacte schema-2 opslag en leesbaarheid van schema 1.
Geen bewijslast voor echte ESP32-compilatie of fysieke apparatuur; test hardware afzonderlijk. Referentiebron bijgewerkt naar de bijpassende versies.

## Mogelijkheden voor nieuwe drivers (vereisen eigen hardwarecode)
| Type | Mogelijkheid binnen .04 (2027) | Aandachtspunt |
|---|---|---|
| GPIO / aan-uit | Ja | 0/100 moet binnen toegestane percentuele opdracht blijven; geen ongeautoriseerde 100%-sprongen |
| SSR / tijdproportioneel burst | Ja | Effectieve gemiddelde aansturing rapporteren; hardware/timing/stop zelf beheren; test met juiste hardware |
| PWM | Ja | Nearest-rounding boven gevraagde grens wordt geblokkeerd, behalve bij expliciet geregistreerd generiek afrondingsbeleid |
| Faseaansnijding | Ja | RMT/global exclusiviteit, timerallocatie, diagnose; alleen na veilige hardwarevalidatie |
| Interne DAC | Mogelijk | Classic ESP32 GPIO25/26, 8-bit; declareer pin; geen aparte centrale DAC-claim; conservatieve kwantisatie/calibratie |
| PWM naar 0–5 / 0–10 V | Mogelijk | Externe passende omzetter en fysieke nulstand controleren |
| Externe I2C-DAC (spanning/stroom) | Mogelijk | I2C-bus/adressen; huidige claimregels, datasheet, schaal en kalibratie |
| ADC / temperatuur / ventilator | Mogelijk | GPIO-claim; ADC1 vs ADC2/Wi-Fi en modulegrenzen; geen algemene centrale ADC-claim |
| SPI DAC | Niet volledig centraal bewaakt | Geen SPI-bus/CS resourceklasse; individuele GPIO's wel, busbeheer/conflict niet volledig |
| UART / RS485 / Modbus | Niet volledig centraal bewaakt | Geen UART-resourceklasse; eigen driver en aanvullende resourcebeoordeling |
| MCPWM / RMT-RX / andere SoC's | Niet volledig centraal bewaakt | Niet als generieke resources ondersteund; Target ClassicESP32 alleen |
| Eigen MQTT-topics, nieuwe REST routes | Niet via deze plugin-API | Bestaande externe contracten niet uitbreiden zonder afzonderlijke afspraak |
| Andere meetbronnen / nieuw regelschema | Niet via outputplugin | NORMAL-filter kan eigen sampleparser registreren binnen bestaande groepsmeting; Core-diensten blijven Core |

**Niet zomaar omzeilen:** gebruik geen fictieve resourceclaims om SPI/UART/andere hardware als veilig gedeclareerd te laten lijken; claim wat daadwerkelijk bestaat. Een nieuw resource- of lifecycle-contract kan een gerichte Core-extensie vereisen. Meld dit vooraf. Deze kit wijzigt geen Core.

## Concrete bekende beperkingen .04 (2027)
1. Core accepteert alleen de geregistreerde nearest-afronding boven allowedPercent. Gebruik registerOutputPolicy voor het werkelijke aantal intervallen (bijv. 1023 voor 10-bit). Zonder beleid blijft een upward-rounding geblokkeerd; kies dan conservatief neerwaarts of native. Rapporteer echte aansturing. Gebruik de oude legacy-registratie niet voor andere resoluties.
2. Alleen dezelfde descriptor mag fysieke I2C-bus delen; adres is exclusief. Core onderscheidt een verwisseling SDA/SCL niet als de set pinnen gelijk blijft. Leg pinrollen vast in de plugin of valideer mapping en weiger inconsistentie vóór busactivering.
3. GPIO's/resourcelimieten: max 16 geregistreerde drivers, 3 slots, 12 claims per slot, 16 integer-/keuzevelden, 128 bytes config per slot, max 32 keuze-items; 32 karakter ID. Geheugen en timing blijven fysieke grenzen; niet alle combinaties passen automatisch in 2 MB app-partitie.
4. Een ontbrekende driver of ongeldige selectie blokkeert uitgangen, geen automatische vervanging. Wisselen van plugin vervangt geselecteerde config; geen algemeen per-plugin historiearchief. UI heeft int32/keuzevelden, geen generieke tekstinvoer; gebruik geschaalde integers voor decimalen. Opslag is compact vanaf .04; uitsluitend via Config, zonder eigen NVS-sleutels. Zie [CONFIGURATIEOPSLAG.md](CONFIGURATIEOPSLAG.md).
5. Gedeelde NORMAL-filter kan ook andere lokale controllers/groepsregeling beïnvloeden, maximaal één actieve eigenaar. Standaard UIT; niet op slave. Geen onopgemerkte verandering van raw meterwaarde.
6. Native plugins kunnen eigen GPIO-/peripheral-API's aanroepen; claims zijn geen sandbox. Controleer bron en fysieke initialisatie/fouten. GPIO-claims/resourcelogica zijn softwarecontrole, geen garantie op nulspanning.
7. OTA is nog niet profielbewust. Gebruik alleen de bedoelde BIN met alle gekozen plugins. Geen standaard GitHub-publicatie van deze versie of eigen build.
