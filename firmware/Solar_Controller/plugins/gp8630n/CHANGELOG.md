## 1.0.2 — 2027-01-01
- Neutrale documentatie en versieaanduiding; firmwarelogica en configuratieschema ongewijzigd.

## 1.0.1
- Native standalone-precisie hersteld; optionele DSMR-telegramparser verhuisd vanuit Core naar GP8630N. De normale filterinstellingen en fallback blijven hetzelfde.

# GP8630N plugin changelog

## 1.0.0 — 2026-12-31
- Oorspronkelijke GP8630N-driver, 4–20 mA en P1-filter teruggebracht als native bronplugin.
- Exacte writePercent/filter-push functies behouden; originele adresrange, bus, minimum-on gate, filterparameters en hersteltijd.
- Generieke Core-API-claims, multi-field configuratie, diagnose, deferred-ready, optioneel lokaal hold en NORMAL groepsfilter.
- Bij I2C-fout geen PWM-fallback. Geen onzekere DAC-vrijgave bij loskoppelen. Geen extra hardwaredrempels.
- Hosttests geslaagd; niet elektrisch vrijgegeven.
