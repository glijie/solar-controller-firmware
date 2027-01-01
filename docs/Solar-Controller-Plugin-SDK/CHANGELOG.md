## v1.0.4 — 2027-01-01
- Naam en mapstructuur voor zelfstandige repository Solar-Controller-Plugin-SDK; Core v2027.01.01.04 blijft de geteste basis.
- Hoofdpagina met aanklikbare documentenindex, herstelde verwijzingen naar actuele SDK-bestanden en expliciete aanduiding van historische Core-documentatie.
- Historische API-tekst en vijf losse testresultaatbestanden verwijderd; validatie samengevat in tests/VALIDATIE.md. Alle uitvoerbare tests en tools behouden, manifest opnieuw gegenereerd.
- Geen wijziging aan SDK C/C++-bron, Core, demo-bron, referentieplugins, firmware, GPIO, MQTT, API of OTA.

## v1.0.3 — 2027-01-01
- Afgestemd op Core v2027.01.01.04. Nieuwe compacte opslagcodec in de host-SDK; Plugin API v1 / extension level 2 en Config-capaciteit 128 bytes ongewijzigd.
- Centraal opslagcontract toegevoegd aan documentatie, intake, ontwikkelopdracht, generator-README en testchecklist: geen eigen permanente pluginopslag.
- Offline regressietests voor schema 1/2, exacte payloadlengte, ontbrekende/vervangen selectie en maximale capaciteit. Contractcontrole uitgebreid met de relevante Core-opslagbestanden; referentiesuite voert NVS-mocktests uit.
- Geen wijziging aan Core, demo-bron, referentieplugins, firmware, GPIO, MQTT, API of OTA; geen hardwaretest uitgevoerd.

## v1.0.2 — 2027-01-01
- Neutrale documentatie en bijpassende Core .02 en pluginreferenties. API en SDK-broncode ongewijzigd.

## v1.0.1
- Extension level 2, actuele Core SDK, drie bijgewerkte referentieplugins en regressietests.

# Developer Kit changelog
## 1.0.0 — 2026-12-31
- Hardwareloos SDK-demo met complete v1 lifecycle, meerdere velden, configvalidatie, GPIO-claims, diagnose en correcte status zonder fysieke output.
- Exacte .07 API-hostsnapshot, bestaande pluginbronnen ongewijzigd, ontwikkelaar-/intake-/resource-/signaal-/testdocumentatie.
- Offline testscript, Core-contractcontrole, referentieregressierunner en veilige scaffoldgenerator.
- Gekende beperkingen van .07 expliciet gemaakt en in hosttests aangetoond. Geen Core-, firmware- of externe API-aanpassing.
- Geen Arduino/ESP32-hardwarevrijgave.
