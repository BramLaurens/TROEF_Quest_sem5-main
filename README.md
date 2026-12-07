# Troef Demo
![Table](./doc/demo.png)
## Description
This is the firmware repo for the demo table for the Troef Consortium.

The code in this repository is version 15 as delivered to us. We ported the source code from Arduino IDE to PlatformIO for better version management and faster uploads, debugging, etc. 

> :warning: **Warning:**<br>
> This repo is only to be used with the ESP32 version of the demo!

I highly recommend you go through the end documents for Quest sem 5, it contains important hardware and software documentation.

## Setup
To start developing install Platform.io in combination with Visual Studio Code
- [Visual Studio Code](https://code.visualstudio.com/)
- [PlatformIO](https://platformio.org/)
- [CH340 Drivers](https://learn.sparkfun.com/tutorials/how-to-install-ch340-drivers/all) (you probably have these already)

You should then be able to open and compile the project. 

## Some things to keep in mind
- The boards and the KPI units are linked by MAC address, keep this in mind when flashing the boards because you might flash the wrong MAC. Both MAC addresses for the KPI units can be found and changed in `src/espnow_iomodule.hpp`
- All of the utility building do not work and still require additional work (IO-Expanders, EEPROM Programming, etc.)

- The main branch of the repository should be working, if it doesn't, try to reset to `bf1cb6f` on the `freek-edtiz` branch.
- Some work has been made to get the interconnect cable working, these changes have been pushed onto the `freek-editz` branch.


## Contact
If you need any help with setup in the beginning of the next Quest period, don't hesitate to contact me or Freek.
- [Arne](mailto:arne.vaniterson@student.hu.nl)
- [Freek-Jan](mailto:freek-jan.vernhout@student.hu.nl)

(Please replace these with your own during project handoff)

---
<br>
Thank you for reading and good luck. 

Quest Team Sem 5 2023-2024