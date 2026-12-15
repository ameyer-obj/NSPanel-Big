# NSPanel Big

A big-button home page for the US Sonoff NSPanel (portrait), built on [NSPanel Easy](https://github.com/edwardtfn/NSPanel-Easy).

Everything NSPanel Easy does is still here: [ESPHome](https://esphome.io/) firmware, a [Home Assistant](https://www.home-assistant.io/) Blueprint
where you pick the entities, icons, names and actions, and all of its other pages. This repository adds one home page with a different look.

![Mockup of the tiles home page](.github/assets/home_tiles_mockup.png)

*Mockup of the page. On the panel, the tiles show the icons and colors of your own entities.*

## The page

- **Four big tiles**, one for each of the first four custom buttons of the home page. Touch a tile to toggle its entity,
  and press and hold it to open the entity's page.
- **A temperature bar** for the main climate entity. `-` and `+` change the target temperature,
  and the middle opens the climate page. Below the target, it shows the current temperature.
- **The two physical buttons**, each with its label and a bar that tells whether it is on or off.
- **At the top**, a small clock, the Wi-Fi icon and the status chips: small icons shown only while something is active,
  such as a relay, the climate or the entities you choose.

Labels, icons, colors and what each button does are all set in the Blueprint, in Home Assistant.

## Installing

Install the panel as described in the [NSPanel Easy documentation](docs/README.md), with these differences:

1. **Firmware:** point the packages of your ESPHome configuration to this repository, and add these substitutions:

   ```yaml
   substitutions:
     home_page_tiles: "true"
     ref_url: https://github.com/ameyer-obj/NSPanel-Big
     ref_name: main
   ```

2. **Display:** the page needs a TFT file built from this repository (`hmi/src/nspanel_portrait`).
   The `hmi/nspanel_portrait.tft` file here is still the one from NSPanel Easy, without the page.
   Build yours as described in the [instructions for developers](hmi/dev/instructions_for_developers.md#source-and-build),
   host it where the panel can reach it (for example the `www` folder of Home Assistant), and set `nextion_update_url` to its address.
3. **Blueprint:** import `nspanel_easy_blueprint.yaml` from this repository, as it sends the temperatures of the climate entity to the panel.

## Limitations

- US portrait only. The landscape display file does not have the page.
- A climate entity without a single target temperature (a low and a high target, or none while it is off) shows `--` in the bar.
  Change it on the climate page.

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
