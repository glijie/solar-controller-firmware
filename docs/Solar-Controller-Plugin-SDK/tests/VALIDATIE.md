# Validatie — SDK v1.0.4 (1 januari 2027)

Geteste Core: v2027.01.01.04, Plugin API v1 / extension level 2. Compiler: g++ 14.2.0. De volledige testreeks is opnieuw uitgevoerd na opschoning.

| Controle | Resultaat |
|---|---|
| Offline SDK-test met snapshots van de API en compacte opslagcodec | Geslaagd |
| Dezelfde SDK-test tegen de actuele Core | Geslaagd |
| Generator: unieke ID, compileerbare hardwareloze scaffold, weigert overschrijven en gereserveerde ID | Geslaagd |
| Contractcontrole: 9 API/SDK-bestanden en 33 contractbestanden | 42 identiek aan de Core-referentie |
| NVS-mocktests: oude en compacte opslag, volle opslag, onderbreking en herstart | Geslaagd |
| Core- en Kemo-, RobotDyn-, GP8630N-regressies, zelfstandig en gemengd | Geslaagd |
| Lokale Markdown-verwijzingen en pakketintegriteit | Geslaagd |

De drie meegeleverde referentieplugins en hun documentatie zijn byte voor byte identiek aan de reeds uitgeleverde releases. Demo-C++ en host SDK eveneens ongewijzigd.

## Tests opnieuw uitvoeren

Volg de [testcommando's in de README](../README.md#testcommandos) en de [test- en releaseprocedure](../docs/TEST_EN_RELEASE.md). Losse gegenereerde testresultaatbestanden zijn uit de publicatiemap verwijderd; de uitvoerbare tests en generator zijn behouden.

## Grenzen van de validatie
De tests valideren broncompatibiliteit, codec en gesimuleerd gedrag. Geen daadwerkelijke Arduino/ESP32-build, fysieke uitgangstest, OTA of live Homey/HA systeemtest door deze kit. Hosttests bewijzen geen daadwerkelijk NVS-geheugenbeheer of hardwaregedrag. Bekende API-beperkingen staan in [COMPATIBILITEIT.md](../docs/COMPATIBILITEIT.md). De demo stuurt geen fysieke hardware aan. De hardware van elke echte nieuwe plugin moet afzonderlijk worden gevalideerd. Er zijn geen Core- of pluginbestanden buiten deze nieuwe SDK gewijzigd.
