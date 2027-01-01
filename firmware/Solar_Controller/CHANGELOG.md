## Testvariant .05 — compacte OTA-certificaten

- Het interne firmwareversienummer blijft v2027.01.01.05. Deze afzonderlijke test-ZIP vervangt de volledige CA-bundel uitsluitend bij de bestaande GitHub BIN-download door een beperkte PEM-verzameling met negen vertrouwde roots. TLS- en hostnaamvalidatie blijven ingeschakeld.
- Geen wijziging in instellingen, prijsregeling, plugins, URL's, updatecontrole, handmatige OTA, auto-update of andere functionaliteit.
- Het definitieve flashvoordeel en functioneren moeten door compilatie en een praktijktest worden bevestigd. Zie [testinstructies en certificaten](docs/OTA_Compact_TLS.md).
- Gebruik dezelfde Kemo-plugin en boardinstellingen als bij de gewone .05. Publiceer deze testvariant niet voordat de test is geslaagd.

## v2027.01.01.05 — 2027-01-01: OTA HTTPS-correctie
- De online BIN-download gebruikt de ingebouwde vertrouwde CA-bundel van Arduino-ESP32 4.0.0, vóór `begin(url)`. De retourwaarde van `begin()` wordt gecontroleerd.
- Aanleiding: `BIN HTTP -1` bij de bestaande OTA-download; de versiecontrole en handmatige BIN-upload werkten wel. Deze correctie behoudt HTTPS-certificaatvalidatie.
- GitHub-URL's, versiecontrole, handmatige OTA, auto-update, pluginstop, regelcode, instellingen en NVS zijn verder onveranderd.
- Bijpassende plugins ongewijzigd: Kemo 1.0.3, RobotDyn 1.0.3 en GP8630N 1.0.2. Core ZIP bevat zoals voorheen geen fysieke plugin; gebruik voor het publieke BIN dezelfde plugincombinatie als .04.
- Compileren met Arduino-ESP32 4.0.0, dezelfde board/partitie-instellingen; controleer de extra flashruimte voor de CA-bundel en dat NTP OK is. Bronvergelijking uitgevoerd; nog geen ESP32-compilatie of OTA-praktijktest.
- Gebruikers bij wie de online update faalt, installeren eenmalig de passende .05 BIN via het handmatige OTA-uploadscherm. Publiceer .05 pas als Latest na een geslaagde praktijktest.

## v2027.01.01.04 — 2027-01-01: NVS-opslag
- Schema 1 (516 bytes) voor pluginselectie blijft leesbaar. Schema 2 bewaart uitsluitend de werkelijk gebruikte ID- en configuratiebytes, legacygegevens en een checksum. Schrijven onder dezelfde NVS-blobkey met terugleescontrole; onbekende/beschadigde formaten worden niet overschreven.
- 35 bestaande float-instellingen worden verliesvrij gemigreerd naar afzonderlijke U32-sleutels met prefix `f_`. De oude blob wordt pas na succesvolle terugleescontrole verwijderd. Bij mislukte migratie blijft de leesfallback naar de oude waarde bestaan. Geen wijziging in waarden, defaults of regelberekeningen.
- 19 expliciet opgesomde ongebruikte opslagkeys worden verwijderd. Historische `mc_hw` en `mcN_pin`, wifi, meter, MQTT en overige configuratie blijven behouden. Geen NVS-reset, geen wijziging aan partitietabel.
- Bijpassende plugins: Kemo 1.0.3, RobotDyn 1.0.3, GP8630N 1.0.2; Plugin API blijft identiek. De Core bevat geen fysieke plugin.
- OTA-implementatie, GPIO, PWM, watchdog, beveiliging, HTTP API en MQTT niet gewijzigd. **Let op:** oudere firmware kan de nieuwe NVS-indeling niet lezen. Voor een eventuele downgrade eerst een NVS-back-up van vóór deze migratie bewaren; zonder die back-up kunnen oude firmwareversies instellingen terugzetten naar defaults. Deze wijziging blokkeert OTA/downgrade niet softwarematig.
- Hosttests en broncontroles: zie `tests/compact_nvs_results.txt` en `tests/plugin_nvs_regression_results.txt`. Geen echte ESP32-compilatie of hardwaretest uitgevoerd. Controleer na opstarten de seriële `[NVS]`-regels en het bewaren van selecties bij herstart.

## v2027.01.01.02 — 2027-01-01
- Neutrale documentatie en broncodecommentaren, nieuwe versieaanduidingen. Homey Energy Dongle behoudt teststatus (bèta).
- Bijpassende plugins Kemo 1.0.3, RobotDyn 1.0.3 en GP8630N 1.0.2; regeling, GPIO, MQTT, REST, OTA en opgeslagen configuraties ongewijzigd.

## v2027.01.01.01 — 2026-12-31

## v2027.01.01.01 — compacte, hardware-neutrale Core
- Core ontvangt percentages. Plugins kiezen afzonderlijk de standalone-voorafronding en de toegestane eindafronding. Kemo en RobotDyn behouden de historische 255 stappen vóór de standalone-planner; Kemo behoudt ook de oorspronkelijke eindafronding. GP8630N gebruikt de oorspronkelijke native precisie, ook in standalone.
- Eén generieke instellingenweergave en opslagpad voor ChoiceEditor en FieldEditor; bestaande veldnamen, keuzes per slot, configversies, migratie en bestaande RobotDyn DIM-vrijgave blijven behouden.
- Eén compact pluginregister. Optionele meetbronparser wordt alleen geregistreerd door GP8630N; de Core verzorgt metertransport, timeout en reguliere fallback.
- Verwijderd: ongebruikte tempnaamhelper, ongebruikte oude OTA-task; voormalige PWM-frequentie/resolutieargumenten in Core zonder functie. Werkende OTA-paden niet aangepast. Historische migratiegegevens blijven staan.
- Nieuwe bijpassende bronplugins: Kemo 1.0.2, RobotDyn 1.0.2 en GP8630N 1.0.1. Installeer deze versies opnieuw bij deze Core. Geen nieuwe vrijgave, watchdog, GPIO-keuze of API/MQTT-protocolwijziging.
- Geen fysieke plugin in Core ZIP. Geen Arduino/ESP32-build, flashmeting, netspanningstest of GitHub-publicatie in deze omgeving. Zie tests/optimization_results.txt.

- Nieuwe installatie met precies één compatibele plugin kiest automatisch die plugin voor lokale regelaar 1; standaardconfiguratie van de plugin.
- Opgeslagen keuzes, ook none, blijven behouden bij updates en uitbreiding van de registry; geen nieuwe bevestiging of andere werking.

## v2026.12.31.08 — 2026-12-31
- Verplichte handmatige bevestiging bij geldige historische hardwareselectie verwijderd. Generieke automatische migratie gebruikt de bestaande plugin-eigen legacy-callback en bewaart de gevalideerde configuratie.
- Afzonderlijke RobotDyn 1.0.1 herstelt de oorspronkelijke opgeslagen DIM-vrijgave (A2) en diagnose (2). Geen wijzigingen aan timing, GPIO of oorspronkelijke diagnosebeveiliging.
- Kemo 1.0.1, GP8630N 1.0.0, normale regelwerking, OTA, MQTT en REST ongewijzigd.

## v2026.12.31.07 — generieke Plugin API uitbreiding
- API v1 descriptor- en configlayout blijven gelijk; optioneel extension level 1.
- Generieke multi-field editor, optionele schema-voorstelmigratie, I2C bus/pin/adresclaims, lokale hold zonder PWM-kwantisatie, NORMAL groepsfilter-callback.
- GP8630N afzonderlijk; Kemo 1.0.1 en RobotDyn 1.0.0 ongewijzigd.
- Oude NORMAL-route wanneer filter uit is; expliciete opt-in voor één groepsfilter; originele HomeWizard telegram/meet-ID route alleen voor gefilterde NORMAL.
- Geen veranderingen aan bestaande externe REST/MQTT/HA discovery of OTA broncode; geen publicatie.
- Hosttests en broncontractcontrole geslaagd; daadwerkelijke ESP32-compilatie en hardwaretest open.

## v2026.12.31.06 — RobotDyn afzonderlijke broncodeplugin
- Uitsluitend generieke optionele plugin-koppelingen voor diagnoseweergave en controle van voorgestelde configuratiewijzigingen vóór opslag. Geen driver-ID hardcoded in Core-runtime.
- Losse RobotDyn 1.0.0: oorspronkelijke GPIO's, 50 Hz ISR, timing, RMT-puls, faseberekening, ramp, TEMP/FAN, vrijgave en bestaande stopvoorwaarden. Aansluit-/loskoppeladapter voor de bestaande Plugin API, geen nieuwe regelbeveiliging.
- Kemo 1.0.1 blijft ongewijzigd; Core-regeling, OTA en partitie blijven zoals in .05.
- Hosttests (Core, Kemo, RobotDyn afzonderlijk en beide samen) en bronaudit geslaagd. Werkelijke Arduino-ESP32-compilatie en hardwaretests open; geen GitHub-release.

## v2026.12.31.05 — optionele diagnosefase
- Generieke opt-in `registerDeferredReady`: geslaagde initialisatie met 0% en geen actieve opdracht kan gekoppeld blijven terwijl een plugin op gereedheid wacht. Een plugin zonder opt-in volgt de bestaande strikte startcontrole.
- Kemo 1.0.1 ongewijzigd; descriptor-layout, OTA, regeling, instellingen en partitie ongewijzigd.
- Hosttests inclusief opt-in, wachten, verse opdrachten, foutstart en bestaande Kemo-regressie geslaagd; werkelijke ESP32-compilatie en hardwaretests nog open.
- RobotDyn-plugin wordt nog niet meegeleverd; deze correctie maakt de diagnosefase mogelijk.

## v2026.12.31.04 — oorspronkelijke OTA hersteld
- Volledige OTA-module uit v2026.12.29.01 teruggezet, inclusief handmatige upload, online check, Update nu en auto-update.
- Uitsluitend de hardwareafhankelijke stop-aanroepen vervangen door de bestaande generieke plugin-stop. Geen nieuwe profielcontrole, geen wijziging in instellingen, URL's of overige firmware.
- Geen publicatie op GitHub; profielbewuste updates worden later besproken. Kemo 1.0.1 blijft ongewijzigd.
- Bronaudit en host/syntax-tests geslaagd; echte ESP32-compilatie en OTA-praktijktest open.

## v2026.12.31.03 — correctie stap 3
- De oorspronkelijke 8-bit PWM-afronding voor Kemo is hersteld: lroundf((percent / 100.0f) * 255). De manager accepteert de bijbehorende kwantisering.
- De toegevoegde lokale opdracht-watchdog vervalt voor Kemo. De bestaande netwerkopdracht-timeout blijft gelden.
- Een optionele legacy-PWM-registratie houdt de aanpassing beperkt tot de plugin die deze aanmeldt; descriptor-layout, overige plugins, regelalgoritmes, instellingen en OTA blijven ongewijzigd.
- Gebruik de bijbehorende Kemo M240 plugin 1.0.1. Hosttests geslaagd, ESP32-compilatie en hardwaretests nog niet uitgevoerd.

## v2026.12.31.02 — stap 3 (Core voor afzonderlijke Kemo-plugin)
- Generieke keuze-editor en expliciete legacy-proposal via plugin API v1.
- GPIO-conflictvalidatie bij opslaan; gereedheidscontrole bij initialisatie.
- Nieuwe diagnosevelden gpio en legacy_duty uitsluitend in /api/plugins.
- Kemo M240 wordt apart geleverd, niet in de kale Core. Geen OTA-vrijgave.
- Hosttests geslaagd; werkelijke ESP32-compilatie en fysieke regressietests nog open.

