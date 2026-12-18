# Otley Maker Space HUB75 LED top panel

Displays a digital clock on the (original) HUB75 LED panel that now sits on the top of the main one.

## How to setup

### Hardware

64x32 HUB75 LED panel.

ESP32 microcontroller.

The ESP32 is connected directly to the HUB75 panel using a custom PCB available from here: [Drive HUB75 LED panels using an ESP32-DEVKIT-V1 and SmartMatrix library](https://github.com/rorosaurus/esp32-hub75-driver). The Tindie store seems to be always out-of-stock. However, you can upload the free Gerber files to somewhere like [PCBWay](https://www.pcbway.com/) and have them manufactured. I ordered 5 PCBs for less than $10, including delivery.

### Software

The project uses [PlatformIO](https://platformio.org/). I use Visual Studio Code (VS Code) with the PlatformIO extension.

- Clone the Git repository (or download as a zip and unzip)
- Open the folder in VS Code, it should be recognised as a PlatformIO project
- Amend [platformio.ini](platformio.ini) if required
- Build the project: click ![PlatformIO: Build](img/build.png) on the toolbar or `Ctrl` + `Alt` + `B`

The first build will take a couple of minutes as all the required libraries are downloaded and compiled. Subsequent builds will only take a few seconds.

If all goes well, upload to your ESP32: click ![PlatformIO: Upload](img/upload.png) on the toolbar or `Ctrl` + `Alt` + `U`.

All the code is contained within [main.cpp](src/main.cpp).