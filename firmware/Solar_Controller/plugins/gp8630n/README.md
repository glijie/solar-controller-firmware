# Solar Controller — GP8630N 1.0.2

**Vereist Core v2027.01.01.02 (API v1 extension level 2).** Gebruik de bijpassende bronplugin.

Vereist Core v2027.01.01.02 (API v1 extension level 2). Pak deze map onder src/plugins/gp8630n uit naast eventueel Kemo en RobotDyn. Compileer volledige firmware met bestaande No FS 4MB (2MB APP x2) partitie. Geen dynamische install/uninstall. Selecteer in Instellingen → Multi Controller de GP8630N, controleer adres en sla op.

Bestaande driver uit Solar_Controller_v2026_11_24_01_ssr: SDA GPIO21, SCL GPIO23, I2C 100 kHz, uniek adres 0x58..0x5F, standaard per slot 0x58/0x59/0x5A. Schrijft 0–20 mA modus en 16-bit little-endian data: 0%=4 mA, 100%=20 mA. Bij ontbrekende module geen vermogensopdracht; 5 s retry, eerst 4 mA. Geen PWM-fallback. Minimum inschakelpercentage standaard 0 (uit), indien actief oorspronkelijke 2 procentpunt hysterese. Meerdere instanties delen dezelfde bus. RobotDyn slot 1 conflicteert met GPIO21/23; andere slots kunnen samengaan als geen andere claims botsen.

NORMAL groepsfilter standaard uit. Optioneel origineel voortschrijdend gemiddelde (5), EMA (20%), maximale meetpauze (3 s bij echte sample-ID) en fast-importcorrectie (uit, 1500 W). Alleen één filtereigenaar per ESP32; bij AAN geldt de gedeelde NORMAL-regelwaarde, ook andere controllers in de groep. Geen filter op slave; ruwe dashboardwaarde en prioriteitsscenario's blijven ongewijzigd. Oude SSR NVS niet automatisch gemigreerd; instellingen expliciet kiezen. Lokale opdracht blijft vast tot wijziging/stop zoals vroeger; remote TTL volgens Core. Geen nieuwe hardwarebeveiligingsdrempels.

**Geen elektrische vrijgave.** I2C-verlies kan de fysieke DAC op laatst ingestelde waarde laten staan. Software kan geen fysieke nulstand garanderen zonder werkende communicatie; diagnose toont onzekerheid, herstel schrijft eerst 4 mA, bij onzekere vrijgave blokkeert Core. Onafhankelijke fysieke fail-safe noodzakelijk. Hosttests geslaagd, Arduino-compilatie en veilige hardwaretest nog open. Niet automatisch publiceren of een algemene GitHub-OTA uitvoeren met een ongeschikt pluginprofiel.

## 1.0.1
Native standalone-precisie hersteld; optionele DSMR-telegramparser verhuisd vanuit Core naar GP8630N. De normale filterinstellingen en fallback blijven hetzelfde.
