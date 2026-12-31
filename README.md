# pico-toaplan

**pico-toaplan** is an emulator of four arcade games by Toaplan, **Truxton** (1988), **Hellfire** (1989), **Zero Wing** (1989) and **Out Zone** (1990), for RP2350-based microcontroller boards, with video and audio over HDMI. Besides HDMI, LCD screens are supported, starting with the [Fruit Jam Touch Deck](#fruit-jam-touch-deck) and the [PicoPocket handhelds](#picopocket-and-picopocket-royale). It emulates the board the four games share: a Motorola 68000 main CPU at 10 MHz, a Z80 at 3.5 MHz that reads the controls and plays the music, a Yamaha YM3812 sound chip, and Toaplan's two video chips, the BCU with four scrolling tile layers and the FCU with the sprites. The emulation is based on the toaplan1 driver of [MAME](https://www.mamedev.org/) with MAME's Toaplan video devices, the 68000 core [Musashi](https://github.com/kstenerud/Musashi), MAME's Z80 core, and emu8950 for the YM3812.

It runs on the [Adafruit Fruit Jam](https://www.adafruit.com/product/6200), the [Pimoroni Pico Plus 2](https://shop.pimoroni.com/products/pimoroni-pico-plus-2?variant=42092668289107) or a Raspberry Pi Pico 2 with the Adafruit DVI breakout, the [Murmulator M2](https://murmulator.ru), the [Adafruit Feather RP2350 with HSTX Port](https://www.adafruit.com/product/6130), the [Olimex RP2040-PICO-PC](https://www.olimex.com/Products/MicroPython/PICO/RP2040-PICO-PC/) with a Pimoroni Pico Plus 2 or a Raspberry Pi Pico 2, the [Pico Computer 3](https://github.com/UKTailwind/Pico-Computer-3), and the [PCB for the Waveshare RP2350-PiZero](https://github.com/PicoPlus-devel/pico-infonesPlus#pcb-with-waveshare-rp2350-pizero); see [Supported hardware](#supported-hardware). PSRAM is optional: on a board without it, the games run from the board's flash memory; see [Boards without PSRAM](#boards-without-psram).

The Adafruit Fruit Jam can also be used with the [Fruit Jam Touch Deck 2.8"](https://www.adafruit.com/product/6562) display instead of a monitor; see [Fruit Jam Touch Deck](#fruit-jam-touch-deck). The [PicoPocket and PicoPocket Royale](#picopocket-and-picopocket-royale) handhelds, with a Raspberry Pi Pico 2, run it with their own display, buttons and speaker.

It uses the same menu, display, audio and controller framework as this family of emulators:

- NES: [pico-infonesPlus](https://github.com/PicoPlus-devel/pico-infonesPlus)
- Super Nintendo: [pico-snesPlus](https://github.com/PicoPlus-devel/pico-snesPlus)
- Sega Master System / Game Gear: [pico-smsplus](https://github.com/PicoPlus-devel/pico-smsplus)
- Game Boy / Game Boy Color: [pico-peanutGB](https://github.com/PicoPlus-devel/pico-peanutGB)
- Sega Mega Drive / Genesis: [pico-genesisPlus](https://github.com/PicoPlus-devel/pico-genesisPlus)
- OutRun: [pico-outrun](https://github.com/PicoPlus-devel/pico-outrun)
- 1943 and 1943 Kai: [pico-1943](https://github.com/PicoPlus-devel/pico-1943)
- Salamander and Lifeforce: [pico-salamander](https://github.com/PicoPlus-devel/pico-salamander)
- Double Dragon and Double Dragon II: [pico-ddragon](https://github.com/PicoPlus-devel/pico-ddragon)
- Contra: [pico-contra](https://github.com/PicoPlus-devel/pico-contra)
- Rastan: [pico-rastan](https://github.com/PicoPlus-devel/pico-rastan)
- Teenage Mutant Ninja Turtles and M.I.A.: [pico-tmnt](https://github.com/PicoPlus-devel/pico-tmnt)
- Golden Axe, Altered Beast and other System 16 games: [pico-system16](https://github.com/PicoPlus-devel/pico-system16)
- RoboCop: [pico-robocop](https://github.com/PicoPlus-devel/pico-robocop)
- RoboCop 2: [pico-robocop2](https://github.com/PicoPlus-devel/pico-robocop2)
- Bubble Bobble and Tokio: [pico-bublbobl](https://github.com/PicoPlus-devel/pico-bublbobl)
- Phoenix: [pico-phoenix](https://github.com/PicoPlus-devel/pico-phoenix)
- Moon Cresta: [pico-mooncresta](https://github.com/PicoPlus-devel/pico-mooncresta)
- Pac-Man, Galaga, 1942 and other games: [pico-galagino](https://github.com/PicoPlus-devel/pico-galagino)

**The ROM sets are not included and must be supplied by the user.** They are copyright Toaplan and are not distributed with this project.

**updateAll can download the ROM sets.** updateAll, the ROM set installer included in every release as `updateAll.exe` (Windows; a Python version for Linux and macOS is available in pico-bootLoader), downloads the four sets from a third-party database when they are not at hand and installs them on the SD card. The user remains responsible for holding the rights to the sets. See [Game data](#game-data).

The emulator can also be started from [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader), where it appears in the Arcade category.

> [!WARNING]
> **Zero Wing flashes the whole screen red.** The original game shows a solid red frame every time an enemy is destroyed, which in busy scenes happens several times a second. Flashing of this kind can trigger seizures in people with photosensitive epilepsy. This emulator leaves the flash out by default. The *Kill flash* setting in Zero Wing's settings menu turns it back on; see [DIP switches](#dip-switches). Keep it off when people with photosensitive epilepsy may play or watch.

***

## Getting started

1. **Flash the emulator.** Download the `.uf2` for your board from the [Releases](https://github.com/PicoPlus-devel/pico-toaplan/releases) page; the possible configurations are listed under [Supported hardware](#supported-hardware), with the file name for each board and a link to the wiring instructions. Hold BOOTSEL, connect the board over USB, and copy the `.uf2` onto the `RP2350` drive that appears.
2. **Prepare the SD card.** Format a microSD card as FAT32 (recommended) or exFAT. The board creates the folders `/roms/arcade/ZEROWING`, `/roms/arcade/HELLFIRE`, `/roms/arcade/OUTZONE` and `/roms/arcade/TRUXTON` the first time it starts with the card inserted, and shows which files are missing.
3. **Copy the ROM sets.** Copy MAME's `zerowing.zip`, `hellfire.zip`, `outzone.zip` and `truxton.zip` into the folder of the same name, with a card reader or through [USB drive mode](#usb-drive-mode) from the screen that reports the missing files. One game is enough. The ROM sets are not part of this project, and holding the rights to them is the user's responsibility; [Game data](#game-data) describes which versions are accepted and how the files are recognised, and how `updateAll`, included in every release, installs the sets from a Windows computer.
4. **Play.** Insert the card and power on the board. With more than one game on the card, a carousel shows the title screen of each with its name and version to the right of it, the selected game in colour in the middle: **UP** and **DOWN** move one game, **LEFT** and **RIGHT** three, and **A** or **START** starts the selected one, and **SELECT** opens the settings menu. The bottom line shows the buttons with the names they have on the connected controller, such as O on a DualShock 4. With **Pictures in list** turned off in the settings menu, the carousel is a list of names only. The game played last is preselected; the carousel waits until a game is chosen. When pico-bootLoader's attract mode starts the emulator, the carousel runs on to a randomly chosen game, which blinks and then starts; any button stops it. Loading takes one to two seconds. Press **SELECT** to insert a coin and **START** to start a game.

***

## Screenshots

The [graphical menu](#graphical-menu) of the program:

<table>
  <tr>
    <td><img width="250" alt="The splash screen, with an arcade cabinet and the credits" src="docs/screenshots/menu-splash.png" /></td>
    <td><img width="250" alt="The game list, with the title screens of the games" src="docs/screenshots/menu-list.png" /></td>
    <td><img width="250" alt="The settings menu over a running game" src="docs/screenshots/menu-settings.png" /></td>
  </tr>
  <tr>
    <td align="center">Splash screen</td>
    <td align="center">Game list</td>
    <td align="center">Settings over the running game</td>
  </tr>
</table>

The games as the emulator draws them. The pictures were captured with the [host test harness](#host-test-harness), which runs the same emulation as the firmware: Zero Wing's and Hellfire's 320 x 240 picture, and Out Zone and Truxton upright, as the board shows them with *Tate mode* off. `tools/screenshots.sh` makes them again from your own ROM sets.

<table>
  <tr>
    <td><img width="280" alt="Zero Wing: the title screen, the silver and gold Zero Wing logo above the Toaplan logo" src="docs/screenshots/zerowing-title.png" /></td>
    <td><img width="280" alt="Zero Wing: the player's ship flying away from a mothership that breaks apart in red explosions" src="docs/screenshots/zerowing-play1.png" /></td>
    <td><img width="280" alt="Zero Wing: the player's ship and two option pods firing blue lasers at grey and purple alien creatures" src="docs/screenshots/zerowing-play2.png" /></td>
  </tr>
  <tr>
    <td><img width="280" alt="Hellfire: the title screen, the flame-filled Hellfire logo above the Toaplan name" src="docs/screenshots/hellfire-title.png" /></td>
    <td><img width="280" alt="Hellfire: the player's ship launching in front of a large green battleship" src="docs/screenshots/hellfire-play1.png" /></td>
    <td><img width="280" alt="Hellfire: the player's ship among ringed saucers beside a purple nebula" src="docs/screenshots/hellfire-play2.png" /></td>
  </tr>
  <tr>
    <td><img width="210" alt="Out Zone: the title screen, the flaming Out Zone logo over the soldier in blue armour" src="docs/screenshots/outzone-title.png" /></td>
    <td><img width="210" alt="Out Zone: a large white explosion and two fireballs on a jungle battlefield as the soldier lands" src="docs/screenshots/outzone-play1.png" /></td>
    <td><img width="210" alt="Out Zone: the soldier firing in the jungle while fireballs burst at the top of the screen" src="docs/screenshots/outzone-play2.png" /></td>
  </tr>
  <tr>
    <td><img width="210" alt="Truxton: the title screen, the chrome Truxton logo on a skull emblem above the Taito logo" src="docs/screenshots/truxton-title.png" /></td>
    <td><img width="210" alt="Truxton: the player's red fighter flying up over a large green space fortress, firing" src="docs/screenshots/truxton-play1.png" /></td>
    <td><img width="210" alt="Truxton: the player's fighter firing a triple shot at a skull-faced alien and a red insect fighter" src="docs/screenshots/truxton-play2.png" /></td>
  </tr>
</table>

***

## Status and limitations

> [!NOTE]
> This is work in progress. The four games run with sound on the Adafruit Fruit Jam; the other boards need more testing.

Worth knowing before you start:

- **PSRAM is optional.** On a board with PSRAM, a game's data, 1.3 to 1.8 MB, is built there each time it starts. On a board without PSRAM, it is copied into the board's flash the first time it starts. See [Boards without PSRAM](#boards-without-psram).
- **The games run at 60 Hz**, the refresh rate of the HDMI output, one frame of the arcade board per frame of the display. The arcade board runs at 57.61 Hz, and at 55.16 Hz for Out Zone, so the games run about 4% faster than in the arcade, and Out Zone about 9%. The sound chip keeps its pitch: it is rendered in real time.
- **Pictures are left out only when needed.** In busy scenes a frame sometimes takes longer than the display allows; the picture of that frame is then not drawn, while the game and its sound keep running at 60. On the Fruit Jam this happens for a few percent of the frames during play.
- **Out Zone and Truxton are vertical games.** With *Tate mode* off they are shown upright, between black borders; *Tate mode* shows them full screen for a monitor turned on its side. See [Tate mode](#tate-mode).
- **Two players**, each with a controller. Zero Wing and Hellfire come in a 2P set, in which two players play at the same time, and a 1P set, in which they take turns.
- **No save states, and high scores are not kept.** A high score survives until the board is reset or powered off.
- **The DIP switches start at MAME's defaults.** They can be changed in the settings menu; see [DIP switches](#dip-switches). Zero Wing's red kill flash is off by default; see the warning above.
- Development and testing take place on the host test harness and on the Adafruit Fruit Jam. The other supported boards are built by the release workflow but need more testing. Running without PSRAM has been tested on the Fruit Jam with the *Disable PSRAM* setting.

***

## Game data

Four MAME sets are supported, most of them in several versions:

| Game | MAME set | SD card folder |
| --- | --- | --- |
| Zero Wing | `zerowing` (2P set), or its clones `zerowing1` (1P set) and `zerowingw` (2P set, Williams license) | `/roms/arcade/ZEROWING` |
| Hellfire | `hellfire` (2P set), or its clones `hellfire1` (1P set), `hellfire2a` (2P set, older) and `hellfire1a` (1P set, older) | `/roms/arcade/HELLFIRE` |
| Out Zone | `outzone`, or its clones `outzoneh` (harder), `outzonea` (old set) and `outzoneb` (older set) | `/roms/arcade/OUTZONE` |
| Truxton | `truxton` (Europe, US) | `/roms/arcade/TRUXTON` |

The versions of a game differ in the program ROMs. The first complete one is used, in the order of the table. MAME's `outzonec` (oldest set) and `outzonecv` (a Zero Wing board converted to Out Zone) are not offered. MAME's zips take about 0.6 MB each on the card, `outzone.zip` about 1.4 MB.

Copy a set to its folder in either form:

- **The zip as it is**: `zerowing.zip`, `hellfire.zip`, `outzone.zip`, `truxton.zip`. Merged, split and non-merged sets all work. In MAME's merged zips the clones are in subfolders of the archive; they are found there. A split clone set, such as `outzoneh.zip`, needs its parent's zip, `outzone.zip`, in the same folder.
- **The files, unzipped.** Subfolders named after the set or its clones (`zerowing`, `zerowing1`, ...), which unzipping commonly produces, are searched as well.

Files are recognised by their size and CRC32, so a corrupt or different file is never loaded, and their names do not matter. Unzipped files under their MAME names, as updateAll installs them, are found faster: their CRC32 is checked when the game is started rather than when the board starts. The PROMs in the zips are not needed. The board creates the four folders on first start.

**updateAll installs the sets.** `updateAll.exe`, a program for Windows 10 and 11, is included in every release of pico-toaplan, among the files at the end of the release page. It runs on a computer with the SD card inserted: it takes `zerowing.zip`, `hellfire.zip`, `outzone.zip` and `truxton.zip` from a folder of your choice, or downloads them when they are not there, and writes the sets, unzipped, into `/roms/arcade/ZEROWING`, `HELLFIRE`, `OUTZONE` and `TRUXTON`. It installs the two-player versions of Zero Wing, `zerowing`, and Hellfire, `hellfire`, the newer version of Out Zone, `outzone`, and Truxton, `truxton`. It is a single file and needs no installation. The program is not signed, so Windows may show "Windows protected your PC" the first time it is started; select **More info**, then **Run anyway**.

1. Start `updateAll.exe`. It selects a removable drive by itself; under **SD card**, check that it is the card, or choose another.
2. Under **Zip folder**, choose the folder with the MAME zips you already have, if any.
3. Under **Sets to install**, untick the sets that are not wanted. updateAll also installs the sets of other applications of this family, such as pico-galagino and pico-outrun; pico-toaplan needs only the sets **Zero Wing**, **Hellfire**, **Out Zone** and **Truxton**, or some of them. The **Status** column shows which sets are already complete on the card.
4. Select **Install**.

By default, zips that are not in the zip folder are downloaded from [ArcadeROMsDB_MiSTer](https://github.com/zakk4223/ArcadeROMsDB_MiSTer), a third-party database that is not part of this project. The user is responsible for holding the rights to the ROM sets, whether they are supplied as zips or downloaded. To use only your own zips, untick **Download missing files**.

updateAll is maintained in [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader), whose SD-card archive carries it as well. The same installer is also available there as a Python script, `updateAll.py`, for Linux and macOS, and as a PowerShell script, `updateAll.ps1`. The [updateAll README](https://github.com/PicoPlus-devel/pico-bootLoader/blob/main/updateAll/README.md) describes all three and their options.

When no version of any game is complete, the board shows a screen that names the missing files. **SELECT** opens the settings menu from that screen; its *USB drive mode* shows the SD card on a computer, so the ROM sets can be copied to it without removing the card. After leaving the menu, the board restarts and looks for the sets again.

***

## Supported hardware

An RP2350 board is required, and video must run over HSTX or go to the display of the [Fruit Jam Touch Deck](#fruit-jam-touch-deck) or of the [PicoPocket handhelds](#picopocket-and-picopocket-royale). PSRAM is optional; see [Boards without PSRAM](#boards-without-psram). Only the nine hardware configurations below are built; the build stops with an error for RP2040 boards and for the configurations that use the bit-banged PicoDVI driver.

| HW_CONFIG | Hardware | Binary |
| --- | --- | --- |
| 2 | [Pimoroni Pico Plus 2](https://shop.pimoroni.com/products/pimoroni-pico-plus-2?variant=42092668289107) with the [Adafruit DVI Breakout](https://www.adafruit.com/product/4984) and a microSD breakout, on a breadboard or on the [PicoNES PCB](https://github.com/PicoPlus-devel/pico_shared/blob/main/PCB/README.md). A Raspberry Pi Pico 2, which has no PSRAM, runs the games from flash. | `picoToaplan_AdafruitDVISD_pico2_arm.uf2` |
| 8 | [Adafruit Fruit Jam](https://www.adafruit.com/product/6200) | `picoToaplan_AdafruitFruitJam_arm_piousb.uf2` |
| 13 | [Murmulator M2](https://murmulator.ru) | `picoToaplan_MurmulatorM2_arm.uf2` |
| 14 | [Adafruit Feather RP2350 with HSTX Port](https://www.adafruit.com/product/6130), with or without PSRAM, TLV320DAC3100 I2S DAC and microSD breakout | `picoToaplan_AdafruitFeatherRP2350_TLV320DAC3100_arm_piousb.uf2` |
| 15 | [Olimex RP2040-PICO-PC](https://www.olimex.com/Products/MicroPython/PICO/RP2040-PICO-PC/) with a Pimoroni Pico Plus 2 or a Raspberry Pi Pico 2 | `picoToaplan_OlimexPicoPC_arm.uf2` |
| 17 | [Pico Computer 3](https://github.com/UKTailwind/Pico-Computer-3) | `picoToaplan_PicoComputer3_arm.uf2` |
| 18 | [PCB for the Waveshare RP2350-PiZero](https://github.com/PicoPlus-devel/pico-infonesPlus#pcb-with-waveshare-rp2350-pizero) | `picoToaplan_WaveShareRP2350PiZeroLiuPCB_arm_piousb.uf2` |
| 19 | [Adafruit Fruit Jam](https://www.adafruit.com/product/6200) with the [Fruit Jam Touch Deck 2.8"](https://www.adafruit.com/product/6562) | `picoToaplan_AdafruitFruitJamTouchDeck_arm_piousb.uf2` |
| 20 | [PicoPocket](https://github.com/Megazoids-Hut/PicoPocket) and [PicoPocket Royale](https://github.com/Megazoids-Hut/PicoPocket-Royale) handhelds with a Raspberry Pi Pico 2 | `picoToaplan_PicoPocket_arm.uf2` |

Notes per configuration:

- **HW_CONFIG 8**: no additional hardware is required apart from one or two USB game controllers. Button 2 switches the NeoPixel VU meter on and off.
- **HW_CONFIG 14**: the Feather RP2350 is sold [with 8 MB PSRAM onboard](https://www.adafruit.com/product/6130) and [without PSRAM](https://www.adafruit.com/product/6000). The variant without PSRAM runs the games from its 8 MB of flash, which has room for every game, or uses a PSRAM chip when one is soldered onto the board.
- **HW_CONFIG 15**: a standard Raspberry Pi Pico 2 runs the games from flash; its 4 MB, less the 260 KB that pico-launcher keeps at the end, have room for every game. A board with 8 MB of PSRAM uses it, with its chip select on GPIO 8 or GPIO 47. A NES or SNES controller can be connected to the UEXT connector: clock on GPIO 5, latch on GPIO 9 and data on GPIO 20.
- **HW_CONFIG 17**: the Pico Computer 3 has 8 MB of PSRAM on the board. Up to two NES or SNES controllers and a Wii Classic controller connect to its I/O header H4; see [Pico Computer 3](https://github.com/PicoPlus-devel/pico-infonesPlus#pico-computer-3) in the pico-infonesPlus readme.
- **HW_CONFIG 18**: a PCB for the [Waveshare RP2350-PiZero](https://www.waveshare.com/rp2350-pizero.htm), designed by Liu Szuping ([szuping](https://github.com/szuping)). Without PSRAM the games run from flash. PSRAM is optional and has to be soldered onto the RP2350-PiZero; a board that combines it with a non-Winbond flash chip needs the [flash_config fix](https://github.com/PicoPlus-devel/pico-infonesPlus#psram-with-a-non-winbond-flash-chip) first. During play, some TVs and monitors lose the picture for a few seconds at a time, while others show it without interruption. This is a limitation of the RP2350-PiZero at 384 MHz. See [PCB with Waveshare RP2350-PiZero](https://github.com/PicoPlus-devel/pico-infonesPlus#pcb-with-waveshare-rp2350-pizero) in the pico-infonesPlus readme.
- **HW_CONFIG 19**: the Adafruit Fruit Jam with the [Fruit Jam Touch Deck 2.8"](https://www.adafruit.com/product/6562) display in place of a monitor; see [Fruit Jam Touch Deck](#fruit-jam-touch-deck).
- **HW_CONFIG 20**: the PicoPocket and PicoPocket Royale handhelds; see [PicoPocket and PicoPocket Royale](#picopocket-and-picopocket-royale).
- **Audio** is sent over HDMI by default. Configurations 8, 13, 14, 17 and 18 also have an I2S audio output, selected with *External Audio* in the settings menu; on the Fruit Jam, plugging in headphones selects it automatically. Configuration 2 has HDMI audio only. Configuration 15 plays the sound through HDMI and the board's audio jack at the same time. Configuration 19 has no HDMI output and always plays the sound through the speaker or the headphone jack of the Fruit Jam, configuration 20 through the speaker of the handheld (on the PicoPocket Royale also its headphone jack).

### Boards without PSRAM

A game's data does not fit in the internal SRAM of the RP2350. On a board with PSRAM it is built there each time the game starts. On a board without PSRAM, such as a Raspberry Pi Pico 2, it is copied into the board's flash memory, after the program, the first time the game is started: a screen shows the progress of the copy, the board restarts, and the game starts. Later starts use the copy and take a fraction of a second. The flash holds one game at a time; starting another game copies that one over it. On the Adafruit Fruit Jam, with its PSRAM switched off by the *Disable PSRAM* setting, the copy of Out Zone took 13 seconds, and the game ran from flash; its heaviest scenes, which drop frames with PSRAM as well, dropped a few more.

The flash a game needs:

| Game | Flash |
| --- | --- |
| Truxton | 1344 KB |
| Hellfire | 1344 KB |
| Zero Wing | 1600 KB |
| Out Zone | 1856 KB |

A board with 4 MB of flash, such as the Raspberry Pi Pico 2, also when it is in a PicoPocket handheld, has room for about 3 MB after the program, enough for every game.

Started from pico-bootLoader, the program sits 512 KB further into flash, so the room is 512 KB less, and every game still fits. Another application that the loader writes into flash can overwrite the copy, which is then made again the next time the game starts. The loader's attract mode starts the emulator on boards without PSRAM as well; it picks only games that fit, and copies the game it picks first when that game is not in flash.

For wiring and assembly instructions, see the setup sections of the [pico-infonesPlus README](https://github.com/PicoPlus-devel/pico-infonesPlus#setup). Flashing works the same for every board: hold BOOTSEL while connecting the board over USB, then copy the `.uf2` file onto the USB drive that appears.

***

## Overclocking

All nine configurations run at **384 MHz at 1.35 V**, as pico-salamander and pico-outrun do. The clock is fixed, and the *Overclock* entry of the settings menu is not shown. The 68000, the Z80 and the drawing run on the first core; the second core feeds the display and renders the YM3812 in between, a frame behind. When a frame takes longer than the display allows, its picture is left out (see [Status and limitations](#status-and-limitations)), so the game and its sound keep their speed.

Use this software at your own risk. I am not responsible in any way for damage to your board and/or connected peripherals caused by using this software or by incorrect wiring or voltages.

***

## Fruit Jam Touch Deck

<img src="docs/images/TouchDeck.jpg" width="400" alt="The Fruit Jam Touch Deck 2.8-inch display (Rev A) on a Fruit Jam">

The [Adafruit Fruit Jam Touch Deck 2.8"](https://www.adafruit.com/product/6562) is a 320 x 240 display that plugs onto the Fruit Jam and is used instead of a monitor. There is no HDMI output. Flash `picoToaplan_AdafruitFruitJamTouchDeck_arm_piousb.uf2` instead of the Fruit Jam binary.

- Zero Wing and Hellfire are shown as on a monitor, one pixel of the game to one pixel of the display.
- Out Zone and Truxton, with *Tate mode* off, are shown upright, and all lines of their picture are scaled to the 240 lines of the display; a line of the display that falls between two lines of the picture shows a mix of both. *Bottom left* and *Bottom right* show them one pixel of the game to one pixel of the display, for the Fruit Jam turned on its side as described for a monitor; see [Tate mode](#tate-mode).
- The settings menu does not offer the screen mode, the scanline type, *External Audio* or the overscan fix for the menus: the display has no scanlines and no overscan, and the sound always comes from the speaker or the headphone jack of the Fruit Jam.
- The touch screen and the buttons of the Touch Deck are not used.
- The USB-C port of the Fruit Jam appears on a computer as a serial port that carries the emulator's log messages, and in [USB drive mode](#usb-drive-mode) also as a drive.

***

## PicoPocket and PicoPocket Royale

| PicoPocket | PicoPocket Royale |
|:--|:--|
| <img src="docs/images/PicoPocket.jpg" height="320" alt="A PicoPocket handheld"> | <img src="docs/images/PicoPocketRoyale.jpg" height="320" alt="A PicoPocket Royale with the pico-infonesPlus menu on its display"> |
| Photo: [Megazoid](https://github.com/Megazoids-Hut) | Photo: [Gavin Knight](https://github.com/DynaMight1124) |

The [PicoPocket](https://github.com/Megazoids-Hut/PicoPocket) and the [PicoPocket Royale](https://github.com/Megazoids-Hut/PicoPocket-Royale) are handhelds by Megazoid's Hut, built around a Raspberry Pi Pico or Pico 2. They have a 320x240 display, a D-pad, four buttons, a speaker and a microSD card slot. The PicoPocket is also described on [Hackster.io](https://www.hackster.io/megazoid/picopocket-cb00f7). Both use the same file, `picoToaplan_PicoPocket_arm.uf2`. This emulator needs an RP2350, so it runs only on the Pico 2 versions of the handhelds.

- **Controls:** the D-pad, A and B are the controller of player 1, with the buttons of a NES controller: **B** is button 1 (fire) and **A** is button 2. X (top left) is SELECT, which inserts a coin, and Y (top right) is START, so X + Y opens the settings menu.
- **Picture:** as on the [Fruit Jam Touch Deck](#fruit-jam-touch-deck), and the settings menu leaves out the same entries. The display takes about 19 ms to receive a picture, so it shows about 52 pictures per second; the game itself keeps its full speed.
- **Colors:** the display of the PicoPocket (2 inch) needs its colors inverted, the display of the PicoPocket Royale (2.8 inch) does not. Colors are not inverted by default. If the picture looks like a photographic negative, set **Invert Colors** in the settings menu to ON. The choice is stored in `/lcd.txt` on the SD card and applies to every emulator and to [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader). The file can also be written on a computer: the line `INVERT=1` inverts the colors, `INVERT=0` does not.
- **Sound:** through the speaker, and on the PicoPocket Royale also through the headphone jack. *Volume* in the settings menu sets the level.
- **No PSRAM:** a game is copied into the handheld's flash the first time it starts; see [Boards without PSRAM](#boards-without-psram). All four games fit in 4 MB of flash, also when the emulator is started from pico-bootLoader.

***

## SD card setup

The SD card holds the ROM sets and the settings, and is required.

1. **The ROM sets.** Format the card as FAT32 (recommended) or exFAT and copy the sets into `/roms/arcade/ZEROWING`, `/roms/arcade/HELLFIRE`, `/roms/arcade/OUTZONE` and `/roms/arcade/TRUXTON`; see [Game data](#game-data). The folders are created automatically on first start.
2. **Settings.** Screen mode, audio output, *Tate mode* and the other options of the settings menu are stored in `/settings_ARC.dat` in the root of the card. The file is shared by all arcade games of this family. The DIP switches are kept per game in `/SAVES/TOAPLAN` (`ZEROWING.DIP`, `HELLFIRE.DIP`, `OUTZONE.DIP`, `TRUXTON.DIP`), and the game chosen last in `/SAVES/TOAPLAN/LASTSET.TXT`.

There are no save files: the games have no save states, and high scores are not written to the card.

***

## Graphical menu

<img src="docs/screenshots/menu.png" alt="The splash screen, the game list, the settings over a running game and the list with another game selected">

- The game list, the settings and the messages have the same look, with the colors selected with **Theme** in the settings menu: *Dark*, *Light* or *NES grey*. The settings open in a panel; during a game, the game remains visible around and through it.
- Changed settings are saved when the settings are closed, also when that is done with an entry such as *Reset Game*. **UNDO** takes back the changes made since the settings were opened, and **DEFAULT** restores the default values; SELECT goes to these two buttons. A change that restarts the board or the game asks for confirmation first.
- The monitor of the cabinet on the splash screen shows a title screen and a few seconds of the game, repeated for as long as the splash screen is shown.
- A short tune is played with the splash screen, and the line under the title ends in a firework on its last chord. The game list then opens as a circle from the firework. The tune starts 4 seconds after the video signal, because a monitor needs a few seconds before it shows a picture. Any button closes the splash screen and ends the tune. The tune can be turned off with **Startup tune** in the settings menu. The splash screen is not shown when the emulator is started from pico-bootLoader.
- With **Pictures in list** in the settings menu, opened from the game list, the title screens in the list are turned on or off.
- While a game is read from the SD card into PSRAM, its title and a progress bar are shown.
- With **Button clicks** in the settings menu, a short click is heard when a button is pressed in the game list or the settings. It is off by default.
- **System info** in the settings menu shows the version, the board the program was built for, a QR code that links to this repository, and the available space and size of the SD card, the flash memory, the internal SRAM and PSRAM.

***

## USB drive mode

The SD card can be handed to a computer as an ordinary USB mass storage device, so the ROM sets can be copied onto it without moving the card to a card reader.

Open the settings menu (**SELECT** in the carousel, **SELECT + START** during a game), select **USB drive mode**, and connect the board's USB port to a computer. The card is unmounted and appears on the computer as a removable drive. Copy or delete files, then eject the drive on the computer: the card is remounted and the game resumes.

**B** also leaves the screen. If no computer has claimed the drive within twenty seconds, it closes by itself. The entry is also available on the screen that reports missing game data; after leaving the menu from that screen, the board restarts and looks for the sets again.

On the Fruit Jam with the [Touch Deck](#fruit-jam-touch-deck) (HW_CONFIG 19), the USB-C port is also the serial port for log messages. Entering and leaving USB drive mode disconnects and reconnects the port for about a second, as the drive is added to it and removed again.

***

## Controllers

| Controller | What works |
| --- | --- |
| USB gamepad (XInput, DualShock 4 / DualSense, generic HID, 8BitDo) | Everything. The *Button Layout* setting chooses the buttons; see [In-game controls](#in-game-controls). |
| USB keyboard | Everything: the arrow keys move, **Z** or **V** is button 1 (fire), **X** or **C** is button 2, **S** is Start and **A** is Coin. In the menus, Enter selects and Esc goes back. |
| SNES controller on the GPIO port | Everything. |
| NES controller (USB or GPIO port) | Everything: **B** is button 1 (fire) and **A** is button 2. |
| Buttons of the PicoPocket handhelds | As the NES controller, for player 1. **X** (top left) is Select and **Y** (top right) is Start; see [PicoPocket and PicoPocket Royale](#picopocket-and-picopocket-royale). |
| Wii Classic / SNES-Classic-mini pad (I2C port) | Everything, with the same button labels as the SNES controller. Player 1 only. |

The first USB controller or keyboard, the controller on the first GPIO port, the Wii Classic controller and the buttons of the PicoPocket handhelds are combined into player 1; the second USB controller and the controller on the second GPIO port into player 2.

***

## In-game controls

The cabinets have an eight-way joystick and two buttons for each player. Button 1 fires in every game. Button 2 is the bomb in Out Zone and Truxton, changes the direction of fire in Hellfire, and works the tractor beam in Zero Wing, which catches an enemy to use as a shield and throws it.

On a NES controller, **B** fires and **A** is button 2. On a controller with four face buttons (SNES, Xbox, PlayStation, Wii Classic), the *Button Layout* setting in the settings menu chooses the buttons, as in pico-infonesPlus. **NES**, the default, uses them as a NES controller: the bottom button fires and the right one is button 2; the left button also fires and the top one is also button 2. **SNES** uses them as SNES games do: the left button fires and the bottom one is button 2; the right button also fires and the top one is also button 2. All arcade games share the setting.

| Action | NES controller | Button Layout SNES | Button Layout NES | Keyboard |
| --- | --- | --- | --- | --- |
| Button 1: fire | B | Y or A | B or Y | Z or V |
| Button 2: bomb, direction of fire, tractor beam | A | B or X | A or X | X or C |

The two layout columns name the buttons as on a SNES controller. On an Xbox pad, SNES Y, B, A and X are X, A, B and Y; on a PlayStation pad they are Square, Cross, Circle and Triangle.

| Action | SNES / Wii Classic | Xbox pad | PlayStation pad | Keyboard |
| --- | --- | --- | --- | --- |
| Move | D-pad | D-pad | D-pad | Arrow keys |
| 1 player start | Start | Menu | Options | S |
| 2 player start | Start on the second controller | Menu on the second controller | Options on the second controller | - |
| Insert a coin | Select (on release) | View | Share | A |
| Frame rate display on/off | Start + A | Menu + B | Options + Circle | S + X |
| Settings menu | Select + Start | View + Menu | Share + Options | A + S |

A coin is inserted when SELECT is released, and only when no other button was pressed while it was held, so opening the settings menu does not insert a coin. Each controller's SELECT feeds its own coin slot. While START is held, A switches the frame rate display (in the top left corner of the screen) on or off. Button 1 (fire) has a rapid fire setting, *Rapid Fire on B*, named after the NES controller's button.

**SELECT + START** opens the settings menu while the game keeps its state; in the carousel, **SELECT** alone does. It offers the screen mode (with or without scanlines) and the scanline type, *Tate mode* (Out Zone and Truxton only), the frame rate display, audio on/off, the button layout, rapid fire on B, the external audio output on boards that have one, the volume of the speaker or audio jack on the Fruit Jam, the Feather RP2350 with the TLV320DAC3100, the Olimex RP2040-PICO-PC and the PicoPocket handhelds (a short tune plays while it is selected), *Invert Colors* on the PicoPocket handhelds, the NeoPixel VU meter on the Fruit Jam, *Reset Game*, *Quit game* (back to the menu that chooses a game, when more than one is on the card), the controller test screen, [USB drive mode](#usb-drive-mode), BOOTSEL mode, the [theme, startup tune and button clicks](#graphical-menu) of the menu, *System info*, the overscan fix for the menus and the [DIP switches](#dip-switches) of the game. When started from pico-bootLoader, it also offers *Return to boot loader*. Changes are saved when the menu is closed, see [Graphical menu](#graphical-menu).

### Tate mode

The monitors of Out Zone and Truxton were turned on their side. With *Tate mode* off, the picture is shown upright in the middle of the screen. *Bottom left* and *Bottom right* show it full screen, for a monitor turned on its side: *Bottom left* for one turned clockwise, *Bottom right* for one turned the other way. Zero Wing and Hellfire are horizontal; the setting is not shown for them.

### DIP switches

While a game is running, the settings menu also lists its DIP switches, under a heading of their own. A changed switch restarts the game; the menu asks for confirmation first. **DEFAULT** selects MAME's defaults. The choices are kept per game and version, in `/SAVES/TOAPLAN` on the SD card.

Zero Wing:

| Setting | Choices |
| --- | --- |
| Coin A, Coin B | 1 coin 1 credit, 2 coins 1 credit, 2 coins 3 credits, 1 coin 2 credits |
| Demo sounds | On, Off |
| Difficulty | Easy, Normal, Hard, Very hard |
| Bonus life | 200K 700K 500K+, 500K 1500K 1000K+, 500K only, None |
| Lives | 2, 3, 4, 5 |
| Kill flash | On, Off (default Off) |

*Kill flash* is not a switch of the arcade board but a setting of this emulator. It decides whether the red frame that the game shows when an enemy is destroyed is drawn; see the warning at the top of this README. It applies at once, without restarting the game.

Hellfire:

| Setting | Choices |
| --- | --- |
| Coin A | 1 coin 1 credit, 2 coins 1 credit, 3 coins 1 credit, 4 coins 1 credit |
| Coin B | 1 coin 2 credits, 1 coin 3 credits, 1 coin 4 credits, 1 coin 6 credits |
| Demo sounds | On, Off |
| Difficulty | Easy, Normal, Hard, Very hard |
| Bonus life | 70K 270K 200K+, 100K 350K 250K+, 100K only, 200K only |
| Lives | 2, 3, 4, 5 |

Out Zone:

| Setting | Choices |
| --- | --- |
| Coin A | 1 coin 1 credit, 2 coins 1 credit, 3 coins 1 credit, 4 coins 1 credit |
| Coin B | 1 coin 2 credits, 1 coin 3 credits, 1 coin 4 credits, 1 coin 6 credits |
| Demo sounds | On, Off |
| Difficulty | Easy, Normal, Hard, Very hard |
| Bonus life | Every 300K, 200K and 500K, 300K only, None |
| Lives | 1, 2, 3, 5 |

Truxton:

| Setting | Choices |
| --- | --- |
| Coin A | 1 coin 1 credit, 2 coins 1 credit, 3 coins 1 credit, 4 coins 1 credit |
| Coin B | 1 coin 2 credits, 1 coin 3 credits, 1 coin 4 credits, 1 coin 6 credits |
| Demo sounds | On, Off |
| Difficulty | Easy, Normal, Hard, Very hard |
| Bonus life | 50K 200K 150K+, 70K 270K 200K+, 100K only, None |
| Lives | 2, 3, 4, 5 |
| Continue | Yes, No |

The territory jumpers keep MAME's default. The test modes, the cocktail table and its flipped picture are not offered.

***

## Building from source

Requirements: the Raspberry Pi Pico SDK (`PICO_SDK_PATH`), Pico-PIO-USB (`PICO_PIO_USB_PATH`) for the configurations that use it, the `arm-none-eabi` toolchain and `picotool`.

```sh
git clone --recursive https://github.com/PicoPlus-devel/pico-toaplan.git
cd pico-toaplan
./bld.sh -c 8 -2        # one configuration: HW_CONFIG 8 (Fruit Jam)
./bld.sh -b -c 8 -2     # the same, built for pico-bootLoader (releases_bl/)
./buildAll.sh           # every supported configuration (releases/)
./bld.sh -h             # all options
```

Every configuration must be built with `-2` (RP2350). `EXTRA_CMAKE_ARGS=-DTP_FRAME_STATS=1` prints over the serial console, every five seconds, the frame rate, the pictures drawn, the time a frame takes per part (the 68000, the Z80, the YM3812, drawing the layers and the sprites), the time left before the display needs the next frame and the HDMI audio queue. The printout itself holds the first core for about two frames, which is heard as a short gap in the sound every five seconds; the normal build has none.

Four more options are for testing the flash copy of [Boards without PSRAM](#boards-without-psram). `-DFLASH_STORE_TEST=1` runs the games from the flash copy on a board with PSRAM as well. `-DFLASH_STORE_LIMIT_KB=3072` gives the copy no more flash than a Raspberry Pi Pico 2 has. `-DTP_FORCE_SET=OUTZONE` starts that game, by its folder name, after ten seconds in the carousel. In a build for pico-bootLoader (`-b`), `-DFLASH_STORE_ATTRACT_TEST=1` makes every start from the loader's menu behave as a start by its attract mode.

Generated files are checked in, so the build does not need Python. `toaplan/musashi/m68kops.c` holds Musashi's 68000 opcode handlers with the dispatch tables of `tools/m68k_dispatch.py` in place of the jump table Musashi builds at run time; the script also marks the handlers the games run most (`toaplan/musashi/hot_handlers.txt`, from the host harness's `--profile`) for placement in SRAM. `toaplan/cpu/z80_ops.h`, the Z80's instructions, is generated from MAME's instruction list `toaplan/cpu/z80.lst`:

```sh
cd /path/to/Musashi && gcc -o m68kmake m68kmake.c && ./m68kmake . m68k_in.c && cd -
tools/m68k_dispatch.py /path/to/Musashi/m68kops.c toaplan/musashi --hot toaplan/musashi/hot_handlers.txt
tools/z80gen.py toaplan/cpu/z80.lst toaplan/cpu/z80_ops.h
```

The built-in screensaver image (`DefaultSS444.c`, `DefaultSS555.c`) is made from Zero Wing's title screen by `tools/mkdefaultss.py`, the screenshots of this README by `tools/screenshots.sh`, and the menu artwork of pico-bootLoader by `tools/mkartwork.py` from the pictures of `tools/capture_footage.sh`; all take the pictures from your own ROM sets through the host harness. The pictures of the game carousel (`carousel_art.c`) are made from each game's title screen by `tools/carousel_frames.sh` with pico_shared's `tools/mkcarousel.py`, also from your own ROM sets. The picture of the splash screen (`splash_picture.h`) is made from `assets/SplashPicture.png` with pico_shared's `tools/mkpicture8.py`; its cabinet shows the picture of Zero Wing from the carousel. The moving picture on the cabinet's monitor is made by the same tool from frames of Zero Wing, captured with the host harness. `tools/mkupdateall.py` writes the sets into pico-bootLoader's `updateAll/updateAll.json` from the ROM table, `toaplan/tp_sets.c`.

### Host test harness

The emulated board in `toaplan/` is plain C without Pico dependencies, and also builds for Linux. `hosttest/build.sh` builds `hosttest/tp_host`, which runs a game on a PC, writes frames as PPM (also as the upright or turned view, `--view`) and the sound as WAV, writes a checksum of the RAM (`--hash`) or of the picture in every view (`--fbhash`) per frame, counts the 68000's opcode handlers for the hot list (`--profile`), or plays it live in a window with SDL2 (`--live`). Built with `DEFS=-DTP_Z80_COUNT=1`, it also counts what the Z80 runs. Run it without arguments for its usage; the options are described at the top of `hosttest/tp_host.c`. With `--store`, `tp_host` copies the set into a simulated flash, as a board without PSRAM does, checks the copy against the data built for PSRAM, and runs the game from it.

```sh
hosttest/build.sh
./hosttest/tp_host ~/roms/arcade zerowing 1200 200 out --wav out/zerowing.wav
./hosttest/tp_host ~/roms/arcade truxton --live
```

***

## Credits and licence

- pico-toaplan, and the [pico_shared](https://github.com/PicoPlus-devel/pico_shared) framework it is built on: [Frank Hoedemakers](https://github.com/fhoedemakers), who also maintains the sister projects listed at the top of this README.
- toaplan1 driver: the MAME project, by Darren Olafson, Quench and Stephane Humbert. Toaplan BCU, FCU and video controller devices: Darren Olafson and Quench. Toaplan inputs: Quench and Stephane Humbert. Z80 CPU core: Juergen Buchmueller and Andrei I. Holub. These parts are under the BSD-3-Clause licence.
- 68000 CPU core: Musashi, by Karl Stenerud; MIT licence. By way of pico-robocop2, pico-robocop, pico-system16, pico-tmnt, pico-rastan and pico-salamander.
- YM3812 emulation: emu8950, by Mitsutaka Okazaki, in Graham Sanderson's version for the RP2040 and RP2350; MIT licence. By way of pico-bublbobl, pico-robocop and pico-doom. The four games use the chip's rhythm mode, so it is rendered a sample at a time rather than with that version's fast rendering.
- See [toaplan/LICENSE](toaplan/LICENSE) for which file comes from where.
- The menu, HDMI driver, PSRAM allocator, SD card and controller code in pico_shared are shared with the sister projects. HSTX video driver and I2S audio: [@fliperama86](https://github.com/fliperama86) and [@frenskefrens](https://github.com/fhoedemakers). (S)NES and Wii controller support: [@PaintYourDragon](https://github.com/PaintYourDragon) and [Adafruit](https://www.adafruit.com). Olimex RP2040-PICO-PC support: [DnCraptor](https://github.com/DnCraptor). Pico Computer 3 support: [javavi](https://github.com/javavi).
- The ROM loader, the drawing in bands, the sound on the second core, the tall canvas of the vertical games and the host harness follow pico-bublbobl, pico-robocop2, pico-robocop, pico-system16, pico-tmnt, pico-rastan, pico-contra, pico-ddragon, pico-salamander, pico-1943 and pico-galagino.
- miniz (inflate and CRC32): Rich Geldreich and others; see the licence text in [third_party/miniz/miniz.c](third_party/miniz/miniz.c).
- updateAll, the ROM set installer included in the releases as `updateAll.exe`: [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader/tree/main/updateAll), under the GNU General Public License v3.0, built with miniz and cJSON (MIT licence). Its source is in that repository.

### Use of AI

The emulation core (the board's memory maps, the 68000 and Z80 glue, the video chips, the sound and the graphics decoding), the board glue and the host harness were developed by Frank Hoedemakers with the help of [Anthropic Claude](https://www.anthropic.com/claude) (Opus 5.5).

### Licence

The project is distributed under the GNU General Public License v3.0; see [LICENSE](LICENSE).

Truxton, Hellfire, Zero Wing and Out Zone are copyright 1988-1990 Toaplan; Truxton and Hellfire were released with Taito. This project is not affiliated with their rights holders or with the MAME project.