## v2026.12.31.01 — stap 2 (kale Core, ontwikkelbron)
- Hardwareaansturing losgekoppeld: generieke Plugin API v1, registry, resourceclaims, lifecycle en stop-latch.
- Geen Kemo/RobotDyn-broncode in Core; GPIO22 (DS18B20), GPIO18 (relais) en reservering GPIO33 behouden.
- Dynamische pluginselectie en pluginoverzicht; ontbrekende legacy-selecties blijven herkenbaar en geblokkeerd.
- NVS-selectieblob met versie, checksum en readback; bestaande legacy-sleutels niet overschrijven. Volledig per-plugin archief volgt.
- OTA-UI en instellingen behouden, installatie tijdelijk geblokkeerd tot profielbewuste stap 6. Niet publiceren als legacy OTA.
- Hosttests en geselecteerde syntax-/bronaudit geslaagd; geen ESP32-build of hardwaretest. Zie TESTVERSLAG.

## v2026.12.29.01 - RobotDyn-vrijgave en diagnose

- De fan-opdracht staat onder de lokale RobotDyn-keuze; dit is geen toerentalmeting.
- De vrijgave werd altijd geweigerd omdat de controle al een opgeslagen vrijgave vereiste. De eerste controle gebruikt nu alleen de actuele hardwarediagnose; de runtime blijft een opgeslagen vrijgave eisen.
- De diagnose van controller 1 staat onder de hardwarekeuze. RMT-klok, geheugen en zendinstellingen worden na kanaalreservering expliciet gezet en gecontroleerd; een resterende afwijking wordt per register gemeld. Een mislukte koppeling maakt Runtime validatie niet OK. Diagnose 0% geeft geen DIM-pulsen. TEMP wordt voorlopig niet gemeten en blokkeert DIM niet; FAN krijgt continu een aan-opdracht.

## v2026.12.15.04 - Daglichtbalk verwijderd

- Daglichtverlenging is via MQTT instelbaar en als Home Assistant getal zichtbaar; REST en statusvelden zijn vastgelegd voor een toekomstige Homey-app.
- In Energy strategy staat Uit onderaan de schemakeuze; de opgeslagen moduswaarden zijn gelijk gebleven.
- Legionella toont in de prijsplanning een tijdvak van geplande start tot uiterste eindtijd, ook over middernacht. De regelcode is niet gewijzigd.
- De toelichting bij de prijsplanning luidt nu: Gepland advies en aansturing.
- Temperatuursensoren en OTA gebruiken dezelfde breedte als de overige instellingenpanelen.
- De gasgrafiek toont vaste gasprijzen direct na herstart met eigen gasdagdatums; omschakelen naar Spot is niet meer nodig.
- De gele ELEC-balken tonen alleen tijden; gekozen plan of prognose staat bij aanklikken. Een onbedoeld vraagteken in de balktekst is verwijderd.
- De ELEC-planning toont naast het actuele plan ook prognoses voor volgende dagdelen. Het nachtelijke dagdeel wordt voor de grafiek over middernacht berekend. De regeling zelf is niet aangepast.
- De afzonderlijke daglichtbalk is uit de prijsplanning verwijderd. De zonregelingsbalk en de daglichtinformatie op het Dashboard blijven beschikbaar.

## v2026.12.15.03 - Daglichtschema en Slim begrenzing

- Slim begrenst het gevraagde aantal blokken tot de beschikbare daglichtblokken; het handmatige venster wordt niet meer als terugval gebruikt.
- Een afzonderlijke daglichtmodus staat de normale overschotregeling toe van zonsopgang tot zonsondergang, met 0 tot 60 minuten verlenging aan beide kanten.
- De prijsplanning toont het gekozen daglichtvenster en de begrenzing. Altijd actief blijft ongewijzigd.

## v2026.12.15.02 - Planning bij stroomprijzen

- Prijzen toont inklapbare planningsbalken voor vandaag en morgen met zonregeling, daglicht, ELEC-advies, ELEC-blokken, prijsboost en geplande legionellastart.
- De daggrafieken delen een tijdsas met de balken. Aantikken toont tijden en bij vandaag staat een lijn voor de actuele tijd.

## v2026.12.15.01 - Instellingen opslaan

- Bij een verbroken verbinding op /settings/save verdween het formulier achter een browserfout. Opslaan verstuurt per onderdeel een kleiner formulier. Gewone wijzigingen laten de lokale uitgangen gekoppeld. De pagina meldt ontbrekende bevestiging en MQTT-publicaties volgen buiten de opslaghandler.
- Hardwarevalidatie en het opnieuw koppelen van uitgangen blijven bij Multi Controller. De aparte vrijgavecontrole blijft actief.

## v2026.12.14.05 - RobotDyn op 50 Hz

- RobotDyn op 50 Hz filtert vroege Z-C-flanken, berekent de ontsteking per halve periode en blokkeert te late pulsen. De diagnose toont vier tellers. De ADC wordt voor de pininstelling geïnitialiseerd.
- Extra tijdmarge bij herstart voorkomt schakelen op dezelfde ondergrens. Kemo blijft ongewijzigd.

## v2026.12.14.04 - Naam van de vermogensregelaar

- De keuze RobotDyn 40 A heet nu RobotDyn 16/24/40 A bij alle lokale vermogensregelaars met TEMP en FAN.

## v2026.12.14.03 - RobotDyn met diagnose en afzonderlijke vrijgave

- RobotDyn gebruikt per uitgang een begrensde RMT-puls voor faseaansnijding. Diagnose toont Z-C, TEMP en FAN. De DIM-uitgang vereist afzonderlijke vrijgave met geldige signalen.
- De vorige versie blokkeerde de driver bij ontbrekende cacheveilige GPTimer-configuratie. Nu rondt de RMT-hardware een gestarte puls af. Bij gemiste timerintervallen vervallen geplande pulsen.
- Eerdere RobotDyn-profielen starten met DIM uit. Een slave wacht na herstel op een nieuwe masteropdracht.

## v2026.12.14.02 - RobotDyn-driver met geblokkeerde hardware

- RobotDyn-driver toegevoegd met faseaansnijding, nuldoorgangscontrole, temperatuurbeveiliging, ventilatorregeling en stop bij OTA. De hardware blijft geblokkeerd tot verificatie van print en interruptveiligheid.
- De instellingen tonen de blokkeerreden. Kemo behoudt LEDC. CUR-S blijft buiten gebruik.

## v2026.12.14.01 - Vaste pinindeling voor RobotDyn

- Per lokale uitgang zijn er twee keuzes, Kemo M240 en RobotDyn 40 A. RobotDyn 1 gebruikt altijd GPIO23 voor Z-C. De oude keuze met GPIO34 blijft geblokkeerd tot de gebruiker opnieuw kiest.

## v2026.12.13.02 - Compilatiefout in MultiControllerConfig.cpp

- De ontbrekende declaratie van usedExtra in mcClampConfig is hersteld. De controle op dubbele Kemo-pinnen kan weer bijhouden welke pinnen al zijn toegewezen.

## v2026.12.13.01 - Lokale vermogensregelaars

- Per lokale uitgang is Kemo M240 of RobotDyn 40 A instelbaar. De firmware controleert de pinindeling en voorkomt PWM op RobotDyn-uitgangen. RobotDyn blijft uitgeschakeld.
- GPIO32 werd bij elke start en herconfiguratie als uitgang laag gezet. De firmware houdt rekening met de TEMP-functie van controller 3. Bestaande instellingen zonder hardwareprofiel blijven Kemo.

## v2026.12.11.01 - Legionellaplanning

- De temperatuurmodus staat boven het duurveld. Het label wisselt tussen Cyclusduur (min) en Maximale cyclusduur (min). De temperatuurinstellingen zijn zichtbaar wanneer de modus aanstaat. Het veld voor de holdtijd heet Holdtijd.

## v2026.11.22.04 — Modern als vaste weergave

- Modern is de vaste weergave op alle pagina’s. Het paneel Weergave is verwijderd.
- De oude thema’s en hun losse dashboardgrafieken zijn uit de webbestanden verwijderd.
- De Homey Energy Dongle gebruikt de compacte lokale verbinding uit de voorgaande bronrelease.
- Homey Energy Dongle heeft teststatus (bèta).

## v2026.11.22.03-alpha — Compactere Homey-koppeling

- Voor de Homey Energy Dongle bevat de meegeleverde WebSockets-bibliotheek op ESP32 alleen de lokale verbinding die Athom documenteert.

## v2026.11.22.02-alpha — Homey Energy Dongle (bèta)

- Extra meetbron Homey Energy Dongle (bèta) in de bestaande meetbronkeuze.
- Rechtstreekse lokale WebSocket op poort 80, pad /ws. De meting bevat alleen nettovermogen en fasestromen L1, L2 en L3.
- Ondersteunt onversleutelde DSMR-teksttelegrammen met geldige CRC. De bron markeert waarden ouder dan vier seconden als ongeldig.
- De bestaande regelcyclus leest nettovermogen en fasestromen uit hetzelfde telegram. De drie bestaande meetbronnen behouden hun eigen uitlezing.
- WebSockets 2.7.2 is meegeleverd in de Arduino-sketch.

## v2026.11.22.01 — Modern

- Het thema heet nu Modern. De overbodige tekst onder de themakeuze is verwijderd.
- Informatie en Dashboard verversing gebruiken de donkere Modern-stijl. Informatie toont 14 klikbare links naar bestaande API’s.
- De webinterface serveert gedeelde CSS en JavaScript gecomprimeerd. De ingebouwde Modern-kopafbeelding is geoptimaliseerd.
- Liveverversing van netvermogen, PWM en fasestromen gebruikt de bestaande API. De regeltechniek is ongewijzigd.

## v2026.11.21.01 ? Modern 2027 op alle pagina?s

- Dezelfde fotokop, navigatie en stijl voor kaarten, grafieken en formulieren op alle hoofdtabbladen en op de firmware-update-, voortgangs- en herstartschermen.
- Mobiele uitlijning van de updateknoppen en de Legionella-starttijd.
- Gedeelde stijlen worden apart geladen in Modern 2027. Licht en Donkere modus behouden hun bestaande weergave.

## v2026.11.18.02 — Dashboard volledig laden op de ESP32

- Modern 2027 verstuurt de Dashboard-HTML, JavaScript en navigatie als afzonderlijke delen. Zo past elk deel binnen de tekstbuffer van de ESP32.
- Het menu en de liveverversing gebruiken de bestaande navigatie en P1-API.

## v2026.11.18.01 — Modern 2027-dashboard

- Modern 2027 is als extra thema beschikbaar via **Instellingen → Weergave**.
- Netvermogen, Boiler PWM, fasestromen, snelle acties en de scenariostatus hebben een vernieuwde weergave.
- Regeloverschot staat onder de netmeter. De regel **Regelfout** is uit deze weergave verwijderd.
- Netvermogen en Boiler PWM staan in één livegrafiek met afzonderlijke assen voor watt en procent.
- De bestaande thema’s en de regeltechniek zijn behouden.

## v2026.11.06.01 — Home Assistant MQTT-correcties (issue #34)

