# Solar Controller v2027.01.01.04

## Prijzen en energieplanning

- Nieuw visueel planningsoverzicht voor vandaag en morgen, direct onder de elektriciteitsprijzen.
- In één oogopslag zien wanneer zonregeling, ELEC-advies, goedkoopste ELEC-blokken, prijsboost en het legionellaprogramma gepland zijn.
- Tik op een planningsbalk om de tijden te bekijken. Toekomstige planningen zijn herkenbaar als prognose.
- Bij een vaste gasprijs wordt de gasprijsgrafiek ook direct na het opstarten gevuld.
- De geplande tijdvakken geven inzicht in de regeling; ze betekenen niet dat de boiler op die momenten altijd verwarmt.

### Voorbeelden van de prijsplanning

Onderstaande afbeelding laat vier verschillende instellingen zien: Altijd actief, Handmatig tijdvenster, Slim (goedkoopste blokken) en Zonregeling uit.

![Vier voorbeelden van de Solar Controller-prijsplanning](Prijzen_alle_standen.webp)

*Voorbeeldprijzen en tijden. De afbeelding toont een eerdere voorbeeldweergave; in de huidige versie staat de daglichtinformatie op het dashboard in plaats van als afzonderlijke balk in de prijsplanning.*

## Zonregeling

- Nieuwe keuze **Zonsopgang tot zonsondergang** voor de normale overschotregeling.
- Het daglichtvenster kan aan beide zijden met maximaal 60 minuten worden verlengd.
- Bij de slimme zonregeling wordt het aantal gekozen prijsblokken begrensd tot het beschikbare daglichtvenster.
- De daglichtverlenging is ook instelbaar via Home Assistant. De benodigde gegevens zijn beschikbaar voor de Homey-koppeling.

## Legionellaprogramma

- Geplande start- en maximale eindtijd zichtbaar in het planningsoverzicht, ook als het tijdvak over middernacht loopt.
- Duidelijkere en verbeterde weergave van de temperatuur- en tijdsinstellingen.

## Modulair pluginsysteem

