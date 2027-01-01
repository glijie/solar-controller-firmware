# Solar Controller — Kemo M240 plugin 1.0.3

**Vereist Core v2027.01.01.02 (API v1 extension level 2).** Gebruik de bijpassende bronplugin.

**Stap 3, ontwikkelbroncode.** Voor Solar Controller Core v2027.01.01.02, Plugin API v1 en de klassieke ESP32 Dev Kit C V4. Geen Arduino Library-installatie, geen losse BIN en geen runtime-download. De Core compileert de bron automatisch mee.

## Installeren
1. Pak de afzonderlijke Core ZIP volledig uit.
2. Pak deze ZIP uit in de map `src/plugins` van de Core: het resultaat moet `src/plugins/kemo_m240/KemoM240.cpp` zijn (geen extra dubbele map).
3. Open de Core .ino in Arduino IDE, gebruik hetzelfde bord en partitieschema als voor de originele firmware en kies Verifiëren.
4. Alleen op een aparte test-ESP32 zonder aangesloten vermogenshardware: controleer Kemo M240 en de GPIO bij Instellingen → Multi Controller; selecteer alleen indien nodig.
5. Bij `GET /api/plugins` verschijnt `kemo_m240`, met GPIO en gerapporteerde duty per gekoppeld slot. Registratie betekent niet dat de plugin geselecteerd of actief is.

Op een verse installatie kiest de Core de enige compatibele plugin automatisch. Geldige historische Kemo-configuratie wordt automatisch gemigreerd; bestaande selectie blijft behouden. Geen extra vrijgave.

## Driver
- PWM 1000 Hz, 8 bit, kanalen 0/1/2, in overeenstemming met de vorige firmware.
- Slot 1: GPIO25. Slot 2: standaard GPIO26, slot 3: standaard GPIO27. Voor slot 2/3 kan GPIO26, 27 of 32 gekozen worden. Dubbele pins worden geweigerd voordat hardware wordt geïnitialiseerd. GPIO22 (DS18B20) en GPIO18 (relais) blijven bij de Core.
- De Core berekent de gewenste en maximaal toegestane uitgang; deze plugin bepaalt uitsluitend de PWM-hardware. De duty wordt weer afgerond volgens de oorspronkelijke broncode: lroundf((percent / 100.0f) * 255). Bij 50% is dat duty 128. Afronding kan naar boven of beneden zijn; 0 en 100% zijn exact.
- Uitgang bij voorbereiding en start 0; normale stop schrijft 0. De toegevoegde 25 ms watchdog is verwijderd; een lokale opdracht blijft staan tot een nieuwe opdracht of bestaande stopvoorwaarde. Netwerkopdrachten blijven gebonden aan de bestaande timeout in de Core. Gehele systeemuitval, reset, bevroren timer-service of elektrisch falen kan software alleen niet veilig afvangen.
- Bij schrijffout: poging tot stoppen en loskoppelen; bij niet-bevestigde stop meldt de driver een ongeldige uitgang zodat de Core blokkeert. Bij vrijgave van een GPIO wordt deze INPUT; externe hardware moet dan aantoonbaar uit blijven.
- Een externe fail-safe, veilige standaardtoestand bij boot/reset en volledige test van PWM en fysieke beveiligingen zijn vereist vóór een aangesloten vermogensregelaar/netlast. Geen netspanningstest in deze fase.

## Verwijderen
Verwijder de map `src/plugins/kemo_m240` en compileer de Core opnieuw. Een opgeslagen Kemo-selectie blijft herkenbaar maar wordt zonder plugin geblokkeerd. Geen runtime-installatie of automatische OTA-profielselectie in deze stap.

## Teststatus
Host-GCC met gesimuleerde Arduino/LEDC/FreeRTOS: 100.765 vergelijkingen met de historische dutyformule, behoud lokale opdracht, netwerk-timeout, claims, stop, foutinjectie en rollback: geslaagd. Werkelijke Arduino-ESP32-compilatie en elektrische/timingtest staan open. Test met `bash tests/run_kemo_tests.sh` vanuit Core na installatie.

## 1.0.2
Historische standalone-voorafronding en eindafronding (255 stappen) worden nu door de plugin geregistreerd. Geen verandering van PWM, GPIO, watchdog of configuratie.