- Vijf MQTT `number`-entiteiten gebruiken voortaan minimale stapgrootte `0.001` (HA 2026.11).
- `leg_temp_c` publiceert `None` bij ontbrekende/geldige sensor niet beschikbaar in plaats van de ongeldige numerieke tekst `unknown`.
- Handmatig zon-tijdvenster via MQTT accepteert nu zowel `HH:MM` als bestaande gehele minuten; ongeldig formaat wordt genegeerd.
- MQTT-instelbereiken afgestemd: zonblokken 1–96; energiebelasting en inkoopkosten 0–500 ct/kWh; BTW 0–100%; boostdrempel -500 t/m 500 ct/kWh.
- Boilervermogen: HA-maximum 10.000 W bewust behouden, omdat de firmware geen fysieke bovengrens valideert.
- Bestaande Home Assistant-entiteiten, topics, wifi/MQTT-herstelfuncties, REST/Homey en DS18B20-publicatie zijn niet gewijzigd.

## v2026.10.24.01 — ELEC-blokken per dagdeel

- Instelbaar **Aantal dagdelen**: `1` of `2`.
- Standaard `1`: bestaande planning blijft ongewijzigd.
- Bij `2` verschijnen twee instelbare tijdgrenzen, standaard **07:00** en **19:00**.
- De grenzen vormen automatisch twee onafhankelijke perioden: standaard **19:00–07:00** en **07:00–19:00**.
- Per dagdeel wordt afzonderlijk de bestaande N-selectie uitgevoerd: alleen aaneengesloten blokken waarin ELEC goedkoper is dan GAS, maximaal N.
- Het nachtdeel kan over 00:00 doorlopen en morgenprijzen meenemen wanneer deze beschikbaar zijn.
- Geen overige functionele wijzigingen.

## v2026.09.19.02 - step317 ELEC_BLOCKS_BOILER_TARGET

- Eigen toggle toegevoegd: **Gebruik boiler-doeltemperatuur bij ELEC-blokken**.
- Slimme N-blokkenregeling gebruikt nu de expliciet gekozen boilersensor (`legTempAddrStr`) en niet langer de controller-temperatuurvrijgave.
- Geen vaste sensornaam of sensornummer: het opgeslagen DS18B20-adres is leidend.
- Geen sensor gekozen / sensor ongeldig: temperatuur speelt geen rol en prijsplanning blijft werken.
- Toggle AAN: AUTO_ELEC stopt bij de ingestelde boiler-doeltemperatuur.
- Toggle UIT: doeltemperatuur stopt de N-run niet.
- Nieuwe warmtevraag kan opnieuw worden herkend bij afkoelen tot doeltemperatuur minus 5 °C.
- Legionella **Planning** en **Temperatuur-modus gebruiken** beïnvloeden deze nieuwe toggle niet. Alleen een daadwerkelijk actieve Legionella-run houdt zijn bestaande prioriteit.
- Nieuwe toggle toegevoegd aan Home Assistant/MQTT en REST/Homey (`heat_ch_bt`).
- Statusdiagnose uitgebreid met gekozen sensor, actuele temperatuur, doeltemperatuur en herstartgrens.

## v2026.09.19.01 - step316 HOMEY_HA_HEAT_CONTROL_COMPLETE

- Home Assistant MQTT Discovery uitgebreid met bestuurbare schakelaars voor **Advies Gas vs Elektra** (`heat_auto`) en **Voer ELEC-advies uit** (`heat_exec_el`).
- Home Assistant toont nu ook **Verwarmadvies** en **Verwarmen via ELEC-advies actief**.
- MQTT retained state/command topics toegevoegd: `heat/auto/state|set` en `heat/exec_el/state|set`.
- `/api/config` uitgebreid met `heat_auto`, `heat_exec_el`, `heat_kwhm3`, `heat_geff`, `heat_eeff`, `heat_hyst`, `heat_minsw`.
- `/api/config` uitgebreid met fasebewaking (`pg_*`), prioriteits-soft-start (`ss_*`) en Legionella-relaisautomatisering (`leg_rel_*`) voor REST/Homey.
- `/api/status_light` uitgebreid met `heat_exec_active`, slimme ELEC-blokkenconfig en compact plan/start/einde/interval.
- Externe wijzigingen die de Gas-vs-Elektra-beslissing of slimme planning beïnvloeden invalidateren het lopende plan en laten de planner opnieuw rekenen.

## v2026.09.18.06 - step315 HA_HOMEY_CHEAP_ELEC_CONTROL

- Home Assistant MQTT Discovery: nieuwe schakelaar voor `Alleen goedkoopste ELEC-blokken`.
- Home Assistant MQTT Discovery: nieuw instelbaar getal `Max. goedkoopste aaneengesloten ELEC-blokken` (1..96).
- MQTT state/set topics toegevoegd voor beide instellingen.
- `/api/config` uitgebreid met `heat_ch_en` en `heat_ch_n` voor Homey/REST-bediening.
- Externe wijzigingen resetten direct het huidige slimme ELEC-plan zodat opnieuw wordt gepland.
- Bestaande step314-regellogica is verder ongewijzigd.

## v2026.09.18.05 - step314 AUTO_ELEC_REST_OF_DAY_OPTIMIZER

- Nieuw slim AUTO_ELEC-plan kijkt vanaf NU tot 24:00 naar alle resterende blokken van vandaag.
- Alle toekomstige blokken met geldig ELEC-advies kunnen meedoen; GAS-blokken breken een aaneengesloten venster en worden nooit toegevoegd.
- Als een volledige reeks van N bestaat, wordt de goedkoopste aaneengesloten reeks van precies N gekozen.
- Als N nergens volledig haalbaar is, wordt de langste geschikte reeks onder N gekozen; bij meerdere even lange reeksen wint de goedkoopste.
- Geldt voor iedere N-waarde. Eerste activering kan daardoor bewust wachten op een goedkoper venster later op dezelfde dag.
- Nieuwe dag, GAS -> later ELEC en nieuwe temperatuur-warmtevraag openen opnieuw een plan vanaf dat moment tot 24:00.
- Temperatuurgedrag uit step313 blijft behouden: stoptemperatuur begrenst alleen wanneer Temperatuur-modus gebruiken AAN staat.
- Helptekst bij de instellingen gecorrigeerd zodat het temperatuurgedrag overeenkomt met de firmware.

## v2026.09.18.04 - step313 AUTO_ELEC_TEMP_MODE_SPLIT

- Temperatuurmodus AAN: bestaande start-/stop-hysterese blijft leidend voor slimme AUTO_ELEC.
- Temperatuurmodus UIT + sensor toegewezen: stoptemperatuur onderbreekt de N-run niet meer; de gekozen goedkope ELEC-blokken worden afgemaakt.
- Bij temperatuurmodus UIT blijft de sensor wel actief als detector voor nieuwe warmtevraag: na eerst boven starttemperatuur te zijn geweest, geeft een latere daling tot/op starttemperatuur opnieuw recht op een nieuw N-plan bij ELEC-advies.
- Zonder sensor blijft de bestaande prijs-/periodeherstart van step312 gelden.
- `/api/heat_compare` uitgebreid met `cheap_temp_mode_enabled`.
- Overige step312-planning ongewijzigd.

## v2026.09.18.03 - step312 AUTO_ELEC_DAY_REPLAN_TEMP_DEMAND

- Slimme goedkoopste-ELEC-planning beperkt tot de resterende blokken van vandaag; morgen kan vandaag niet meer uitstellen.
- Om 00:00 wordt altijd opnieuw gepland.
- Als `N` groter is dan de resterende aaneengesloten ELEC-periode van vandaag, worden alle resterende geschikte blokken gebruikt en kan het huidige blok direct starten.
- GAS goedkoper stopt AUTO_ELEC direct; een latere nieuwe ELEC-periode op dezelfde dag krijgt opnieuw een vers N-plan.
- Een aan controller 1 toegewezen DS18B20 wordt voor deze functie gebruikt, ook wanneer de normale temperatuurvrijgave uit staat.
- Bestaande start-/stoptemperatuur wordt als hysterese gebruikt: stoptemperatuur bereikt = warmtevraag klaar; later weer op/onder starttemperatuur = nieuwe warmtevraag en nieuw N-plan bij ELEC-advies.
- Zonder toegewezen/geldige sensor blijft de prijsplanning leidend.
- `/api/heat_compare` uitgebreid met diagnosevelden voor sensor, temperatuurgrenzen en warmtevraag.
- Step311 compile-fix voor `EnergyApi.h` blijft behouden.

## v2026.09.18.02 - step311 COMPILE_FIX

- Compilefout in `EnergyApi.h` opgelost: `Arduino.h` wordt nu ingeladen voordat `String` in de functie-declaratie wordt gebruikt.
- Functionaliteit van de nieuwe goedkoopste aaneengesloten ELEC-blokken blijft verder gelijk aan step310.

## v2026.09.18.01 - step310 AUTO_ELEC_CHEAP_CONSECUTIVE_BLOCKS

- Gas vs Elektra uitgebreid met een optionele uitvoering op de goedkoopste aaneengesloten ELEC-blokken.
- Nieuw instelbaar maximum `N`; blokduur volgt automatisch de bestaande uur-/kwartierprijsinstelling.
- Is een ELEC-periode korter dan `N`, dan worden alleen de beschikbare opeenvolgende blokken gebruikt.
- Een GAS-blok wordt nooit toegevoegd om `N` vol te maken.
- Bij langere ELEC-periodes wordt het goedkoopste aaneengesloten venster van maximaal `N` blokken gekozen.
- Wordt GAS tijdens heating goedkoper, dan stopt AUTO_ELEC direct; bij een nieuwe ELEC-periode wordt opnieuw gepland.
- Goedkope nachtelijke blokken worden op dezelfde manier meegenomen.
- Nieuwe functie staat standaard UIT, zodat de bestaande step309-werking ongewijzigd blijft als deze niet wordt ingeschakeld.

## v2026.09.07.01 - step309 HOMEY_MDNS_DISCOVERY

- Bestaande ESPmDNS-laag uitgebreid met `_solarcontroller._tcp` op poort 80 voor Homey ManagerDiscovery.
- Bestaand Solar Controller serienummer (`SC-` + volledige 48-bit ESP32 base MAC) wordt hergebruikt als stabiele discovery-ID; geen tweede ID-systeem toegevoegd.
- mDNS TXT-records toegevoegd: `id`, `model=solar-controller`, `fw`, `name` en `api=1`.
- Een lege apparaatnaam schakelt mDNS niet meer uit: er wordt automatisch een korte fallback-hostname `sc-XXXXXXXXXXXX` gebruikt.
- Een handmatig ingestelde apparaatnaam en de bestaande `http://<naam>.local` toegang blijven ongewijzigd werken.
- Na WiFi `GOT_IP` wordt mDNS vanuit de hoofd-loop opnieuw gepubliceerd, zodat discovery na reconnect of een DHCP-adreswijziging terugkomt.
- Geen functionele wijzigingen aan PWM, P1/meters, Legionella, relais, temperatuurregeling, prijslogica, OTA, Multi Controller, MQTT, Home Assistant, REST/API of collector.

## v2026.08.16.01 - step308 WIFI_RUNTIME_RECOVERY_PHASE_2_4

- WiFi-diagnose toegevoegd, uitsluitend via `/api/system`.
- Runtime disconnect/reconnect tellers in RAM; compacte `wifi_previous_session` diagnose in NVS.
- WiFi power-save in RUN/STA permanent `WIFI_PS_NONE`; Multi Controller zet dit niet meer terug naar `WIFI_PS_MIN_MODEM`.
- Niet-blokkerende runtime `WiFi.reconnect()` met 5s eerste wachttijd en daarna 15/30/60/120s backoff.
- Config-AP gedrag, watchdog, UI, MQTT en overige controllerlogica zijn bewust niet aangepast.

