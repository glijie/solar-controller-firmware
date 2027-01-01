# Configuratieopslag — verplicht ontwikkelcontract

**Core v2027.01.01.04, Plugin API v1 / extension level 2.**

## Eigenaarschap
- De plugin bepaalt uitsluitend de inhoud, versie, werkelijke lengte, defaults, migratie en validatie van zijn `SCPlugin::Config`. De Core regelt de permanente opslag, zonder extra pluginregistratie voor opslag.
- Gebruik voor permanente plugininstellingen uitsluitend `Config`, `ChoiceEditor` of `FieldEditor` (de editors bewerken dezelfde Config). Gebruik **geen eigen NVS/Preferences-sleutels, EEPROM-emulatie of eigen bestandssysteemopslag** voor plugininstellingen. Roep geen NVS-opruimfuncties aan vanuit een plugin. Schrijf niet rechtstreeks naar `pl_sel_v1` of Core-sleutels. Ook afhankelijkheden mogen niet ongemerkt extra permanente opslag aanmaken.
- Tijdelijke runtimewaarden, filters, status en hardwarediagnose blijven eigendom van de plugin en mogen in RAM worden bewaard. Een uitzondering voor noodzakelijke permanente data buiten Config vereist eerst een afzonderlijke afspraak; omzeil het centrale contract niet.

## Formaat van Config
- Maximaal 128 bytes payload per controller/slot, maximaal drie slots. `Config.version` is de eigen plugin-configversie; 0 is gereserveerd voor nog niet gemigreerde historische data. `Config.length` is het werkelijke aantal gebruikte bytes; declareer niet standaard 128 als er slechts enkele bytes nodig zijn.
- Initialiseer een nieuwe Config met `Config c{};`, zet versie en exacte lengte, vul de relevante bytes. Gebruik stabiele byte-indelingen, geen pointers/objectgeheugen of onnodige padding. Valideer versie, lengte en inhoud voordat hardware wordt geactiveerd.
- Defaults en editor-callbacks werken uitsluitend met de voorgestelde Config; geen permanente schrijfacties in callbacks. Verhoog configVersion alleen bij wijziging van betekenis/layout; verzorg een expliciete ondersteunde migratie of documenteer herselectie en herconfiguratie.
- De Core serialiseert de drie slotselecties, ID's, legacygegevens en gedeclareerde Config-bytes met checksum. De opslagkey blijft `pl_sel_v1`. De Core kan het oude schema 1 (516 bytes) lezen en bewaart schema 2 compact; dit interne opslagschema is **niet** de plugin-configversie of API-versie.

## Gedrag bij installeren en wisselen
| Actie | Permanente gegevens |
|---|---|
| Extra plugin meecompileren | Geen extra per-pluginrecord; huidige selecties blijven behouden. |
| Verse installatie met één compatibele plugin | Automatische selectie van die plugin voor slot 1 met zijn defaults. |
| Een andere plugin selecteren en succesvol opslaan | Vervangt de actieve ID en Config van dat slot; geen archief per plugin-ID. |
| Een plugin verwijderen uit de firmware | Bewaart de laatst gekozen ID en Config zolang deze niet wordt vervangen; ontbrekende lokale plugin kan niet aansturen. |
| Instellingen van andere slots | Blijven bewaard, ook als het betreffende slot niet actief is. |
| Opnieuw dezelfde plugin selecteren na wisselen | Nieuwe defaults of expliciet gekozen velden voor die plugin; geen automatisch herstel van een eerder vervangen Config. |
| OTA met een compatibele Core en plugin | Bestaande Config blijft behouden; de volledige BIN bepaalt welke plugins beschikbaar zijn. |

Overschrijven maakt oude NVS-entries via het interne opslagbeheer herbruikbaar; geen garantie op onmiddellijke fysieke wissing of een exact aantal direct beschikbare entries. De Core bewaart bestaande historische migratiesleutels en relevante instellingen: niet elk ongebruikt slot of ontbrekende driver wordt automatisch gewist. De 19 opgeschoonde oude sleutels en de 35 gemigreerde algemene float-instellingen behoren tot de Core, niet tot toekomstige plugins.

## Versieovergang
De Core .04 migreert bestaande pluginselecties en algemene instellingen. De API v1 en de capaciteit van Config blijven gelijk. Oudere firmware leest het nieuwe compacte NVS-formaat niet; maak vooraf een NVS-back-up als downgrade met behoud van instellingen nodig is. Geen partitiewijziging, flashwisactie of OTA-aanpassing voor een nieuwe plugin.

## Test voor iedere plugin
- Controleer exacte Config.length en schema, herstart na opslaan, wissel tussen twee plugins en verifieer dat de oude config niet per ID wordt bewaard.
- Test ontbrekende plugin en opnieuw toevoegen zonder selectiewijziging. Controleer dat andere slots ongewijzigd blijven.
- Controleer bron en gebruikte libraries op onbedoelde permanente opslag.
- Vergelijk zo nodig de seriële NVS-statistiek na herhaald opslaan. Test daadwerkelijke ESP32-opslag op een testapparaat; hosttests bewijzen geen flashgedrag.
