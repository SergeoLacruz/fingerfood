This is a n Arduino device that sends passwords via USB to the computer
using on a fingerprint sensor.  It is based on the idea here:

https://esp8266-server.de/fingerprint.php

This SW uses one sketch for programming if fingerprint. The passwords
are not store in the code but in the EEPROM. A CLI allows configuration.

This is not a secure device. The passwords in the EEPROM are encrypted.
However the key is in the code and can be extracted.

This is still work in progress.