## v2026.08.15.01 - step307 LEGIONELLA_RELAY_UI_SEPARATION
- Legionella-pagina overzichtelijker ingedeeld: relaisinstellingen staan nu in een eigen kaart `Relais`.
- Planning, temperatuur-modus, sensorinstellingen en Legionella-status blijven onder `Planning`.
- Geen functionele wijziging aan de Legionella-run, GPIO18-relaislogica, startvertraging, nalooptijd of handmatige bediening.

## v2026.08.11.01 - step306 LEGIONELLA_RELAY_AUTO_FOLLOW
- Correctie: handmatige relaisacties tijdens een Legionella-run annuleren de automatische relais-eindactie niet meer.
- Als `Relais automatisch inschakelen` aan staat, blijft handmatig AAN/UIT via Home/API/MQTT/Home Assistant tussendoor mogelijk.
- De ingestelde automatische inschakeling blijft echter actief en het relais wordt bij het einde van de Legionella-run na de ingestelde nalooptijd altijd UIT geschakeld.
- Een handmatige wijziging tijdens de inschakelvertraging annuleert het geplande automatische AAN-moment niet meer.
- Start- en nalooptijd blijven ongewijzigd instelbaar van 0 t/m 60 minuten; overige Solar Controller-logica is niet aangepast.

## v2026.08.10.02 - step305 LEGIONELLA_RELAY_START_DELAY
- Instelbare inschakelvertraging voor het automatische Legionella-relais toegevoegd: 0 t/m 60 minuten.
- Bij 0 minuten schakelt GPIO18 direct in zoals in step304.
- Een handmatige relaisactie via Home/API/MQTT/Home Assistant tijdens de wachttijd annuleert de automatische inschakeling voor die run.
- Stopt de Legionella-run vóór het verstrijken van de inschakelvertraging, dan wordt het relais niet meer ingeschakeld en start er geen nalooptijd.
- Bestaande nalooptijd, handmatige override en overige Solar Controller-logica zijn niet gewijzigd.

## v2026.08.10.01 - step304 LEGIONELLA_RELAY_AUTO
- Bestaande relaisuitgang GPIO18 kan optioneel automatisch inschakelen zodra een Legionella-run start.
- Nieuwe Legionella-instelling `Relais automatisch inschakelen`; standaard UIT zodat bestaande installaties ongewijzigd blijven.
- Instelbare relais-nalooptijd van 0 t/m 60 minuten na het stoppen van de Legionella-run.
- Handmatige relaisbediening via dashboard, API/MQTT en Home Assistant blijft altijd mogelijk en heeft voorrang op de automatische Legionella-aansturing.
- Bestaande Legionella-verwarming, relais-hardwareconfiguratie en overige regeling zijn niet gewijzigd.

## v2026.07.27.01 - step303 AUTO_ELEC_PRICE_FAILSAFE_RECOVERY
- GitHub issue #13 opgelost: ontbrekende gas- of elektraprijzen worden niet meer behandeld alsof ELEC goedkoper is.
- Nieuwe geldigheidsstatus voor de gas/elektra-vergelijking: `gas`, `elec` of `unknown`.
- `Voer ELEC-advies uit` activeert maximaal verwarmen alleen bij een geldige actuele vergelijking én werkelijk goedkoper elektrisch verwarmen.
- Bij ontbrekende of verouderde prijsdata blijft AUTO_ELEC uit en gaat de normale zonne-overschotregeling verder.
- Gasprijs-download probeert na een mislukking automatisch iedere 60 seconden opnieuw; na een geslaagde download geldt weer het normale interval van 3 uur.
- Herstel start direct opnieuw zodra wifi en geldige tijd terug beschikbaar zijn.
- Voor automatische regeling wordt alleen de actuele gasdag gebruikt; de bestaande fallback blijft uitsluitend voor grafiek/weergave behouden.
- Multi Controller gebruikt nu dezelfde centrale fail-safe AUTO_ELEC-controle en kan de beveiliging niet meer omzeilen.
- Dashboard toont `ONBEKEND` en `-` zolang een volledige prijsvergelijking niet mogelijk is.
- Geen functionele wijziging aan Youless, HomeWizard, Smart Gateways, Force Heat, Legionella, Price Boost of fasebewaking.

## v2026.05.30.01 - step302 SMARTGATEWAYS_BELGIUM_POWER_SCALE
- Smart Gateways `gateway_model` wordt nu gelezen in de bestaande Smart Gateways reader.
- Voor `gateway_model: DSMR-BELGIUM` wordt `PowerDeliveredNetto` omgerekend van kW naar watt.
- Voor de bestaande werkende NL/Connectix Smart Gateways variant blijft `PowerDeliveredNetto` ongewijzigd zoals in step301.
- Geen wijzigingen aan Youless, HomeWizard, fasebeveiliging, PWM-regeling, Force Heat, Legionella of UI-logica.

## v2026.05.10.01 - step301 HA_MQTT_DISCOVERY_CLEANUP
- Settings > MQTT heeft nu een knop `HA Discovery opschonen`.
- De knop meldt alle bekende retained Home Assistant MQTT Discovery-configs van deze controller af en meldt daarna alleen de actuele geldige entiteiten opnieuw aan.
- Oude Multi Controller slot-entiteiten, inclusief legacy slot 4 t/m 8, worden meegenomen in de cleanup.
- Bij het uitzetten van `MQTT inschakelen` of `MQTT Discovery` meldt de controller HA Discovery eerst netjes af voordat de instellingen worden opgeslagen en de controller reboot.
- Chip-id gebaseerde HA-identiteit en retained discovery blijven verder ongewijzigd.

## v2026.04.29.01 - step300 SUN_SCHEDULE_OFF
- Energy strategy: vierde schema-optie `Uit (zonneregeling uit)` toegevoegd.
- `Uit` blokkeert alleen NORMAL/zonne-overschot; Force heat, Legionella, Prijs/Boost en ELEC-advies blijven werken.
- MQTT/Home Assistant publiceert en accepteert nu ook `UIT` voor `sun_sched_label` / `sun_s_mode=3`.
- Dashboard toont apart `Zonneregeling uit` in plaats van `Wacht op tijdvenster`.

## v2026.04.27.01 - step299 DASHBOARD_LABELS
- Dashboard toont gebruikersvriendelijke labels voor enkele live-modussen zoals `NORMAL_BLOCKED`, zonder de onderliggende API/MQTT/Home Assistant/Homey waarden te wijzigen.
- `RUN`, `CONFIG`, `IDLE`, `RUNNING`, `STEP` en de bestaande status-contracten blijven ongewijzigd.
- Dashboardtekst `Overschot` hernoemd naar `Regeloverschot` om duidelijk te maken dat dit de regelwaarde is, niet puur de actuele teruglevering.

## v2026.04.26.06 - step298 SETTINGS_HA_STATE_SYNC
- Settings-save publiceert na opslaan nu alle relevante retained MQTT state topics opnieuw.
- Home Assistant switches/numbers/selects blijven daardoor direct synchroon wanneer waarden via de Solar Controller Settings worden aangepast.
- Geen wijzigingen aan MQTT topicnamen, payloads, API-contracten of regeling.

## v2026.04.26.05 - step297 INO_COMMENT_CLEANUP
- Oude lege `moved to ...` commentblokken en no-op sectiekoppen uit de hoofd-INO verwijderd.
- Geen functionele wijzigingen aan API, Home Assistant discovery, MQTT topics/payloads of regeling.

## v2026.04.26.04 - step296 MQTT_TUNING_MODULE_SPLIT
- MQTT tuning setters verplaatst uit de hoofd-INO naar `src/MqttTuning.cpp`.
- Hoofd-INO verder verkleind zonder wijzigingen aan tuning topics, payloads of API-contracten.

## v2026.04.26.03 - step295 MQTT_HA_MODULE_SPLIT
- MQTT retained state publish-code verplaatst uit de hoofd-INO naar `src/MqttPublish.cpp`.
- Home Assistant MQTT Discovery verplaatst uit de hoofd-INO naar `src/HomeAssistantDiscovery.cpp`.
- Hoofd-INO verder verkleind zonder bewuste wijzigingen aan bestaande MQTT topics, HA discovery velden of API-contracten.

## v2026.04.26.02 - step294 SETTINGS_ROUTES_COMPILE_FIX
- Compile-fix: `sysPublishEnabled`, `sysPublishIntervalSec` en `statusPublishIntervalSec` gedeeld via `app_globals.h`, zodat `SettingsRoutes.cpp` na de module-split kan compileren.
- Firmwareversie verhoogd naar `v2026.04.26.02`.

## v2026.04.26.01 - step293 INO_REFACTOR_MODULE_SPLIT
- Hoofd-INO verkleind door dashboard, settings, control/legionella, energy API, webhelpers, statuslabels en MQTT-parsers naar `src` modules te verplaatsen.
- Geen bewuste wijzigingen aan bestaande API-routes, Home Assistant discovery-velden of MQTT topic/payload-contracten.
- Firmwareversie bijgewerkt zodat UI/API deze refactor-release als nieuwe firmware toont.

## v2026.04.25.02 - step292 GAS_GRAPH_LEGACY_VIEW_RESTORE
- Gasgrafiek teruggezet naar de oude schaal/weergave.
- Alleen stroomprijsgrafieken Vandaag/Morgen gebruiken de nieuwe 0-lijn: negatieve prijzen groen onder 0, positieve prijzen blauw boven 0.
- Geen wijziging aan prijsdata, gasdata, regeling, API, MQTT of overige UI.

## v2026.04.25.01 - step291 PRICE_GRAPH_ZERO_LINE_COLORS
- Prijsgrafiek tekent nu rond de 0-lijn: positieve prijzen boven de lijn blauw, negatieve prijzen onder de lijn groen.
- Alleen grafiekweergave aangepast; prijsdata, regeling, API, MQTT en overige UI ongewijzigd gelaten.

## v2026.04.23.03 - step290 MQTT_LEGIONELLA_STATUS_JSON_FIX_PART2
- MQTT `<base>/status` publiceert nu ook `leg_start_hour`, `leg_start_minute` en `leg_output_limit_pct` zodat Home Assistant JSON-template sensoren geen warnings meer geven.

## v2026.04.23.02 - step289 MQTT_LEGIONELLA_STATUS_JSON_FIX
- MQTT `<base>/status` publiceert nu ook `leg_schedule_enabled`, `leg_dow`, `leg_duration_min`, `leg_target_temp_c` en `leg_hold_min`
- Home Assistant MQTT discovery-templates voor legionella matchen hiermee weer met de werkelijk gepubliceerde JSON status
- minimale fix: alleen status JSON/version/changelog aangepast; overige regeling ongemoeid gelaten

## v2026.04.23.01 - step288 MQTT_SUN_SCHEDULE_LABEL_FIX
- MQTT state `sun_sched_label` voor Home Assistant select nu gelijkgetrokken met de discovery-opties: `ALWAYS`, `HANDMATIG`, `CHEAPEST DAYLIGHT`
- logspam opgelost waarbij HA `CHEAPEST_DAYLIGHT` als ongeldige optie zag voor `select.solar_controller_solar_controller_zonregeling_schema_normal`
- minimale fix: alleen labelmapping/version/changelog aangepast; overige regeling ongemoeid gelaten

