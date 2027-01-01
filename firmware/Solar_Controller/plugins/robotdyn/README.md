# Solar Controller — RobotDyn 16/24/40 A plugin 1.0.3

**Vereist Core v2027.01.01.02 (API v1 extension level 2).** Gebruik de bijpassende bronplugin.

Afzonderlijke broncodeplugin voor Solar Controller Core v2027.01.01.02, klassieke ESP32 Dev Kit C V4, Arduino-ESP32 omgeving zoals de oorspronkelijke v2026.12.29.01. **50 Hz en resistieve belasting; RMT-timing nog niet op echte hardware gevalideerd.** Geen netlast aansluiten op grond van een geslaagde softwarecompile of hosttest.

## Installatie
Pak deze ZIP uit in src/plugins van de Core; resultaat src/plugins/robotdyn/RobotDynPlugin.cpp plus RobotDynController.cpp/.h. Kemo kan afzonderlijk worden toegevoegd of weggelaten. Gebruik het vaste schema No FS 4MB (2MB APP x2), compileer en test op een losse ESP32 zonder aangesloten vermogenshardware. Geen dynamische loader. Geen algemene GitHub-OTA-publicatie; toekomstige updateprofielkeuze volgt.

## Oorspronkelijke pinnen
| Lokaal slot | DIM | Z-C | TEMP | FAN |
|---|---:|---:|---:|---:|
| 1 | 25 | 23 | 35 | 21 |
| 2 | 26 | 19 | 34 | 13 |
| 3 | 27 | 4 | 32 | 14 |

GPIO22 (vaste Core DS18B20) en GPIO18 (Core-relais) ongewijzigd. Oude RobotDyn 1 Z-C GPIO34 wordt niet gebruikt; expliciete herselectie en controle vereist. Kemo GPIO32 en RobotDyn slot 3 conflicteren zoals voorheen.

## Werking
De oorspronkelijke onTick ISR, faseberekening, RMT-aansturingsfunctie, 50us GPTimer, 100us puls, nuldoorgangtolerantie, filter, synchronisatie, commandolifetime en vermogensopbouw zijn behouden. Geen nieuwe watchdog of nieuwe beveiligingsdrempels. TEMP wordt tijdelijk niet uitgelezen; FAN krijgt continu een aan-opdracht, ook na stop zoals oorspronkelijk. Geen werkelijke FAN-toerentalmeting.

Selecteer RobotDyn en Alleen diagnose (0%) en sla op. DIM geeft dan geen puls. Diagnose onder de regelaar toont oorspronkelijke status/counters met pininformatie. Gecontroleerd en vrijgeven vereist de oorspronkelijke robotDynCanRelease-controle: gekoppeld, stabiele Z-C, geen puls-/interruptfout. Een nieuwe selectie vereist de oorspronkelijke vrijgave. Bij OTA van de oorspronkelijke firmware wordt de opgeslagen A2-vrijgave automatisch behouden, profiel 2 blijft diagnose. GPIO34-legacyprofiel wordt niet automatisch gemigreerd. Bestaande pluginconfiguraties worden niet overschreven. Een opgeslagen pluginvrijgave blijft na herstart staan, maar DIM blijft geblokkeerd totdat de oorspronkelijke gereedheidsvoorwaarden en Core-gates weer gelden. De echte DIM-puls is pas bij een vermogensopdracht meetbaar; status is geen fysieke vermogensmeting.

De Core-eigen stop bij OTA/herstart schakelt RobotDyn af via de oorspronkelijke shutdownfunctie. Aansluiten/loskoppelen en configuratie zijn aangepast aan de generieke API, inclusief bevestiging van RMT/timervrijgave. De hardwaretiming/ISR is niet opnieuw ontworpen.

## Teststatus
GCC-hostsimulatie met gemockte GPIO/RMT/GPTimer/monotone klok: alleen RobotDyn (drie slots) en samen met echte Kemo-pluginbron geslaagd. Bronpariteitscontrole op oorspronkelijke timing-, ISR-, fase-, ramp- en diagnosefuncties geslaagd. Echte ESP32-compilatie, fysieke puls, timing, fan/temperatuur en elektrische validatie nog open. Geen productie- of netspanningstest.

Verwijderen: map src/plugins/robotdyn weghalen, opnieuw compileren en de bedoelde app-BIN via OTA installeren. Oude selectie blijft herkenbaar/geblokkeerd; reguliere pluginafhankelijke OTA-profielbescherming is nog niet gerealiseerd.

## 1.0.2
Historische standalone-voorafronding (255 stappen) wordt geregistreerd door de plugin; native eindaansturing, diagnose en DIM-vrijgave blijven intact.
