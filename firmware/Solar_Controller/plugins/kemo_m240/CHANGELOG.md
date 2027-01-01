## 1.0.3 — 2027-01-01
- Neutrale documentatie en versieaanduiding; firmwarelogica en configuratieschema ongewijzigd.

## 1.0.2
- Historische standalone-voorafronding en eindafronding (255 stappen) worden nu door de plugin geregistreerd. Geen verandering van PWM, GPIO, watchdog of configuratie.

# 1.0.1 — 2026-12-31
- Extra lokale watchdog (25 ms) verwijderd, oorspronkelijke PWM-afronding hersteld en gekoppeld aan Core .03. Bestaande netwerk-timeout blijft gelden.
- Geen overige driverwijzigingen. Hosttests geslaagd; ESP32- en hardwaretest nog open.

# 1.0.0 — 2026-12-31
- Eerste afzonderlijke Kemo M240 bronplugin voor Plugin API v1.
- Eén GPIO-keuze per lokaal slot, resourceclaims en expliciete legacy-configuratiemigratie.
- 1000 Hz / 8-bit LEDC, begrensde duty, zelfstandige opdrachtvervalbewaking en veilige stop/cleanup-pogingen.
- Geen ESP32-build of elektrische test uitgevoerd.
