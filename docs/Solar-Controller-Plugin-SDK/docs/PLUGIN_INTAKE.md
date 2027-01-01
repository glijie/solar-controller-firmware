# Intake — invullen voor elke nieuwe of gewijzigde plugin

| Onderdeel | In te vullen |
|---|---|
| Eigenaar / naam / uniek lowercase ID | |
| Pluginversie / configVersion / minimale Core & API | |
| Exact typenummer hardware, revisie, datasheet/handleiding | |
| ESP32-model en gebruikte module (WROOM/WROVER etc.) | |
| Soort uitgang: digitaal, PWM, fase, burst, spanning, stroom, bus | |
| Logisch bereik, eenheid, omzetting 0–100%, minimum/maximum fysieke waarde | |
| Resolutie, frequentie, timing, actieve polariteit | |
| GPIO's per lokaal slot, vaste of instelbare keuzes, functie en richting | |
| Bus/peripheral: controller, pinrollen, adres/CS, snelheid, gedeelde resources | |
| Vereisten bij 0%, opstart, reset, wijziging, stop, OTA | |
| Gedrag bij verlies opdracht, communicatie, timing/meetfout, fysieke nul niet bevestigd | |
| Uitschakel-/herstelvoorwaarden en onafhankelijke fysieke fail-safe volgens ontwerp | |
| Hardwaregebonden temperatuur, ventilator, diagnose (alleen indien aanwezig/nodig) | |
| Instelvelden, defaults, eenheden, grenzen, validatie, migratie | |
| Config.version, exacte Config.length (max 128 bytes per slot) en byte-indeling; bevestiging uitsluitend centrale permanente opslag | |
| Aantal lokale instanties, bekende conflicten | |
| Testapparatuur en acceptatiecriteria | |
| Oude versies en configuraties die moeten blijven werken | |

Vermeld onbekende eigenschappen als onbekend. Voeg geen beveiligingsdrempels, frequenties, GPIO's of functies toe zonder onderbouwing/afspraak. Geen hardwareaansluitplan zonder complete datasheet en veilige testopstelling. Hardwarestatus en afgeleide commando's onderscheiden van werkelijk gemeten uitgang.