## v2026.04.17.07 - step287 TEMPERATURE_GATE_SURPLUS_ONLY
- temperatuurvrijgave blokkeert nu alleen nog de normale regeling / zonne-overschot en niet meer force heat, legionella, goedkope prijs of negatieve prijs
- lokale runtime en master/slave groepsmodel negeren tempblokkering nu bewust in prio-scenario's; safety-limieten blijven wel leidend
- netwerkcontrollers kunnen in prio dus weer normaal meedoen, terwijl temperatuurvrijgave voor normale surplusverdeling actief blijft

## v2026.04.17.07 - step287 TEMPERATURE_GATE_MASTER_NETWORK_UI_FIX
- master toont in de Control-tab geen lokale temperatuursensor-keuze meer voor netwerkcontrollers/slaves
- temperatuurvrijgave voor netwerkcontrollers blijft lokaal op de slave beoordeeld en wordt op de master alleen informatief vermeld
- hidden/stale master-tempconfig voor netwerkcontrollers wordt genegeerd in runtime en summary, zodat de UI/logica weer klopt met het ontwerp

## v2026.04.17.05 - step285 TEMPERATURE_GATE_DOCS_TEST_MATRIX
- testmatrix toegevoegd voor standalone, master, slave en master+slave scenario
- documentatie aangevuld; code uit step284 functioneel ongewijzigd

## v2026.04.17.04 - step284 TEMPERATURE_GATE_CONTROL_UI
- Control-tab uitgebreid met accordion voor temperatuurvrijgave per controller
- nieuwe save-handler `/control/save_temp_gate` toegevoegd
- status, sensorselectie, stop/starttemperatuur en vaste GPIO25-info zichtbaar in de UI

## v2026.04.17.03 - step283 TEMPERATURE_GATE_RUNTIME_INTEGRATION
- temperatuurvrijgave actief gekoppeld aan standalone PWM-aansturing
- lokale en remote controllers vallen nu uit de planner/verdeling wanneer temperatuurvrijgave blokkeert
- peer compact status uitgebreid met temp-vrijgave/beschikbaarheidsvelden voor master-slave

## v2026.04.17.02 - step282 TEMPERATURE_GATE_CONFIG_RUNTIME
- temperatuurvrijgave-config per controller toegevoegd met persistence in Preferences
- runtime/hysterese toegevoegd op basis van DS18B20-adressen
- nog geen actieve regeling/UI-integratie in deze stap

## v2026.04.17.01 - step281 TEMPERATURE_GATE_FOUNDATION
- stap 1 van temperatuurvrijgave per controller uitgevoerd: functionele basis nu expliciet vastgelegd zonder bestaand regelgedrag te wijzigen
- nieuwe modulebasis `src/ControllerTemperatureGate.*` toegevoegd zodat config/runtime-logica straks netjes buiten de hoofd-INO en buiten de bestaande Multi Controller-bestanden verder kan groeien
- nieuwe ontwerpdocumentatie toegevoegd voor de functie `Temperatuurvrijgave controller`, inclusief bevestiging dat controller 1 lokaal altijd GPIO25 blijft en dat temperatuurvrijgave per controller werkt

## v2026.04.15.11 - step280 FINAL_TEST_MATRIX_AND_HANDOFF
- afrondende projectdocumentatie toegevoegd voor de nieuwe TCP master/slave architectuur, inclusief hardwaretestmatrix en acceptatiecriteria
- README/STRUCTURE bijgewerkt zodat `MultiControllerTcpLink` zichtbaar onderdeel is van de firmware-opbouw
- geen extra logische codewijziging meer in deze stap; focus op overdraagbaarheid en gecontroleerd testen op echte hardware

## v2026.04.15.11 - step280 HTTP_REALTIME_PATH_RETIRED
- oude HTTP polling/writeback paden nu expliciet buiten gebruik gezet voor realtime master/slave control zodat ze niet per ongeluk nog mee gaan sturen
- beheer/status endpoints blijven bestaan, maar de code markeert nu duidelijk dat realtime control via TCP loopt
- dit ruimt de architectuur op zonder nuttige beheer-API's weg te gooien

## v2026.04.15.11 - step280 TCP_SPEED_TUNING
- TCP-control writepad verder versneld: onnodige `flush()` verwijderd omdat `setNoDelay(true)` al actief is en flush juist extra blokkeren kan geven
- heartbeat/ack timing iets aangescherpt zodat status en verse master-targets sneller rondgaan zonder terug te vallen op zware polling
- deze stap pakt pure transportefficiëntie aan binnen de nieuwe TCP-architectuur

## v2026.04.15.11 - step280 TCP_DIAGNOSTICS_AND_UI
- UI en telemetrie uitgebreid met TCP-control info: realtime actief, poort, link-leeftijd, RTT en reconnect-tellers
- oude HTTP-gecentreerde statusregels in Multi Controller UI vervangen door TCP-control taal zodat diagnose nu aansluit op de nieuwe architectuur
- hiermee wordt direct zichtbaar waarom een slave wel of niet echt in de groep mee draait

## v2026.04.15.11 - step280 SAFETY_CONTRACT_HARDENED
- bij verlies van de TCP master-link wist de slave zijn remote targets nu direct en valt gecontroleerd terug in plaats van ze passief te laten verouderen
- reconnect dwingt direct een verse target-stroom af doordat de master zijn laatste target-cache per peer wist bij disconnect
- safety-contract verder verhard: link kwijt = geen oud master-commando meer blijven vasthouden

## v2026.04.15.11 - step280 SLAVE_STRATEGY_ISOLATION
- slave laat zijn eigen lokale groepsvraag en planner nu niet meer meepraten tegen de master; netwerk-slave wacht alleen op master-targets of draait lokale override
- `mcRequestedGroupPercent` en plannerdoorloop gescheiden zodat follower-instellingen het mastergedrag niet meer kunnen beïnvloeden
- hiermee wordt het contract verder verhard: master bepaalt strategie, slave voert uit en clamp alleen lokaal op safety/override

## v2026.04.15.11 - step280 FAILSAFE_RECONNECT_HARDENING
- fail-safe/reconnect aangescherpt: master telt een slave niet meer als bruikbaar mee zodra de TCP-link wegvalt of te oud wordt
- wijziging van Multi Controller-instellingen reset nu ook direct de TCP-linkstatus zodat nieuwe IP/rol/slotconfig schoon herstart
- telemetrie/control-source bijgewerkt richting TCP zodat diagnose van master/slave gedrag duidelijker wordt

## v2026.04.15.11 - step280 TCP_REALTIME_SWITCH
- coordinator schakelt netwerk-master/slave nu om naar de nieuwe persistente TCP-control link voor realtime besturing
- remote target TTL, servicetick en stale/offline timings aangescherpt zodat netwerk-slots sneller uit de groep vallen en sneller weer meekomen
- oude HTTP endpoints blijven bestaan voor beheer/status, maar niet meer als primair realtime-control pad

## v2026.04.15.11 - step280 TCP_LINK_FOUNDATION
- nieuwe module `MultiControllerTcpLink` toegevoegd met een compact binair control/status frame voor master-slave verkeer
- persistente TCP-client/server basis voorbereid inclusief reconnect-tellers, RTT-meting, heartbeat-velden en slave statusopbouw
- nog niet leidend gemaakt in de coordinator; de volgende stap schakelt de realtime besturing over op deze nieuwe transportlaag

## v2026.04.15.11 - step280 SLAVE_CONTRACT_FOUNDATION
- stap 3 gestart: slave-contract verankerd als actuator + lokale safety clamp; ontwerpdocumentatie uitgebreid voor de TCP-richting
- voorbereidende modulebestanden toegevoegd voor de nieuwe persistente TCP-control link zonder de bestaande werkende standalone/lokale multi logica te raken
- nog geen functionele transportwissel; deze stap houdt de basis compile-veilig en maakt de volgende stap klein en gericht

## v2026.04.15.11 - step280 MASTER_SLAVE_REDESIGN_BASELINE

- stap 1+2 van het nieuwe master/slave-traject uitgevoerd: de huidige step269-netwerklaag diep vastgelegd en de definitieve voorkeursarchitectuur zwart-op-wit in de firmwaredocumentatie gezet
- nieuw document `docs/MULTI_CONTROLLER_MASTER_SLAVE_REDESIGN.md` toegevoegd met: huidige bottlenecks, wat behouden moet blijven, wat de slave nog wel/niet mag doen, en het doelmodel met persistente TCP control link + compacte snapshots
- huidige master/slave-codepaden expliciet beoordeeld op traagheid en instabiliteit: HTTP/JSON per actie, 2s poll/writeback, 900ms blocking timeout, 15s remote TTL en dubbele control-richting (master push + slave poll)
- geen functionele codewijziging in deze stap; standalone en lokale multi bewust ongemoeid gelaten zodat de goede basis bevroren blijft voor de volgende implementatiestappen

## v2026.04.13.01 - step269 VERSION_DATE_RULE_FIX

- Correctie van versie-/datumregels naar 13 april 2026
- Geen inhoudelijke codewijziging ten opzichte van step268
- status/telemetry opgeschoond rond het nieuwe leidende safety-principe: per slot en per groep worden nu `requested`, `allowed` en `assigned/applied` duidelijker gepubliceerd
- compacte peer-status levert nu ook `allowed_pct` en `mc_group_pwm_allowed_pct`, zodat master/groupmodel netwerkdeelnemers beter kan tonen zonder terug te vallen op ruwe requested targets
- group model gebruikt voor netwerkdeelnemers nu waar mogelijk de veilige `allowed`-target in plaats van blind de requested target
- bewust licht gehouden: geen extra meterreads, geen extra netwerkcalls en geen nieuwe plannerlaag; alleen status/telemetrie/cleanup voor consistentere debugging en UI

## v2026.04.12.20 - step267 NETWORK_GUARD_CLEANUP
- Multi Controller network cleanup: master phase guard is now a light remote writeback gate instead of a second aggressive scaler over all participants.
- In network master mode the master now only blocks extra remote ramp-up on a phase that is near its configured limit; active downward corrections stay local on each ESP.
- If master phase data is stale or invalid, remote targets are now frozen to the current assigned level instead of being forced to 0%.
- This reduces overlapping planner/master/slave phase-guard layers and keeps the fast local control path lighter.

## v2026.04.12.19 - step266 LOCAL_MULTI_ALLOWED_SYNC
- Lokale Multi Controller-slots houden nu `requested / allowed / applied` beter gelijk door een centrale runtime-slottoepassing te gebruiken.
- Voor lokale multi-PWM wordt de zichtbare lokale target nu vastgehouden op de veilige toegestane waarde zodra fasebeveiliging of slotlimieten ingrijpen.
- Lokale groepsmodel-targets gebruiken nu de veilige `allowed` waarde, zodat lokale master-slots niet blijven tonen/plannen alsof er nog hoger wordt gevraagd terwijl de uitgang al is begrensd.

## v2026.04.12.18 - step265

- standalone prio / force / boost begrenst nu eerst het gevraagde target op een lichte `PhaseBudget`-allowed waarde vóór soft-start, zodat fase/loadbalancing ook in prioriteitsmodi leidend blijft
- prioriteits-soft-start gebruikt nu optioneel de laatst veilige toegepaste PWM als herankerpunt, zodat de ramp niet blijft doorlopen vanaf een oude interne startwaarde wanneer safety al heeft ingegrepen
- alleen het standalone prioriteitspad aangepast; Multi Controller planner/runtime en netwerk-master/slave zijn in deze stap bewust nog niet gewijzigd
- geen extra meter- of netwerkreads toegevoegd; de wijziging gebruikt alleen bestaande snapshotdata en lichte berekening

