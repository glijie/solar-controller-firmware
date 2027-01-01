## 1.0.3 — 2027-01-01
- Neutrale documentatie en versieaanduiding; firmwarelogica en configuratieschema ongewijzigd.

## 1.0.2
- Historische standalone-voorafronding (255 stappen) wordt geregistreerd door de plugin; native eindaansturing, diagnose en DIM-vrijgave blijven intact.

# 1.0.1 — 2026-12-31
- Alleen de legacy-configuratieadapter aangepast: A2 behoudt eerdere vrijgave, profiel 2 behoudt diagnose. Oorspronkelijke hardwarediagnose, driver, GPIO en timing ongewijzigd. Core .08 zet geldige historische selecties automatisch om.

# 1.0.0 — 2026-12-31
- Oorspronkelijke RobotDyn-driver uit v2026.12.29.01 afzonderlijk verpakt voor API v1 met optionele diagnose/vrijgave-koppelingen.
- GPIO, ISR, RMT-timing, faseberekening, vermogensramp, commandolifetime en oorspronkelijke TEMP/FAN-werking behouden.
- Alleen lifecycle- en configuratieadapter toegevoegd; geen nieuwe regelbeveiliging. Hostsimulaties geslaagd; echte hardwarevalidatie open.
