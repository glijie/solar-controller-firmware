# Van een hardwarevraag naar een eigen plugin

## Bestaande plugin configureren
Via Instellingen → Multi Controller de lokale vermogensregelaar kiezen. Alleen de door die plugin getoonde instelvelden wijzigen en Opslaan. Voor instellingwijzigingen hoeft niet te worden gecompileerd. Een ontbrekende optie is geen reden de Core-pinlijst te veranderen. Kemo slot 1 heeft bijvoorbeeld vast GPIO25; RobotDyn heeft vaste slotmapping en diagnose/vrijgave; GP8630N heeft vaste I2C-buspinnen met instelbaar adres.

## Bestaande plugin wijzigen
1. Bewaar de werkende volledige Arduino-map en BIN. Gebruik de referentieversie van de plugin als basis.
2. Bestudeer de datasheet en bestaande bron; wijzig alleen de pluginkopie. Laat ID gelijk als de plugin een compatibele opvolger is. Verhoog pluginversie. Wijzigt de betekenis/layout van opgeslagen config, verhoog configVersion; implementeer een expliciete voorstelmigratie, of documenteer herselectie en opnieuw instellen. Geen stille vrijgave.
3. Gebruik ook bij een bestaande plugin uitsluitend de centrale Config voor permanente instellingen; zie [configuratieopslag](docs/CONFIGURATIEOPSLAG.md). Behoud resourceclaims, veilige start/stop, geldigheidscontract, foutmeldingen en externe API. Gebruik de resourcevoorbeelden en controlelijst.
4. Installeer alleen de gekozen pluginmap onder src/plugins. Compileer volledige app. Geen dubbele plugin-ID's.
5. Voer eerst hosttests uit en daarna de controles uit [test- en releaseprocedure](docs/TEST_EN_RELEASE.md). Verander geen fysieke pin zonder de hardware en bedrading te verifiëren.

## Nieuwe plugin maken
- Vul [PLUGIN_INTAKE.md](docs/PLUGIN_INTAKE.md) in. Begin met een datasheet en vastgelegde specificatie, niet met vermoedens.
- Generator: python tools/make_plugin.py --id mijn_regelaar --name "Mijn regelaar" --out ./mijn_plugins.
- Resultaat is **hardwareloos**. Schrijf de eigen implementatie van de callbacks; laat de demo nooit als werkende vermogensdriver doorgaan. Gebruik eventueel de drie echte referentieplugins.
- Definieer eigen velden, defaults en validatie binnen de plugin. De generieke UI toont die automatisch. De Core weigert conflicterende claims vóór het aansturen van een nieuw profiel.
- Bewaar permanente instellingen uitsluitend via de centrale Config met de werkelijk gebruikte lengte (max 128 bytes). Geen eigen permanente opslag; lees [configuratieopslag](docs/CONFIGURATIEOPSLAG.md).
- Hou hardwarecode binnen de eigen pluginmap. Geen wijzigingen in de SDK, Core-API, MQTT of andere plugins. Meld ontbrekende mogelijkheden expliciet.

Gebruik de [ontwikkelopdracht](docs/PLUGIN_ONTWIKKELOPDRACHT.md) en [signaalrecepten](docs/SIGNAAL_EN_HARDWARE_RECEPTEN.md). [Terug naar de SDK-hoofdpagina](README.md).