## v2026.04.12.17 - step264

- standalone zonne-overschot gebruikt nu al vóór de bestaande phase guard een lichte `PhaseBudget`-allowed cap, zodat de veilige fase-/loadbalancing-grens de PWM-opbouw eerder begrenst
- toegevoegd in `src/PhaseBudget.h/.cpp`: helper om uit actuele fase-stroom, geschatte eigen boilerstroom en ingestelde fasegrens een maximaal toegestane standalone PWM te berekenen
- `src/PwmOutput.cpp` begrenst dit allowed target alleen voor standalone `MC_SCENARIO_SURPLUS`; prio en Multi Controller zijn in deze stap bewust nog niet aangepast
- de wijziging gebruikt alleen de al ververste fase-snapshot uit step263 en voegt geen extra meter- of netwerkreads toe, zodat de ESP snel blijft

## v2026.04.12.16 - step263

- basis gelegd voor de nieuwe fase/loadbalancing-fix met een lichte centrale `PhaseBudget` module (`src/PhaseBudget.h/.cpp`)
- de hoofd poll-loop ververst fasewaarden nu vóór de regelbeslissingen, zodat prio, zonne-overschot, standalone en Multi Controller in dezelfde poll met verse fase-info werken
- bestaande fase-status en `updatePhaseGuardDecision()` worden nu vanuit één centrale refresh bijgewerkt in plaats van pas achteraf aan het einde van de poll
- Smart Gateways vermijdt nu onnodige dubbele fase-reads vlak na een verse snapshot, zodat de ESP vlotter blijft
- bewust nog geen wijziging aan requested/allowed/applied logica; dit is stap 1 van de structurele fix

## v2026.04.12.15 - step262

- fix: in Multi Controller master-modus gebruiken lokale PWM-slots nu weer zachte opstart bij prioriteitsscenario's zoals Force Heat en Priority Heat
- opgelost in `src/MultiControllerRuntime.cpp` door per lokaal master-slot dezelfde soft-start-ramp toe te passen als al voor remote slave-targets werd gebruikt
- geen extra opschoonverwijderingen in deze stap; alleen gerichte bugfix in het actieve runtime-pad

## v2026.04.12.14 - step261
- Multi Controller toggle-uit + opslaan gefixt: in de multi-sectie betekent een niet-aangevinkte mc_en-checkbox nu echt "uit", zodat de controller na opslaan naar standalone lokaal terugvalt in plaats van direct weer terug te springen naar master/slave.

- Opschoonstap A uitgevoerd: duidelijk ongebruikte helperfuncties en wrappers verwijderd uit de hoofd-ino, Multi Controller-modules, MQTT helperlaag en relaymodule.
- Verwijderd zijn alleen functies/declaraties zonder actieve aanroep in de huidige codepaden, zoals oude prioriteits-soft-start/hard-cap wrappers, ongebruikte MQTT/peer wrappers en kleine resthelpers.
- Gedrag van standalone, Multi Controller, MQTT discovery en UI bewust ongemoeid gelaten; dit is een code-opruimstap zonder bedoelde functionele wijziging.

## v2026.04.12.12 - step259
- Multi Controller settings-UI gebruikt nu een echte aan/uit-toggle: uit = standalone lokaal, aan = Multi Controller actief
- Bij uitschakelen worden de Multi Controller-instellingen verborgen; bij inschakelen komt automatisch de laatst gekozen rol (master/slave) terug
- Laatst gekozen Multi Controller-rol wordt nu apart onthouden zodat uitschakelen niet meer terugvalt naar een vergeten standalone-keuze
- Multi Controller-config validatie wordt niet meer onnodig afgedwongen terwijl de functie uit staat

## v2026.04.12.11 - step258
- MQTT/HA fix: kerntelemetrie (`Boiler PWM`, `Netvermogen`, `Overschot`, `Fout`, `Legionella temp`, `WiFi RSSI`, `Uptime`) krijgt nu eigen lichte `live/.../state` topics met dezelfde discovery object ids en namen
- HA discovery voor die bestaande sensoren blijft backward compatible, maar gebruikt voortaan de lichte losse topics in plaats van alleen `value_json` uit `<base>/status`
- `<base>/status` in Multi Controller-modus afgeslankt door de zware `mc_peer_outputs` en `mc_local_pwm` arrays uit MQTT-status te halen; de aparte `mc/...` topics blijven bestaan

## v2026.04.12.10 - step257
- Multi Controller fasebeveiliging omgezet naar het besproken model:
  - standalone blijft 1 lokale fasekeuze
  - master kan nu ook netwerk-controllers aan een fase koppelen
  - ampèrelimieten worden nu duidelijk per fase (L1/L2/L3) ingesteld
- Master-groepsplanner begrenst nu ook netwerkdeelnemers op basis van fasebelasting op de mastermeter
- Slave houdt in netwerk-volgmodus een lokale harde noodrem op zijn eigen fase, zonder een tweede groepsplanner te worden
- Multi Controller UI verduidelijkt dat de master leidt en de slave alleen lokaal noodbeveiligt

## v2026.04.12.10 / step257

- Multi Controller bugfix master/slave Force Heat: in netwerk-mastermodus past de master zijn eigen lokale planner-targets nu niet meer alleen bij `SURPLUS` toe, maar ook bij groepsscenario's zoals `FORCE_HEAT` en `PRIORITY_HEAT`.
- Daardoor volgt de lokale master-output nu hetzelfde groepsplannerpad als de netwerkdeelnemers, zodat lokaal en remote bij force/prioriteitsmodi weer gelijk gedrag vertonen.
- Minimale gerichte fix: standalone-regeling, peer-HTTP en de rest van het versnellingsplan zijn ongemoeid gelaten.

## v2026.04.12.08 / step255

- Multi Controller UI-bugfix: bij het omschakelen van controller 2/3 naar `Netwerk-controller` wordt het IP-veld nu direct vrijgegeven zonder eerst op te slaan of de pagina te herladen.
- De settings-UI schakelt nu live tussen netwerk-IP en lokale PWM-pin, zodat `Netwerk` meteen het IP-veld toont en `Lokaal` meteen de GPIO-keuze terugzet.
- Alleen de Multi Controller settings-UI aangepast; standalone-regeling, planner en peerlogica ongemoeid gelaten.

## v2026.04.12.07 / step254

- Multi Controller versnellingsplan stap 7 uitgevoerd: externe bereikbaarheid in Multi Controller-modus verder verbeterd zonder de standalone-modus aan te raken.
- `loop()` bedient de webserver nu ook extra rondom de Multi Controller-pass en na overige periodieke taken, zodat UI en externe requests minder stroperig aanvoelen terwijl peers actief zijn.
- Peer-HTTP voert nu ook expliciete cooperative yields rond blokkerende GET/POST-calls uit, zodat de ESP/WiFi-stack sneller lucht krijgt tijdens netwerkwerk.
- De dashboard live-route `/api/live` stuurt voor Multi Controller-slots alleen nog de velden die de live-chips echt gebruiken (`slot`, `name`, `duty_percent`), waardoor minder JSON, parsing en netwerkbelasting ontstaat bij open dashboard.

## v2026.04.12.06 / step253

- Multi Controller versnellingsplan stap 6: groepsplanner vereenvoudigd voor de nieuwe randvoorwaarden met netwerk alleen achteraan.
- Master-planner telt netwerk-slots nu alleen nog mee wanneer de peer ook echt bruikbaar is voor writeback/status; een geldig IP alleen is niet meer genoeg.
- Vrijgave van volgende deelnemers wacht niet meer op een extra bevestigde peerstatus ná iedere writeback; de planner gebruikt de laatst bruikbare cached peerstatus/groepsmodelstatus.
- Houdt de opregel-/terugregelvolgorde overeind, maar haalt onnodig wachten uit de netwerk-keten.

## v2026.04.12.06 (step253)
- Multi Controller versnellingsplan stap 5: nieuwe compacte interne peerstatus-route `GET /api/mc/peer_status` toegevoegd voor master/slave-uitwisseling.
- Peer-poll leest nu niet langer `/api/status_light`, maar alleen nog de compacte Multi Controller-status met de gegevens die de planner echt nodig heeft.
- De compacte peerstatus bevat alleen Multi Controller-relevante velden en per output o.a. gevraagde/toegewezen PWM, blokkering en blokkade-reden.
- Standalone-regeling opnieuw ongemoeid gelaten.

## v2026.04.12.04 (step251)

- Multi Controller versnellingsplan stap 4 uitgevoerd: peer-poll gebruikt nu nog maar **één** lichte HTTP-call naar `/api/status_light`; de extra `/api/ping`-ronde is uit de peer-flow gehaald.
- Peer HTTP timeout bewust sterk verlaagd van **2500 ms** naar **900 ms**, zodat een haperende peer de hoofdloop veel korter ophoudt.
- Identieke remote target-payloads worden niet meer steeds opnieuw gepusht; dezelfde payload wordt nu pas na een ruimere refresh opnieuw verstuurd om de remote TTL gezond te houden.
- Na een succesvolle target-push wordt een statuspoll nog wel snel ingepland, maar niet meer in exact dezelfde service-tik geforceerd.
- Multi Controller UI toont bij netwerk-slots nu alleen nog de relevante **status HTTP** code in plaats van oude ping/status dubbeltelling.

## v2026.04.12.03 (step250)

- Multi Controller versnellingsplan stap 3 uitgevoerd: de snelle Multi Controller-pass draait nu eerst lokaal door voor coordinatorstatus, groepsmodel en planner, zonder direct te wachten op blokkerende peer-HTTP.
- Nieuwe tragere netwerkservice toegevoegd: per service-tik wordt hooguit één peer-actie uitgevoerd (poll of target-writeback), zodat de hoofdloop niet meer bij elke iteratie aan netwerk-I/O hangt.
- Failsafe/peer-housekeeping draait nu los van de snelle pass op een eigen kort interval en wordt na echte netwerkactiviteit direct nog eens bijgewerkt, zodat offline/TTL-terugval wel actueel blijft zonder de snelle lus te verzwaren.
- Peer-writeback helper opgeschoond zodat hij een echte actie terugmeldt aan de scheduler; daardoor kan de nieuwe netwerkservice writes en polls gecontroleerd afwisselen.

## v2026.04.12.02 (step249)

- Multi Controller versnellingsplan stap 2: netwerk-controllers mogen nu alleen nog op de laatste actieve positie(s) staan. Opslaan van combinaties zoals lokaal → netwerk → lokaal wordt geblokkeerd en de bestaande werkende config blijft dan behouden.
- Multi Controller UI toont nu expliciet deze nieuwe volgorderegel in de instellingen.

- Multi Controller versnellingsplan stap 1 uitgevoerd: het totaal aantal controllers is nu bewust teruggebracht van 4 naar maximaal 3 (controller 1 + maximaal 2 extra controllers).
- `MC_MAX_SLOTS` en alle actieve slot-arrays/clamps zijn daarop aangepast, zodat oude configuraties en invoer boven 3 veilig naar 3 worden begrensd.
- Multi Controller UI toont nu alleen controller 1 t/m 3 en gebruikt overal grenzen van 1..3 voor groepsgrootte en op/afregelvolgorde.
- Controller 4 is uit de actieve Multi Controller-config/defaults verwijderd, zodat planner, status en telemetrie niet langer een vierde slot meeslepen.

