# Test- en releasecontract
Test eerst in software, dan in gecontroleerde laagspanningsopstelling. Deze kit levert geen elektrische goedkeuring. Laat passende fysieke uitschakeling en veiligheid verifiëren; verlies van I2C kan bijvoorbeeld een laatst ingestelde DAC-uitgang laten staan.

## 1. Hosttests
- [ ] SDK-test op snapshot en actuele Core ([run_sdk_tests.py](../tools/run_sdk_tests.py), optie `--core PATH`).
- [ ] Contractcontrole ([check_compatibility.py](../tools/check_compatibility.py), argument `PATH`). Afwijking is review, geen automatische update.
- [ ] Referentiesuite tegen Core ([run_reference_tests.py](../tools/run_reference_tests.py), argument `PATH`).
- [ ] Voeg eigen tests toe voor config, migratie, claims, commandogrenzen, fysieke adapter met mocks, stop, herstel en status. Meegeleverde tests valideren niet willekeurige nieuwe code.
- [ ] Controleer uniek ID, volgorde van registratie, schema/ID bij herstart, geen verborgen Core-aanpassingen.
- [ ] Controleer Config.length, configuratieschema en bron/afhankelijkheden op ongewenste eigen permanente opslag volgens [CONFIGURATIEOPSLAG.md](CONFIGURATIEOPSLAG.md).

## 2. Arduino build (nog niet door deze kit uitgevoerd)
- [ ] Gebruik exact werkende ESP32-bordinstelling, Arduino-ESP32 package en libraries. No FS 4MB (2MB APP x2), geen partitie- of bootloaderwissel.
- [ ] Kale Core, afzonderlijke plugin, samen met bedoelde andere plugins. Noteer flash/RAM en beschikbaar OTA-slot; niet meer dan de echte partitie.
- [ ] Kopieer alleen pluginmap naar src/plugins; geen tests, host_sdk, toolbestanden of referentiedirectory's in src.
- [ ] Verifieer elk lokaal slot, validatie van velden, dubbele GPIO's/adressen, ontbreken plugin, verkeerde versie, reboot, opslag. Onjuiste selectie moet geen vermogensopdracht activeren. Test herhaald wisselen en opslaan, ontbrekende plugin, herstel na opnieuw toevoegen en behoud van overige slots. Controleer NVS-statistieken; bij geplande downgrade vooraf oude NVS back-uppen.

## 3. Veilige praktijktest
- [ ] Test eerst met aparte ESP32 zonder netlast. Controleer init, 0%, stop, reset, wijziging, OTA en verlies van communicatie/opdracht met passende laagspanningsmeetopstelling.
- [ ] Controleer 0/25/50/75/100% aansturing (alleen wanneer hardware dat toelaat), resolutie, tijdgedrag, kalibratie, minimumgrens en foutmelding; onderscheid bevestigde aansturing van werkelijk gemeten vermogen.
- [ ] Test herstelde verbinding zonder oude opdracht automatisch te hervatten. Test conflictcombinaties, resources vrijgeven en gevallen waarin fysieke nul niet bevestigd kan worden.
- [ ] Test bestaande Homey flows, Home Assistant discovery/MQTT state/commands, ruwe P1-waarde, sensor, scenario's, fasegrenzen, groep, netwerk-slave. Geen wijzigingen aan externe topics, JSON-velden, eenheden of externe API zonder apart afgesproken migratie.
- [ ] Test uitsluitend bedoelde complete BIN handmatig OTA op testapparaat; geen algemene Github-release. Pluginbewuste auto-OTA is nog open.

## 4. Pluginrelease
- [ ] Uniek stabiel ID, pluginversie verhogen bij wijziging. configVersion alleen bij schemawijziging; expliciete migratie of herconfiguratie.
- [ ] Vereiste Core/API/ext-level en board, gekozen pins en hardware/datasheet, foutgedrag, beperkingen/veiligheid, broncode, testresultaten (host vs ESP32 vs hardware) in README.
- [ ] Maak ZIP met enkel de eigen pluginmap (cpp/h + README/CHANGELOG). Geen Core, binaire firmware of credentials. Gebruiker compileert volledige app.
- [ ] Deel geen bêta als universeel bewezen hardwaredriver. Ook uitbreidingen van resourcecategorie of outputcontract pas na afzonderlijke review.
