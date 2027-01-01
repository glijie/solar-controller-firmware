# GPIO- en resourcebeleid — exact Core .04 (2027) (Classic ESP32)
De plugin bepaalt pinnen en resourceclaims; Core vergelijkt actieve lokale slots en vaste reserveringen. Een pin die door de Core geaccepteerd wordt is daarmee niet automatisch elektrisch geschikt voor iedere module.

| Categorie | GPIO |
|---|---|
| Ingang of uitgang | 4, 13, 14, 19, 21, 23, 25, 26, 27, 32 |
| Alleen ingang | 34, 35, 36, 39 |
| Vaste Core-functies | 18 relais, 22 DS18B20 |
| Niet toegestaan in .07 | 0,1,2,3,5,6,7,8,9,10,11,12,15,16,17,18,20,22,24,28,29,30,31,33,37,38; buiten 0..39 |

GPIO34–39 zijn input-only (geen interne software-pullweerstanden); GPIO36/39 interruptgebruik kent aanvullende beperkingen. 16/17 kunnen per ESP32-module anders beschikbaar zijn; GPIO33 is conservatief uitgesloten door huidige Core. Geen pinbeleid verruimen zonder gericht goedgekeurde hardwareanalyse.
Officiële bronnen (Classic ESP32):
- https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/peripherals/gpio.html
- https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html

## Claims (API enum; resource/index/direction/safeLevel/shareKey)
| Resource | Indexbereik | Opmerkingen |
|---|---|---|
| Gpio | Zie tabel | Output safeLevel 0/1; Input -1; I2C gedeeld Peripheral -1 met shareKey |
| LedcChannel | 0..15 | Exclusief |
| LedcTimer | 0..7 | Delen alleen zelfde descriptor en shareKey/configuratie; driver bewaakt frequentie en resolutie |
| RmtTx | 0..7 | Exclusief; actuele perifere allocatie kan afwijken |
| RmtGlobal | 0 | Sluit andere descriptors met RmtTx uit |
| GpTimer | 0..3 | Logische reservering; werkelijke allocatie door driver |
| I2cBus | 0..1 | Nonzero shareKey, alleen dezelfde driver; gelijke bus/pinset |
| I2cAddress | bus*128+7-bit-adres | Adres 0x08..0x77, exclusief |

Voor niet-GPIO claims gebruikt de driver Peripheral en safeLevel -1. Declareer elke gebruikte resource. Max 12 claims per slot. Een shareKey is geen generiek recht op een gedeelde fysieke output. Core geeft niet zelf pinMode/digitalWrite; dat is de pluginverantwoordelijkheid.

### Voorbeeldclaims (losse fragmenten; geen complete hardwaredriver)
    claims.add({Resource::Gpio, selectedPin, Direction::Output, 0, 0});
    // Voor PWM: claim daarnaast daadwerkelijk LEDC-kanaal en timer.
    claims.add({Resource::LedcChannel, channel, Direction::Peripheral, -1, 0});
    claims.add({Resource::LedcTimer, timer, Direction::Peripheral, -1, timerShareKey});

Voor I2C gelden de vier claims uit de GP8630N-referentie. Controleer expliciet gelijk **SDA en SCL in dezelfde volgorde**, ook voor meerdere instanties; de .07 Core vergelijkt pinsets, niet pinrollen. Gebruik een gedeelde bus alleen binnen één driver met uniforme pinmapping/configuratie. Verschillende descriptors mogen niet dezelfde bus gebruiken. Registreer een aparte bus indien fysiek en logisch mogelijk.

## Hardwarebronnen
- LEDC: https://docs.espressif.com/projects/arduino-esp32/en/latest/api/ledc.html
- I2C: https://docs.espressif.com/projects/arduino-esp32/en/latest/libraries/i2c.html
- DAC: https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/peripherals/dac.html
- GPTimer: https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/peripherals/gptimer.html
- RMT: https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/peripherals/rmt.html
- SPI: https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/peripherals/spi_master.html
- OTA: https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/system/ota.html