## v2026.04.11.23 (step247)
- Multi Controller netwerkvrijgave verder aangescherpt: een master pusht nu niet steeds opnieuw exact dezelfde peer-targets zolang nog geen verse statusbevestiging is teruggekomen. Daardoor kan een netwerkcontroller die vóór een lokale controller staat zijn vrijgavegrens eerst echt bevestigen, in plaats van dat de lokale controller blijft wachten door een steeds vernieuwde write-timestamp.
- Na een succesvolle peer-target writeback wordt direct een nieuwe peerstatus-poll ingepland, zodat de master sneller bevestigde netwerk-PWM terugkrijgt voor de vrijgavelogica.
- Writeback-interval gelijkgetrokken aan het poll-interval om de netwerkvolgorde stabieler te maken.

## v2026.04.11.22 (step246)
- Multi Controller volgorde fix: **Volgende mee vanaf PWM %** is nu hard afgedwongen voor zowel lokale als netwerkcontrollers.
- Een volgende controller wordt nu pas vrijgegeven als de vorige controller de ingestelde vrijgavegrens **echt gehaald heeft**.
- Eerder doorschakelen mag alleen nog wanneer de vorige controller **bevestigd** op een echte harde limiet vastzit, zoals **ingestelde max PWM** of **beveiliging/fase-limiet**.
- Generiek `blocked` of `geen headroom` zonder bevestigde max/safety-reason geeft de volgende controller dus niet meer automatisch vrij.

## v2026.04.11.20 (step244)
- Multi Controller netwerkvolgorde fix: **Volgende mee vanaf PWM %** gebruikt op de master nu voor netwerkcontrollers alleen nog een **verse, bevestigde slave-terugmelding na de laatste master-writeback**.
- Daardoor mag een volgende lokale controller niet meer alvast meelopen op basis van oude netwerkstatus terwijl de netwerkcontroller de vrijgavegrens intussen niet meer haalt.
- Master groepsmodel toont voor netwerkcontrollers nu waar beschikbaar de **output-specifieke toegepaste/requested PWM, block/headroom en block-reason** van de slave-output in plaats van alleen de grove peer-groepwaarde.
- Netwerkrespons iets sneller gemaakt voor strakkere volgorde: peer poll interval verlaagd naar **2000 ms** en target writeback interval naar **750 ms**.

## v2026.04.11.19 (step243)
- Multi Controller / slave: nieuwe optie **Lokale legionella mag master overrulen** toegevoegd voor slave-modus
- legionella: slave kan nu zijn bestaande lokale legionella-programma autonoom draaien op basis van eigen sensoren en 7-dagenlogica wanneer die override expliciet is toegestaan
- legionella UI: onder **Run** wordt nu zichtbaar wanneer **Master override actief: Legionella** is
- slave-beveiliging: zonder expliciete override blijft de master leidend en start de slave geen lokale legionella-run

## v2026.04.11.18 (step242)

- dashboard: bovenin Live status staat nu een duidelijke badge met de actieve Multi Controller-rol: Standalone, Master of Slave
- UI: de rolbadge wordt server-side direct goed getoond en daarna live bijgewerkt via `/api/status_light`

- dashboard fix: de actieve Multi Controller chips op het dashboard tonen nu ook netwerk-controllers op de master
- dashboard fix: controller 1 wordt niet meer dubbel getoond in de extra Multi Controller chips, omdat die al via de bestaande hoofd-PWM/UI zichtbaar is
- dashboard fix: in slave-modus blijft de extra chiprij daardoor leeg zolang er geen extra lokale controllers naast controller 1 actief zijn


## v2026.04.11.15 (step239)
- Multi Controller fix: NORMAL surplus in master/slave gebruikt nu een directe closed-loop regeling op P1 richting `targetExportW`.
- De master rekent bij zonne-overschot niet meer eerst een absolute groeps-PWM uit `targetExportW / maxBoilerPowerW`.
- In plaats daarvan verhoogt of verlaagt de master de actuele groeps-output nu stap voor stap op basis van de P1-fout en de bestaande regeltuning (`deadband`, `stepFactor`, `max step`).
- Alleen veiligheidslagen zoals fasebeveiliging en ingestelde PWM-limieten mogen daarna nog begrenzen.
- Multi Controller UI-tekst verduidelijkt van `Totale groeps-PWM gevraagd` naar `Totale groeps-output doel`.

## v2026.04.11.14 (step238)
- Multi Controller fix: in netwerk-slave-modus wordt de lokale per-controller phase-guard niet meer toegepast.
- De slave reset daarbij zijn lokale phase-cap-state, zodat hij een master-target niet meer onterecht lokaal op bijvoorbeeld 40% vasthoudt.
- Fasebewaking en groepsverdeling blijven in slave-modus nu leidend bij de master.

## v2026.04.11.13 (step237)

- Multi Controller opgeschoond: oude coordinator-kandidaat/restcode verwijderd; master/slave-rol is nu de enige leidende netwerklogica.
- Oude apply_step scripts uit eerdere tussenstappen verwijderd om de release-map schoon te maken.
- Master-slave Multi Controller stap 10: status en telemetry opgeschoond voor de nieuwe master-slave architectuur
- nieuwe rolgerichte telemetry toegevoegd: `mc_role`, `mc_control_source`, master netwerk-slot statusvelden en slave master-link statusvelden
- bestaande legacy status_light velden blijven nog aanwezig voor compatibiliteit met de huidige peer/uitleescode

## v2026.04.11.11 (step235)
- Multi Controller UI opgeschoond voor het nieuwe master-slave model
- master toont nu eenvoudige netwerk-slot en groepsplannerinformatie zonder oude coordinator/peer-terminologie als kern van de regeling
- slave toont nu vooral master-link en remote target-control status in plaats van oude peer/coordinator-details
- netwerk-slots in de UI spreken nu over master/slave en setpoint-push, zodat de schermteksten beter passen bij de nieuwe architectuur

## v2026.04.11.10 (step234)
- Master-slave Multi Controller stap 8: oude peer/coordinator-restlogica verder buitenspel gezet; de master wacht niet meer op compacte peerstatus of groepsnaam-match om netwerk-slots te plannen en setpoints te pushen, en de slave houdt zijn groepsmodel bewust lokaal.

## v2026.04.11.08 (step232)
- master-slave Multi Controller stap 6: slave volgt in netwerkmodus bij force/prioriteitsscenario's nu alleen nog master-doelen en niet meer zijn eigen lokale interpretatie; force/boost/piority blijven daarmee master-led terwijl lokale standalone werking ongemoeid blijft

## v2026.04.11.07 (step231)
- Multi Controller master-slave stap 5: netwerk-slots op de master tellen nu direct mee als remote deelnemers in het groepsmodel
- planning op de master wacht daardoor niet meer op compacte peer-outputstatus van slaves
- remote target-writeback bouwt nu op de master-slotconfig in plaats van op wederzijdse peer-planning

## v2026.04.11.06 (step230)
- Master-slave Multi Controller stap 4: eenvoudige master→slave protocolbasis gelegd
- master is nu altijd leidend in master-modus en pusht setpoints naar netwerk-slots zonder coordinator-verkiezing
- slave accepteert remote targets alleen nog van het geconfigureerde master-IP
- master-push is minder afhankelijk van peer-health; heartbeat/status_light blijft alleen lichte terugmelding

## v2026.04.11.05 (step229)
- master-slave Multi Controller stap 3: slave-modus vastgezet op controller 1 lokaal + controller 2 als master-link
- slave plant niet meer zelf in de Multi Controller-loop en wacht op master-doelen
- slave valt niet meer terug op eigen lokale groepsverdeling als er nog geen verse master-targets zijn
- slave-UI vereenvoudigd: vaste 2-controller opzet, vaste master-koppeling, controller 3 verborgen

## v2026.04.11.04 (step228)
- Master-slave Multi Controller stap 2: master-slots vereenvoudigd; controller 2..3 kies je nu per slot als lokaal of netwerk, en de actuele architectuur wordt op de master automatisch uit de slottypes afgeleid
- UI: peer-IP is alleen nog actief voor netwerk-slots; lokale PWM-pin is alleen nog actief voor lokale slots
- Slave-rol wordt in deze tussenstap intern op netwerkbasis vastgezet als voorbereiding op de echte luister-/uitvoermodus in stap 3

## v2026.04.11.03 (step227)

- Multi Controller stap 1 basis voor de nieuwe master/slave-architectuur: nieuwe ESP-rolkeuze `Standalone lokaal / Master / Slave` toegevoegd aan config en UI
- bestaande lokale werking blijft behouden; `Standalone lokaal` zet netwerk-Multi Controller uit zonder bestaande slotconfiguratie weg te gooien
- huidige slotarchitectuur (`lokaal / netwerk / hybride`) blijft in deze tussenstap nog bestaan voor compatibiliteit; verdere master/slave-ombouw volgt in volgende stappen

## v2026.04.11.02 (step226)

- Multi Controller netwerk/hybride: peers blijven bij korte `status_light`-haperingen langer bruikbaar voor cached compacte peerstatus en remote target-writeback
- voorkomt dat followers na een korte peerstatus-misser te snel zonder verse remote targets vallen en daarna terugvallen/pendelen
- groepsmodel en writeback gebruiken nu recente bruikbare peerstatus robuuster in plaats van direct alles te blokkeren op `statusOk=false`


## v2026.04.11.01 - step225
- Multi Controller netwerk/hybride: follower-ESP houdt peer/coordinator nu langer vast via een coordinator-holdtijd op basis van de laatste geldige peerstatus
- korte peer/status-haperingen maken een follower daardoor niet meer direct opnieuw lokale coordinator tijdens NORMAL overschot
- coordinator-keuze gebruikt tijdelijke cached peerstatus zolang die nog binnen de holdtijd geldig is, zodat master/follower minder snel tegen elkaar in gaan regelen

- v2026.04.10.32 / step224
  - Multi Controller netwerk/hybride: peer-ESP's respecteren nu ook de lokale fasebeveiliging softstartduur bij force/prioriteitswarmte; follower target net power grijpt bij NORMAL niet meer in tegen de coordinator.

- v2026.04.10.31 / step223
  - Multi Controller netwerk/hybride: niet-coordinator peers vallen bij NORMAL zonne-overschot niet meer tijdelijk terug op een eigen lokale groepsverdeling; zij wachten nu op verse remote overschotdoelen van de coordinator.

## v2026.04.10.31 (step223)

- Multi Controller netwerk-force/prioriteitswarmte aangepast voor hybride + peer-IP opstelling: toegestane remote deelnemers krijgen nu hun eigen ingestelde slot-maximum in plaats van een verdeelde groeps-PWM
- bestaande lokale werking ongemoeid gelaten; wijziging geldt alleen in de groepsplanner voor netwerk-peers
- lokale veiligheidslagen blijven leidend op iedere ESP afzonderlijk

## v2026.04.10.28 (step220)
- Multi Controller peer-link stabiliteit verbeterd zonder de bestaande architectuur open te breken
- peer HTTP timeout verhoogd van 1200 ms naar 2500 ms
- peer poll-interval verhoogd van 5000 ms naar 7000 ms om minder piekbelasting tussen ESP's te geven
- peer stale/offline-venster verruimd zodat een korte hapering minder snel tot offline leidt
- enkele target-writeback timeout markeert de peer niet meer direct offline; de normale peer-poll beslist dat nu
- offline-status wist nu ook de oude ping/status HTTP-codes, zodat het scherm niet meer tegelijk 200/200 én offline laat zien
- status helper `multiControllerGetActiveLocalPwmCount()` telt nu echt actieve lokale outputs in plaats van blind de effectieve teller door te geven

