# Signaalrecepten voor eigen drivers
Dit zijn ontwerpcontracten en verwijzingen, geen geteste hardwaredrivers of aansluitschema's. Gebruik de datasheet, exacte module en elektrisch veilige testopstelling. Nooit netspanning direct naar GPIO of een netlast gebruiken bij firmwareontwikkeling.

| Signaal | Plugin doet | Voorbeeldbron / extra controle |
|---|---|---|
| PWM | Procent naar haalbare duty, frequentie, resolutie, timers, veilige stop | [KemoM240.cpp](../examples/reference_plugins/kemo_m240/KemoM240.cpp), maar gebruik legacy-optie uitsluitend voor exact die oude 8-bit werking |
| SSR burst | Procent naar tijdproportionele aansturing; hardwaretimer/zero-cross passend bij module; effectieve gemiddelde uitgang rapporteren; stop bij vervallen opdracht | SDK-demo voor framework; RobotDyn voor lifecycle, niet kopiëren als SSR-regelalgoritme |
| Aan-uit | Binaire aansturing binnen toegestane opdracht (geen 100% boven toegestane grens) | SDK-demo voor GPIO-claims |
| Fase | Nuldoorgang, puls, aansturing, timing en diagnose alleen in hardwaredriver | RobotDyn bestaande referentie |
| Interne DAC | Percent naar daadwerkelijke haalbare 0–Vref waarde; GPIO25/26 op Classic ESP32 | DAC documentatie; hardware/kalibratie bepalen werkelijk bereik |
| PWM-naar-spanning | PWM naar ingang van passende omzetter; schaal, active level, kalibratie en fysieke nulstand bepalen | Kemo resource/lifecycle als framework |
| I2C spannings-DAC | Bus + adres claimen; juiste registermapping en veilige start volgens specifieke datasheet | GP8630N als busvoorbeeld, niet dezelfde registermapping voor andere chips |
| I2C stroom-DAC | Procent naar mA en datasheetregisters | GP8630N als bestaande 4–20 mA driver |
| Hardwaregebonden temperatuur/fan | Sensor lezen en valideren, eigen hardwaredrempels alleen indien afgesproken; hardwarestatus melden | RobotDyn heeft fan-output, maar TEMP is in oorspronkelijke plugin NIET bewaakt |
| SPI / UART / RS485 | Alleen aan de hand van protocol/datasheet; hardwarebeschikbaarheid en conflicten apart valideren | Geen volledige Core-resourceclaim; eerst ontbrekende mogelijkheid melden |

## Veelgebruikte analoge signalen
Wanneer de datasheet lineaire regeling voorschrijft, kan de plugin een ingestelde opdracht p in 0..100 omzetten naar min + (max-min)*p/100. Voorbeelden van logische setpoints (niet gegarandeerde gemeten spanning):

| Bereik | 0% | 50% | 100% |
|---|---:|---:|---:|
| 0–3,3 V | 0 | 1,65 | 3,3 |
| 0–5 V | 0 | 2,5 | 5 |
| 0–10 V | 0 | 5 | 10 |
| 1–5 V | 1 | 3 | 5 |
| 2–10 V | 2 | 6 | 10 |
| 0–20 mA | 0 | 10 | 20 |
| 4–20 mA | 4 | 12 | 20 |

Kies expliciet de hardwarebetekenis van 0%, veilig uit, open leiding en verlies communicatie. Niet ieder apparaat beschouwt minimumspanning als uit. De fysieke omzetter moet geschikt zijn voor het bereik; een ESP32 is geen directe 5/10 V-uitgang. Minimale/maximale spanning kan als geschaalde integer (mV) in FieldEditor. Een externe converter/DAC moet geschikt zijn en gekalibreerd worden indien vereist. Rapporteer geen fysieke bevestiging bij mislukte communicatie. Geen drempel of opstartgedrag zonder hardware-eisen invoeren.

## Timing en status
Service() is onderdeel van de bestaande Core-loop en geen gegarandeerde hard-real-time scheduler. Tijdkritische drivers gebruiken eigen geïnitieerde ESP32-peripheral/timer volgens datasheet, claim die en geef hem vrij. Beheer callbacks synchronisatie; geen blocking waits in statustekst, preflight of configuratievalidatie. Volg bestaande Command.valid, allowedPercent, sequence en validityMs. Core bewaakt global stop; plugin kan aanvullend alleen de afgesproken hardwarebewaking uitvoeren. Geen oude opdracht opnieuw activeren na storing.

Bronvoorbeelden: [Kemo M240](../examples/reference_plugins/kemo_m240/), [RobotDyn](../examples/reference_plugins/robotdyn/), [GP8630N](../examples/reference_plugins/gp8630n/) en het [hardwareloze SDK-demo](../templates/sdk_demo/). Zie ook [GPIO en resources](GPIO_EN_RESOURCES.md).
