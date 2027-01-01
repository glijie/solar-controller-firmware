# Solar Controller Plugin SDK v1.0.4
**Voor Core v2027.01.01.04 — Plugin API v1, extension level 2.**
Deze kit laat gebruikers zelfstandig bronplugins maken, aanpassen, compileren en testen zonder Core-bestanden te wijzigen. Het is geen nieuwe Core, geen kant-en-klare firmware en geen dynamische plugininstaller. Bijpassende referenties: Kemo 1.0.3, RobotDyn 1.0.3 en GP8630N 1.0.2. De referentiepluginmappen zijn ongewijzigde releases; hun oorspronkelijke README kan nog Core .02 noemen.

## Begin hier
1. Lees [START_HIER.md](START_HIER.md) en vul [PLUGIN_INTAKE.md](docs/PLUGIN_INTAKE.md) in voor de gewenste hardware.
2. Lees de [compatibiliteitsmatrix](docs/COMPATIBILITEIT.md), [GPIO- en resourcebeleid](docs/GPIO_EN_RESOURCES.md), [API-referentie](docs/API_REFERENCE.md) en **[configuratieopslag](docs/CONFIGURATIEOPSLAG.md)**.
3. Kopieer **alleen** [templates/sdk_demo/](templates/sdk_demo/) naar src/plugins/sdk_demo/ in je uitgepakte Core. De demo reserveert voorbeeld-GPIO's maar leest of stuurt geen fysieke hardware; werkelijke uitvoering blijft 0%. Test op een afzonderlijke ESP32 zonder aangesloten vermogenshardware.
4. Gebruik eventueel [tools/make_plugin.py](tools/make_plugin.py) om in een afzonderlijke werkmap een eigen hardwareloze scaffold te genereren. Maak daarna zelf de hardwaredriver aan de hand van de datasheet en geschikte voorbeelden.
5. Compileer de gehele app in de Arduino IDE met hetzelfde bord en dezelfde partitie als de werkende installatie. Selecteer de plugin in Multi Controller. Verifieer eerst compile en instellingen, voer daarna gecontroleerde hardwaretests uit.
6. Raadpleeg de [test- en releaseprocedure](docs/TEST_EN_RELEASE.md) vóór een release.

## Documentatie

| Document | Onderwerp |
|---|---|
| [START_HIER](START_HIER.md) | Beginnen, aanpassen en installeren |
| [PLUGIN_INTAKE](docs/PLUGIN_INTAKE.md) | Specificaties van de hardware vastleggen |
| [PLUGIN_ONTWIKKELOPDRACHT](docs/PLUGIN_ONTWIKKELOPDRACHT.md) | Opdracht voor nieuwe of aangepaste plugins |
| [API_REFERENCE](docs/API_REFERENCE.md) | Actuele Plugin API en callbacks |
| [CONFIGURATIEOPSLAG](docs/CONFIGURATIEOPSLAG.md) | Verplichte centrale opslag en schema's |
| [GPIO_EN_RESOURCES](docs/GPIO_EN_RESOURCES.md) | Beschikbare GPIO's, claims en conflicten |
| [SIGNAAL_EN_HARDWARE_RECEPTEN](docs/SIGNAAL_EN_HARDWARE_RECEPTEN.md) | Signaaltypen en referentievoorbeelden |
| [COMPATIBILITEIT](docs/COMPATIBILITEIT.md) | Geteste mogelijkheden en beperkingen |
| [TEST_EN_RELEASE](docs/TEST_EN_RELEASE.md) | Testen en pluginreleases |
| [VALIDATIE](tests/VALIDATIE.md) | Samenvatting van uitgevoerde tests |
| [CHANGELOG](CHANGELOG.md) | Versiegeschiedenis |