## v2026.04.10.27 (step219)

- UI polish: in Multi Controller settings, the `Peer IP-adres` field for **Controller 1** is now shown disabled/grayed out
- Controller 1 remains the fixed local output on **GPIO25**; backend logic and persistence stay unchanged
- prevents accidental IP entry on Controller 1 without changing the existing Multi Controller code path

## v2026.04.10.26 / step218
- Gerichte compile-fix voor ontbrekende linker-definities na modulair opsplitsen (temperatuurhelpers, legionella-output, reset reason en app-bridges).

## v2026.04.10.25 (step217)
- Compile-fix na opsplitsing: sunWinDate typeconflict hersteld in HealthMonitor.
- Compile-fix: mcIsValidIpv4 gedeeld gemaakt voor MultiController config-validatie.
- Compile-fix: fwUrlsConfigured en forward declaration voor handleFwUpdateNowUi toegevoegd in FirmwareUpdateManager.
- Compile-fix: mcResetPeerRuntime extern/static conflict opgelost in MultiControllerPeers.

## v2026.04.10.24 / step216
- compile fix: shared `GAS_DAY_START_HOUR` via `src/TimeSchedule.h` so the main `.ino` can still use the gas-day start constant after the TimeSchedule module split

## v2026.04.10.23 - step215
- Maintenance: Multi Controller API/telemetry JSON helpers moved into new module `src/MultiControllerTelemetry.h/.cpp`.
- Moved compact peer output JSON, local PWM JSON and the repeated Multi Controller status payload builders out of the main `.ino` and `src/HealthMonitor.cpp`.
- No intended control-behaviour change; this is a structural split to keep Multi Controller status/API telemetry grouped together.

## v2026.04.10.22 - step214
- Maintenance: internal Multi Controller coordinator/orchestrator loop moved into `src/MultiControllerCoordinator.cpp`.
- `src/MultiController.cpp` now mainly holds shared runtime state and basic helpers, while the peer/coordinator loop lives in its own source file.
- No intended control-behaviour change; this is a structural split to make further Multi Controller maintenance cleaner.

## v2026.04.10.21 - step213
- Multi Controller intern verder opgesplitst met nieuw bestand `src/MultiControllerRuntime.cpp`.
- Uit `src/MultiController.cpp` gehaald: lokale PWM-runtime init/reconfigure, scenario-resolutie, scenario-eligible slot helpers en apply/requested-group-percent logica.
- `src/MultiController.cpp` houdt nu vooral de gedeelde runtime-state en de peer/coordinator-loop.
- Geen bedoelde functiewijziging; dit is een onderhoudsstap om de resterende core van Multi Controller verder te verkleinen.


## v2026.04.10.20 - step212
- Multi Controller intern verder opgesplitst met nieuw bestand `src/MultiControllerGroupModel.cpp`.
- Uit `src/MultiController.cpp` gehaald: groepsmodel-opbouw, reset/sort helpers en scenario-label helper.
- `src/MultiControllerInternal.h` uitgebreid met gedeelde declaraties voor groepsmodel/helpers.
## v2026.04.10.19 (step211)

- onderhoud: verdere interne opsplitsing van `MultiController` met nieuwe module `src/MultiControllerPlanner.cpp`
- planner-/distributielogica uit `src/MultiController.cpp` gehaald: parallel priority targets, ramp-up/down verdeling, groepsplanner en per-controller phase-guard toepassing
- `src/MultiControllerInternal.h` uitgebreid met gedeelde planner-declaraties voor deze interne split
- geen bedoelde functiewijziging; dit is een structuurstap om verdere interne opsplitsing van `MultiController` veiliger en overzichtelijker te maken

## v2026.04.10.18 (step210)

- Multi Controller intern verder opgesplitst met nieuwe module `src/MultiControllerConfig.cpp`.
- Config/persistence/apply-logica uit `src/MultiController.cpp` gehaald: defaults, clamp, load/save en settings-apply.
- Gedeelde interne Multi Controller helpers en pinconstanten gecentraliseerd in `src/MultiControllerInternal.h`.
- Voorbereid op verdere interne opsplitsing zonder bewust regelgedrag te veranderen.

## v2026.04.10.17 (step209)

- internal Multi Controller split: moved the Multi Controller settings/UI builder out of `src/MultiController.cpp` into new file `src/MultiControllerUi.cpp`
- also moved the local UI HTML helpers for this block (`mcHtmlEscape`, `mcSelInt`, `mcAppendYesNoSelect`) together with the settings section builder
- no intended behavior change; this is a structure/maintenance step to keep the main Multi Controller runtime/planning file focused on runtime logic

## v2026.04.10.16 (step208)
- onderhoud: tweede interne opsplitsing van `MultiController` door peer/netwerk-coördinatie te verplaatsen naar nieuwe module `src/MultiControllerPeers.cpp`
- nieuw: `src/MultiControllerInternal.h` uitgebreid met gedeelde peer/network-constanten en interne helper-declaraties voor polling, coordinator-keuze en remote-target writeback
- geen bedoelde functiewijziging; dit is een structuurstap om verdere interne opsplitsing van `MultiController` veiliger en overzichtelijker te maken

## v2026.04.10.15 (step207)
- onderhoud: eerste interne opsplitsing van `MultiController` door runtime-/status-/peer-health getters te verplaatsen naar nieuwe module `src/MultiControllerStatus.cpp`
- nieuw: gedeelde interne header `src/MultiControllerInternal.h` voor Multi Controller runtime-structs en interne state die nu door meerdere Multi Controller bronbestanden gebruikt wordt
- geen bedoelde functiewijziging; dit is een structuurstap om verdere interne opsplitsing van `MultiController` veiliger te maken

## v2026.04.10.14 (step206)

- maintenance/refactor: moved time/date/gas-day and sun-schedule helpers out of the main `.ino` into new `src/TimeSchedule.h/.cpp`
- includes time validity helpers, local date formatting, legionella next-run calculation, gas-day ISO helpers and cheapest-daylight window planning
- keeps the existing scheduling behaviour functionally the same while reducing time/schedule logic in the main firmware file

## v2026.04.10.13 - step205
- Maintenance: meter readers and meter helper logic moved into `src/MeterManager.h/.cpp`.
- Moved meter label helper, Youless/HomeWizard/Smart Gateways power/phase readers, selected-meter wrappers and the Smart Gateways phase-refresh helper out of the main `.ino`.
- Keeps intended meter/control behaviour the same while making the meter integration easier to maintain.

## v2026.04.10.12 (step204)

- maintenance/refactor: moved WiFi/AP/NTP/hostname helpers into new `src/NetworkManager.h/.cpp`
- includes STA connect, setup AP, hostname sanitising/validation, mDNS startup and grouped WiFi scan route registration
- keeps existing network behaviour functionally the same while reducing WiFi/bootstrap glue in the main firmware file

## v2026.04.10.11 - step203
- Maintenance: firmware update / OTA logic moved into `src/FirmwareUpdateManager.h/.cpp`.
- Moved GitHub OTA helpers, update progress/status endpoints, update pages/upload handlers and the auto-check tick out of the main `.ino`.
- Added `registerFirmwareUpdateRoutes()` so OTA web/API routes are now grouped in the new module instead of being split across the main file and `src/WebRoutes.cpp`.
- Keeps intended firmware-update behaviour the same while reducing OTA-specific maintenance code in the main firmware file.

## v2026.04.10.10 - step202
- compile fix: shared `FW_VERSION` via `src/app_globals.h` so `src/HealthMonitor.cpp` can access the firmware version after the health module split
- no intended behavior change; this is a targeted build repair after step201

## v2026.04.10.09 / step201

- compile fix: exported `appendMultiControllerCompactPeerOutputs(...)` via `HealthMonitor` so `mqttPublishStatusJson()` can still append compact peer output data
- compile fix: restored missing hostname helpers `sanitizeHostname(...)` and `isValidHostname(...)` used by settings save and mDNS startup

## v2026.04.10.09 - step201
- Maintenance: health/diagnostics helpers and status/system endpoints moved into `src/HealthMonitor.h/.cpp`.
- Moved `/api/status`, `/api/status_light`, `/api/live`, `/api/system`, `mqttPublishSystemJson()` and `fmtUptimeDHMM()` out of the main `.ino`.
- Added `registerHealthRoutes()` so health/status route registration is now grouped in the new module.
- Keeps intended runtime/control behaviour the same while reducing diagnostic/status code in the main firmware file.

## v2026.04.10.07 - step199
- Maintenance: MQTT callback/reconnect orchestration further centralised in `src/mqtt.cpp`.
- Moved the thin MQTT callback router out of the main `.ino` into the MQTT module.
- Added shared helpers for topic subscription and retained-state republish on MQTT reconnect and Home Assistant birth messages, so the same publish bundle is no longer duplicated in two places.
- Keeps intended MQTT/HA behaviour the same while reducing duplicated orchestration code in the main firmware file.

## v2026.04.10.06 - step198
- Maintenance: shared Web/UI helpers and web route registration moved into `src/WebRoutes.h/.cpp`.
- Moved shared HTML/layout helpers (`htmlCss`, `htmlHeader`, `navHtml`, `htmlFooter`, `rowHtml`, `htmlAutoReturnAfterReboot`) and the Nordpool prices page out of the main `.ino`.
- Centralised page/UI route registration in `registerWebRoutes()` while leaving dashboard/control/settings page logic in the main `.ino` for a safe intermediate split.
- Reduced the main `.ino` further without intended behaviour changes.

## v2026.04.10.05 - step197
- Maintenance: scenario/control helpers moved into `src/ScenarioLogic.h/.cpp`.
- Moved priority-mode detection, scenario selection, normal control helpers, force/price-boost apply helpers, and heat-compare execution logic out of the main `.ino`.
- Kept schedule/window logic in the main `.ino` for now, so this remains a safe structural split without intended behaviour changes.

## v2026.04.10.04 (step196)

- maintenance/refactor: moved phase-guard helpers out of the main `.ino` into new `src/PhaseGuard.h/.cpp`
- includes phase-current lookup, configured max-A lookup, legacy max refresh and the phase-guard decision logic
- keeps the existing safety behaviour intact while making the guard logic easier to maintain

## v2026.04.10.03 (step195)

- maintenance/refactor: moved PWM/output routing helpers out of the main `.ino` into new `src/PwmOutput.h/.cpp`
- includes `pwmInit()`, `pwmWriteDuty()`, scenario/group duty routing and phase-guard output limiting helpers
- keeps the existing control behaviour intact while making the output layer easier to maintain

## v2026.04.10.02 (step194)

- maintenance/refactor: moved REST API helpers and control/config endpoints out of the main `.ino` into new `src/ApiRoutes.h/.cpp`
- includes relay API, config API, force-heat/legionella/reboot endpoints and firmware auto-update toggle endpoint
- keeps route behaviour functionally the same while reducing API/control code in the main firmware file

## v2026.04.10.01 (step193)

- maintenance/refactor: moved `clampAll()`, `loadConfig()` and `saveConfig()` out of the main `.ino` into new `src/ConfigStore.h/.cpp`
- keeps behaviour functionally the same while reducing config/persistence code in the main firmware file
- `fwAutoUpdateEnabled` is now shared as a normal global so config persistence can live in the module

## v2026.04.08.19 (step192)

- compile fix: `appendMultiControllerCompactPeerOutputs` now uses `JsonDocument&` instead of a template parameter that broke Arduino compilation in the `.ino`
- no functional Multi Controller logic changes
