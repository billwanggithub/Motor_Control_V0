# TODO

[X] Move rolling rpm update rate to setting. don't expose to user
[X] Move setting and status stuff on web server to second page. The data between tow pages must be synchronized.
[] The setting page can edit, save and load all setting items.
[] Add bootloader and OTA from BLE APP
[] It is possible to implement USB CDC+ "Custom HID" with 64 bytes report
[X] add default power on pwm duty ,frequency and poles to setting and load after power on. 
[X] try to connect to wifi and start web server if the setting of wifi ssid and password is not empty and set
[] When the auto wifi connect and start web server is not correct, try to set ESP32 at AP mode to let user to connect from direct wifi.
[] add a GPIO pin to send a pulse when changing pwm frequency and duty