## Mappen
- [templates/sdk_demo](templates/sdk_demo/) — installeerbaar, **hardwareloos demonstratiesjabloon**; eigen velden, GPIO-claims, lifecycle, diagnose en configuratievalidatie.
- [examples/reference_plugins](examples/reference_plugins/) — huidige echte bronplugins [Kemo](examples/reference_plugins/kemo_m240/), [RobotDyn](examples/reference_plugins/robotdyn/) en [GP8630N](examples/reference_plugins/gp8630n/). Referentie en optioneel afzonderlijk installeren, niet de hele map in src zetten. Geen elektrische vrijgave.
- [docs](docs/) — API-contract, GPIO-samenvatting, resourceclaims, signaalrecepten, compatibiliteitsmatrix, intake, pluginontwikkelopdracht en test-/releaseprocedure.
- [host_sdk](host_sdk/) — exacte kopie van een beperkt deel van de Core .04 (2027)-API en de compacte opslagcodec voor offline tests. **Niet** in de firmware installeren of over een Core kopiëren.
- [tests](tests/), [tools](tools/) — Python 3 + C++11/g++ hosttests en generator. Linux/WSL voor de bestaande reference-regressies. Geen cloud of extern downloaden nodig voor de hosttests.

## Testcommando's
Voer uit vanuit de uitgepakte kit:

    python tools/run_sdk_tests.py
    python tools/run_sdk_tests.py --core "/pad/naar/Solar_Controller_Core_v2027_01_01_04"
    python tools/check_compatibility.py "/pad/naar/Solar_Controller_Core_v2027_01_01_04"
    python tools/run_reference_tests.py "/pad/naar/Solar_Controller_Core_v2027_01_01_04"
    python tools/make_plugin.py --id eigen_driver --name "Eigen driver" --out ./mijn_plugins

Op Windows kan Python via py -3 worden aangeroepen. C++-compiler zelf kiezen via --cxx; de regression suite verwacht Linux/WSL+bash+g++. Deze tools werken in tijdelijke mappen of een expliciet nieuwe scaffold-map. Wijzigen niets in de Core.
De meegeleverde tests bewijzen het interfacegedrag op de host. Geen echte Arduino/ESP32-build, fysieke uitgangstest, Homey/HA systeemtest of OTA praktijktest inbegrepen. Andere Core-versies kunnen compatibel zijn maar zijn niet automatisch gevalideerd. Onbekende hardware vereist een eigen datasheet, driver, resourcecontrole en veilige praktijktest.

## Belangrijke afspraken
- Geen bestaande REST-API, MQTT, HA-discovery, Homey-flowcontract, algemene regellogica, watchdog of OTA gewijzigd.
- Core bepaalt 0–100% toegestane aansturing; driver bepaalt eigen GPIO's, omzetting en hardwaregedrag.
- Permanente plugininstellingen uitsluitend via de centrale Config (max 128 gebruikte bytes per slot). Geen eigen NVS/Preferences/EEPROM/bestandssysteemopslag voor plugininstellingen. Zie [configuratieopslag](docs/CONFIGURATIEOPSLAG.md).
- Native plugins zijn geen sandbox. Claims kunnen alleen gedeclareerde resources vergelijken. Vertrouw en controleer de broncode.
- Geen garantie op iedere denkbare vermogensregelaar. Zie de matrix en gekende begrenzingen in de API.
- Een volledige BIN-OTA vervangt ook de meegecompileerde plugins. De bestaande GitHub-OTA is nog niet profielbewust. Publiceer de SDK als zelfstandige broncode-repository of SDK-release, niet als firmware-update. Publiceer eigen firmwarebuilds niet als algemene automatische OTA-update.

## Repository en versie
- Repositorynaam: `Solar-Controller-Plugin-SDK` (zonder versienummer).
- SDK-releasetag: `v1.0.4`, met bijbehorende Core-versie in de releasebeschrijving.
- Plaats de inhoud van de uitgepakte SDK-map in de root van die repository. De SDK is geen Arduino-sketch; kopieer nooit de volledige SDK naar de Core.
- [manifest.sha256](manifest.sha256) bevat integriteitschecks voor de meegeleverde bestanden; na een wijziging in de SDK opnieuw genereren. De SDK bevat geen BIN of OTA-manifest.