- De Solar Controller is niet langer afhankelijk van één type vermogensregelaar.
- Vermogensregelaars kunnen afzonderlijk worden toegevoegd, verwijderd en, indien compatibel, gecombineerd binnen één systeem.
- Nieuw pluginoverzicht met geïnstalleerde regelaars, versienummers, status en meldingen.
- Bij een nieuwe installatie met slechts één geschikte plugin wordt deze automatisch geselecteerd.
- De instellingen passen zich aan de gekozen vermogensregelaar aan.
- De Solar Controller kan ook zonder vermogensregelaar worden geïnstalleerd; lokale verwarming blijft dan uitgeschakeld.
- Met de [Plugin SDK](https://github.com/glijie/Solar-Controller-Plugin-SDK) kunnen andere ontwikkelaars zelf plugins ontwikkelen zonder de basissoftware te wijzigen.

### Beschikbare vermogensregelaars

- **Kemo M240** – bewezen in de praktijk.
- **RobotDyn 16/24/40 A** – in ontwikkeling; werking nog niet in de praktijk bewezen.
- **GP8630N (4–20 mA)** – praktijkvalidatie volgt nog.

RobotDyn en GP8630N zijn nog niet vrijgegeven voor gebruik aan netspanning op basis van alleen de softwaretests.

## Algemene verbeteringen

- Instellingen worden per onderdeel opgeslagen.
- Efficiënter gebruik van geheugen en interne opslag.
- Uitgebreidere controle op conflicterende aansluitingen, ontbrekende regelaars en ongeldige instellingen.
- Bestaande, geldige configuraties worden waar mogelijk automatisch overgenomen.
- De vertrouwde regelfuncties, het dashboard en de bestaande koppelingen blijven behouden.

## Belangrijk bij installatie en updates

Plugins worden voorlopig handmatig toegevoegd of verwijderd en daarna wordt de firmware opnieuw gecompileerd. De bestaande firmware-updatefunctie blijft beschikbaar, maar houdt nog niet automatisch rekening met verschillende plugincombinaties. Gebruik daarom alleen een firmwareversie met de gewenste plugins.

Bewaar vóór de overstap een back-up van de instellingen. Oudere firmware kan de nieuwe opslagindeling niet volledig uitlezen.

---

# Solar Controller v2026.11.22.04

Modern is de vaste weergave op alle pagina’s. Het paneel Weergave is verwijderd.

De Homey Energy Dongle heeft nog teststatus (alfa).

# Solar Controller – v2026.11.06.01

## Aangepast in v2026.11.06.01

- Home Assistant MQTT Discovery: vijf ongeldige stapgroottes gecorrigeerd (issue #34).
- Legionella-temperatuur krijgt bij ontbrekende meting de status *Onbekend* zonder HA-logfout.
- Handmatig start- en eindtijdvenster kan nu via Home Assistant met `HH:MM` worden ingesteld; bestaande MQTT-minutencommando's werken ook nog.
- Home Assistant-instelbereiken afgestemd voor zonblokken, energiebelasting, inkoopkosten, BTW en boost-drempel. Het huidige maximum van 10.000 W in Home Assistant blijft bewust gehandhaafd.
- Geen wijzigingen aan bestaande entiteits-ID's, MQTT-topics, REST/Homey-API, wifi/MQTT-herverbinding of DS18B20-publicatie.

## Aangepast in v2026.10.24.01

- **Aantal dagdelen** toegevoegd aan de goedkoopste ELEC-blokkenregeling: `1` of `2`.
- `1` is standaard en behoudt exact de bestaande planning.
- Bij `2` verschijnen twee instelbare tijdgrenzen, standaard **07:00** en **19:00**.
- Standaard worden daarmee onafhankelijk **19:00–07:00** en **07:00–19:00** geoptimaliseerd.
- Ieder dagdeel gebruikt zelfstandig maximaal de ingestelde **N** aaneengesloten blokken waarin ELEC goedkoper is dan GAS.
- Het nachtvenster kan over middernacht heen plannen met morgenprijzen wanneer die beschikbaar zijn.
- Overige regeling is niet gewijzigd.

## Aangepast in step317

De slimme ELEC-blokkenregeling heeft nu een eigen temperatuurkeuze. Met **Gebruik boiler-doeltemperatuur bij ELEC-blokken** bepaalt de gebruiker zelf of de ingestelde boiler-doeltemperatuur de AUTO_ELEC-run mag stoppen.

- Gebruikt uitsluitend de expliciet gekozen boilersensor uit de Legionella/boiler-instellingen.
- Geen boilersensor gekozen of sensor ongeldig: alleen prijsplanning is leidend.
- Toggle AAN: stoppen bij de ingestelde boiler-doeltemperatuur.
- Toggle UIT: het gekozen N-venster wordt niet door de doeltemperatuur afgebroken.
- Na opnieuw afkoelen tot 5 °C onder de doeltemperatuur kan een nieuwe warmtevraag een nieuw N-plan openen.
- Staat volledig los van **Planning** en **Temperatuur-modus gebruiken** van Legionella.
- Instelling is beschikbaar via webinterface, Home Assistant/MQTT en REST/Homey.

## Aangepast in step316

- Integratielaag voor **Gas vs Elektra / AUTO_ELEC** compleet gemaakt.
- Home Assistant krijgt nu ook schakelaars voor **Advies Gas vs Elektra** en **Voer ELEC-advies uit**.
- Home Assistant krijgt een sensor **Verwarmadvies** en een binaire sensor **Verwarmen via ELEC-advies actief**.
- MQTT command/state topics toegevoegd voor `heat/auto` en `heat/exec_el`.
- `/api/config` kan nu naast `heat_ch_en` en `heat_ch_n` ook `heat_auto`, `heat_exec_el` en de Gas-vs-Elektra-parameters lezen/schrijven.
- `/api/config` uitgebreid met fasebewaking, prioriteits-soft-start en Legionella-relaisautomatisering voor Homey/REST-integraties.
- `/api/status_light` geeft nu compact de actuele AUTO_ELEC-status en het gekozen goedkope-blokkenplan terug.
- Wijzigingen in Gas-vs-Elektra-instellingen maken het bestaande goedkope-blokkenplan ongeldig, zodat opnieuw met de actuele instellingen wordt gepland.

Uitbreiding op step315. De bevestigde golden baseline blijft step309 totdat een nieuwere versie in de praktijk is bevestigd.

## Aangepast in step315

- De instellingen **Alleen verwarmen tijdens goedkoopste aaneengesloten ELEC-blokken** en **Max. aantal goedkope aaneengesloten blokken** zijn nu extern aanstuurbaar.
- Home Assistant krijgt via MQTT Discovery automatisch een schakelaar en een nummer-entiteit.
- MQTT commando/state topics toegevoegd onder `heat/cheap_blocks/...`.
- `/api/config` leest en schrijft nu `heat_ch_en` en `heat_ch_n`, zodat Homey Flow-kaarten deze instellingen via REST kunnen aanpassen.
- Elke externe wijziging maakt het huidige goedkope-blokkenplan ongeldig, zodat direct met de nieuwe instelling opnieuw wordt gepland.


Uitbreiding op step313. De bevestigde golden baseline blijft step309 totdat een nieuwere versie in de praktijk is bevestigd.

## Aangepast in step314

- Bij het maken van een nieuw slim AUTO_ELEC-plan kijkt de controller nu vanaf **NU tot 24:00 naar alle resterende prijsblokken van vandaag**.
- Alleen blokken waarin ELEC volgens de bestaande Gas-vs-Elektra-berekening goedkoper is mogen in het gekozen venster zitten.
- De gekozen blokken blijven altijd **aaneengesloten**; een GAS-blok wordt nooit gebruikt om N vol te maken.
- Bestaat ergens vandaag een geschikte reeks van N blokken, dan wordt van alle zulke reeksen de goedkoopste gekozen.
- Bestaat nergens een volledige reeks van N, dan wordt de **langste beschikbare geschikte reeks onder N** gebruikt en daarvan de goedkoopste variant.
- Dit geldt voor iedere ingestelde N-waarde, dus niet alleen voor N=1.
- Eerste activering, nieuwe dag, een nieuwe ELEC-periode na GAS en een nieuwe temperatuur-warmtevraag maken op deze manier opnieuw een plan vanaf dat moment tot 24:00.
- Daardoor kan bijvoorbeeld bij N=1 bewust worden gewacht op een goedkoper ELEC-blok later op dezelfde dag in plaats van automatisch het huidige ELEC-blok te nemen.

## Temperatuurgedrag uit step313 behouden

- **Temperatuur-modus gebruiken AAN**: stoptemperatuur mag AUTO_ELEC stoppen; op/onder starttemperatuur ontstaat opnieuw warmtevraag.
- **Temperatuur-modus gebruiken UIT + sensor toegewezen**: stoptemperatuur wordt genegeerd en de gekozen N-run wordt afgemaakt. De sensor kan wel een nieuwe warmtevraag openen wanneer de boiler later weer op/onder de starttemperatuur komt.
- Zonder toegewezen/geldige sensor blijft de regeling prijs-/periodegestuurd.

## Overig behouden

- Om 00:00: nieuw plan / nieuwe kansen.
- GAS wordt actueel goedkoper: AUTO_ELEC stopt direct en het plan vervalt.
- Wordt ELEC later dezelfde dag opnieuw goedkoper: nieuw plan vanaf dat moment tot 24:00.
- **Voer ELEC-advies uit** blijft de hoofdschakelaar; **Alleen verwarmen tijdens goedkoopste aaneengesloten ELEC-blokken** is de extra beperking.
- Staat de goedkoopste-blokken-toggle uit, dan blijft de bestaande step309 AUTO_ELEC-werking ongewijzigd.

## Release-structuur

De Arduino-sketchmap en het hoofd-`.ino`-bestand hebben exact dezelfde naam:

`Solar_Controller_v2026_10_24_01`
