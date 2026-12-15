# NSPanel Big

A big-button home page for the US Sonoff NSPanel (portrait), built on [NSPanel Easy](https://github.com/edwardtfn/NSPanel-Easy).

Everything NSPanel Easy does is still here: [ESPHome](https://esphome.io/) firmware, a [Home Assistant](https://www.home-assistant.io/) Blueprint
where you pick the entities, icons, names and actions, and all of its other pages. This repository adds a home page with a different look,
and three pages opened from it.

![Mockup of the lights page, the away page, its calendar and the home page](.github/assets/tiles_pages_mockup.png)

*Mockup of the pages. On the panel, the tiles show the icons and colors of your own entities.*

## The home page

- **Four big tiles**, one for each of the first four custom buttons of the home page. Touch a tile to toggle its entity,
  and press and hold it to open the entity's page.
- **A temperature bar** for the main climate entity. `-` and `+` change the target temperature,
  and the middle opens the climate page. Below the target, it shows the current temperature.
- **The two physical buttons**, each with its label and a bar that tells whether it is on or off.
- **At the top**, the clock and the date, the weather with the outdoor temperature, and the Wi-Fi icon.

Labels, icons, colors and what each button does are all set in the Blueprint, in Home Assistant.

## The lights page

One page for a group of lights of which only some can show colors:

- **A brightness slider and a power button** for one light entity, usually a group.
- **Eight color buttons, "White" and "Off white"** for another light entity: the light, or group of lights, able to show colors.
  "White" is a neutral white (4500 K) and "Off white" a warm one (2700 K), unless you change them.

In the Blueprint, under *Tiles home page - Lights and away pages*, select the two light entities, the eight colors
and the two whites. The page can be opened in two ways:

- **From a physical button:** in the Blueprint's hardware buttons settings, select the lights of the slider as the entity
  of the left or right button, and keep its hold assignment on "Default". Holding the button, or touching its label
  at the bottom of the home page, opens the lights page.
- **From a tile:** select the lights of the slider on one of the four home buttons. Touching its tile turns them on and off,
  and pressing and holding it opens the lights page.

Touching a button's label always does what holding that button does, so it also works with a custom hold action.

## The away page

Tells Home Assistant that nobody is home, and until when, so your automations can react:

- **1 h, 4 h, 8 h and 12 h** set away for that long, and **Pick a return date** opens a calendar for longer.
- **Run vacuum** starts the vacuum when away is set. It is on every time the page opens, and can be turned off first.
- **I'm back** ends away. The page also follows Home Assistant, when an automation ends away (or starts it).

It uses two helpers, created in Home Assistant under *Settings > Devices & services > Helpers*:

| Helper | Type | What the panel does |
| --- | --- | --- |
| Away | Toggle | Turned on when away is set, and off by "I'm back". |
| Away until | Date and/or time, with **date and time** | Set to the return time, just before the toggle turns on. A date picked on the calendar is set at 00:00. |

In the Blueprint, under *Tiles home page - Lights and away pages*, select the two helpers and, optionally, the vacuum.
Then select the Away toggle on one of the four home buttons: touching its tile opens the away page,
and its icon shows whether away is on.

In your automations, use the toggle as trigger or condition, and the date and time helper as a time trigger,
for example to turn the toggle off when the return time comes.

## Installing

The step-by-step instructions are in [INSTALL.md](INSTALL.md). In short, install the panel as described in the
[NSPanel Easy documentation](docs/README.md), with these differences:

1. **Firmware:** point the packages of your ESPHome configuration to this repository, and add these substitutions:

   ```yaml
   substitutions:
     home_page_tiles: "true"
     ref_url: https://github.com/ameyer-obj/NSPanel-Big
     ref_name: main
     nextion_update_base_url: "https://raw.githubusercontent.com/ameyer-obj/NSPanel-Big/main/hmi"
   ```

2. **Display:** the page is in the `hmi/nspanel_portrait.tft` file of this repository, which the `nextion_update_base_url` substitution
   above points to. After installing the firmware, press **Update TFT display** on the panel's device page in Home Assistant.
3. **Blueprint:** import `nspanel_easy_blueprint.yaml` from this repository, as it has the settings of these pages
   and sends their entities to the panel.

## Limitations

- US portrait only. The landscape display file does not have these pages.
- A climate entity without a single target temperature (a low and a high target, or none while it is off) shows `--` in the bar.
  Change it on the climate page.
- The titles and buttons of the lights and away pages are in English.
- The lights and away pages need Home Assistant: they cannot be opened while it is not connected.

## Credits

This is a fork of [NSPanel Easy](https://github.com/edwardtfn/NSPanel-Easy) by Edward Firmo, which is derived from
[Blackymas/NSPanel_HA_Blueprint](https://github.com/Blackymas/NSPanel_HA_Blueprint). All the hard work is theirs.
See the [NSPanel Easy README](https://github.com/edwardtfn/NSPanel-Easy#readme) for the full list of features, pages and acknowledgements.

The code is under the [MIT License](LICENSE).

## Fonts and Licensing

The display firmware bundles the following fonts.
Each font is used in accordance with its respective license,
and the full license texts are included in the [`licenses/`](licenses/) directory.

### Sarasa Gothic

Used for all display text, icon companion glyphs, and page indicators.

- Source: [be5invis/Sarasa-Gothic](https://github.com/be5invis/Sarasa-Gothic)
- License: [SIL Open Font License 1.1](licenses/Sarasa-OFL-1.1.txt)
- Copyright: Renzhi Li (Belleve Invis), with portions from Adobe Source Han Sans and Iosevka

### Material Design Icons

Used for all UI icons displayed alongside text on the panel.

- Source: [Pictogrammers Material Design Icons](https://pictogrammers.com/library/mdi/)
- License: [Apache License 2.0](licenses/MDI-Apache-2.0.mdx)
- Copyright: Pictogrammers and contributors

### Yr Weather Symbols

Used for weather condition icons displayed on the weather pages.

- Source: [nrkno/yr-weather-symbols](https://github.com/nrkno/yr-weather-symbols)
- License: [Creative Commons Attribution 4.0 International](https://creativecommons.org/licenses/by/4.0/)
- Copyright: Yr/NRK
