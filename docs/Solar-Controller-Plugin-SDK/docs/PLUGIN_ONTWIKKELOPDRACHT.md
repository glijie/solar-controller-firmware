# Voorbeeldopdracht voor pluginontwikkeling
Lever de volgende documenten mee: [CONFIGURATIEOPSLAG.md](CONFIGURATIEOPSLAG.md), [API_REFERENCE.md](API_REFERENCE.md), [COMPATIBILITEIT.md](COMPATIBILITEIT.md), [GPIO_EN_RESOURCES.md](GPIO_EN_RESOURCES.md), ingevulde [PLUGIN_INTAKE.md](PLUGIN_INTAKE.md), bron van [SDK-demo](../templates/sdk_demo/) of [relevante bestaande plugin](../examples/reference_plugins/), actuele Core-versie, en de hardwaredatasheet. Alleen de naam van een regelaar is onvoldoende om fysiek gedrag te garanderen.

---

Ontwikkel of wijzig uitsluitend de beschreven Solar Controller-bronplugin voor Classic ESP32, Core v2027.01.01.04, API v1 extension level 2. Baseer de hardwareaansturing exact op de meegestuurde datasheet en afspraken. Houd bestaande werking, berekening, GPIO's, timing en beveiligingen bij een bestaande plugin onveranderd behalve wat expliciet afgesproken is.

De plugin bepaalt GPIO's, resourceclaims, eigen instelvelden, schema, validatie, fysieke aansturing en hardwarediagnose. Core bepaalt het toegestane vermogen en de algemene regeling. Gebruik uitsluitend de centrale Config voor permanente instellingen: exacte lengte, maximaal 128 bytes per slot, pluginversie/schema en validatie. Geen eigen Preferences/NVS/EEPROM/bestandssysteemopslag voor plugininstellingen, ook niet via afhankelijkheden. Geen wijzigingen in het interne opslagformaat; meld extra permanente opslagbehoefte vooraf. Houd de externe REST-API, MQTT, Homey, Home Assistant, centrale regeling, watchdog en OTA-module ongewijzigd. Geen Core- of andere pluginbestanden aanpassen, geen fictieve hardwaregegevens, geen automatische beveiligingsuitbreidingen. Meld expliciet als een vereiste niet binnen de API of hardware past. Omzeil nooit resource- of vermogensvalidatie.

Maak de pluginversie, configVersion (waar nodig), unieke ID, bronmap, README, changelog, GPIO-/resourceoverzicht en tests. Controleer de module- en datasheetvereisten. Geen verborgen wijzigingen aan productie, GitHub of aangesloten apparatuur. Rapporteer nauwkeurig welke tests zijn uitgevoerd: host/mock, daadwerkelijke ESP32-build en hardware. Lever de volledige eigen plugin-ZIP op.

---
