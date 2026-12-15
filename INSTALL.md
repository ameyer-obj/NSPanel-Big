# Installing NSPanel Big in Home Assistant

Step-by-step instructions for a US NSPanel mounted in portrait, with the tiles home page, the lights page and the away page.
Plan for about an hour. Most of it is waiting for ESPHome to build the firmware.

## Before you start

- The GitHub repository `ameyer-obj/NSPanel-Big` must be **public**. Home Assistant, ESPHome and the panel all download from it
  without signing in. To change it: on GitHub, open the repository, then *Settings > General > Danger Zone > Change visibility*.
- Home Assistant needs the **ESPHome Device Builder** add-on (*Settings > Add-ons > Add-on Store > ESPHome Device Builder*).
- Know whether the panel already runs ESPHome (NSPanel Easy or similar):
  - **Yes:** everything below is done over Wi-Fi.
  - **No, it still has the Sonoff firmware:** the first install needs a USB-to-serial adapter and opening the panel.
    Follow [Flashing the Device for the First Time](docs/install.md#flashing-the-device-for-the-first-time) for that one step,
    using the configuration from step 1 below, then come back here.

## 1. Firmware configuration

1. In Home Assistant, open **ESPHome Device Builder**.
2. Open **Secrets** (top right) and make sure it has your Wi-Fi name and password, and an API key for the panel:

   ```yaml
   wifi_ssid: "Your Wi-Fi name"
   wifi_password: "Your Wi-Fi password"
   api_encryption_key_panel_1: "the key shown in the panel's existing configuration, under api: > encryption: > key:"
   ```

   For a new panel, create the device first (**New device**, any name, skip the installation), open its configuration,
   and copy the `key:` value from there.
3. Open the panel's configuration (**Edit**), delete everything in it and paste this.
   Change `device_name` and `friendly_name` to your own. Keep the `device_name` the panel already had, if it had one.

   ```yaml
   substitutions:
     # Settings - Editable values
     device_name: "nspanel-kitchen"
     friendly_name: "Kitchen panel"
     wifi_ssid: !secret wifi_ssid
     wifi_password: !secret wifi_password
     api_encryption_key: !secret api_encryption_key_panel_1
     ota_encryption: true
     language: en
     boot_sound: false
     upload_tft_automatically: true

     # NSPanel Big
     home_page_tiles: "true"
     ref_url: https://github.com/ameyer-obj/NSPanel-Big
     ref_name: main
     nextion_update_base_url: "https://raw.githubusercontent.com/ameyer-obj/NSPanel-Big/main/hmi"

   # Customization area
   ##### My customization - Start #####
   ##### My customization - End #####

   # Core and optional configurations
   packages:
     remote_package:
       url: https://github.com/ameyer-obj/NSPanel-Big
       ref: main
       refresh: 300s
       files:
         - nspanel_esphome.yaml # Basic package
   ```

4. Press **Save**, then **Install**, then **Wirelessly**. The first build takes 10 to 20 minutes.
   The panel restarts when it is done.

If the panel was already running an older ESPHome configuration and the wireless install is refused,
set `ota_encryption: false` for this one install, then set it back to `true` and install again.

## 2. Display file

1. In Home Assistant, open *Settings > Devices & services > ESPHome* and select the panel.
2. Under **Configuration**, set **Display model** to **NSPanel US**.
3. Press **Update TFT display**. The panel shows a progress bar for a few minutes and restarts.

After this, the panel shows the new home page, with empty tiles until the Blueprint is set up.

## 3. Helpers for the away page

In *Settings > Devices & services > Helpers > Create helper*, create:

| Helper | Type | Settings |
| --- | --- | --- |
| Away | Toggle | None |
| Away until | Date and/or time | Select **Date and time** |

## 4. Blueprint

1. Open *Settings > Automations & scenes > Blueprints > Import Blueprint* and paste this address:

   ```text
   https://github.com/ameyer-obj/NSPanel-Big/blob/main/nspanel_easy_blueprint.yaml
   ```

   If NSPanel Easy's Blueprint was already imported, choose to overwrite it (or use *Re-import blueprint* from its menu).
2. If the panel has no automation yet: select the Blueprint, press **Create automation**, and select the panel
   under **NSPanel device**. Otherwise open the panel's existing automation.
3. Fill in these sections, then press **Save**:

   | Section | What to select |
   | --- | --- |
   | Home page - Custom buttons | Buttons 1 to 4 are the four tiles: the entity, an icon and a title for each. Put the **Away** toggle on one of them. |
   | Climate entity | *Main climate Entity*: the thermostat for the temperature bar. |
   | Weather and temperature | The weather entity and the outdoor temperature, shown at the top. |
   | Hardware buttons | For each physical button: its entity, its label, and the hold assignment. |
   | Tiles home page - Lights and away pages | See below. |

4. In **Tiles home page - Lights and away pages**:

   | Setting | What to select |
   | --- | --- |
   | Lights page - Lights of the brightness slider | The light group. |
   | Lights page - Light of the colour buttons | The light (or group) that can show colors. |
   | Lights page - Colour button 1 to 8 | The eight colors. |
   | Lights page - "White" button and "Off white" button | The two color temperatures. |
   | Away page - Away toggle | The **Away** helper. |
   | Away page - Date and time of the return | The **Away until** helper. |
   | Away page - Vacuum | The vacuum, or nothing. |

The panel restarts once by itself, a few seconds after the first save, to start following the entities.

## 5. Opening the lights page

Choose one or both:

- **Physical button:** in *Hardware buttons*, select the light group as the entity of the left or right button
  and keep its hold assignment on **Default**. Holding the button, or touching its label at the bottom of the home page, opens the lights page.
- **Tile:** select the light group on one of the home custom buttons 1 to 4. Touching the tile turns the lights on and off,
  and holding it opens the lights page.

If a physical button must keep the panel's relay as its entity, set its hold assignment to **Custom Action** and add this action,
with your own panel name and light group:

```yaml
action: esphome.nspanel_kitchen_entity_details_show
data:
  entity: light.living_room_lights
  back_page: home
```

## 6. Automations for away

The panel only sets the two helpers. What happens while you are away is up to your automations, for example:

- **When away starts:** trigger on the **Away** toggle turning on.
- **When the return time comes:** a *Time* trigger using the **Away until** helper, with the action of turning the **Away** toggle off.
- **When someone comes home early:** trigger on a phone joining the network, with the action of turning the **Away** toggle off.
  The panel follows it.

## Checking that it works

| Test | Expected |
| --- | --- |
| Touch a tile | Its entity toggles and the icon changes color. |
| Touch `-` or `+` on the temperature bar | The target changes, and reaches the thermostat about a second later. |
| Touch the Away tile, then **4 h** | *Away until* shows the time four hours from now, the **Away** toggle turns on, and the vacuum starts. |
| Touch **I'm back** | The **Away** toggle turns off and the page shows *Not away*. |
| Open the lights page and touch a color | The color light changes color. |

## If something is wrong

- **The home page is the old one:** `home_page_tiles: "true"` is missing from the configuration, or the firmware was not installed after adding it.
- **Blank or wrong pages, or "TFT version" warnings:** press **Update TFT display** again, and check that the model is **NSPanel US**.
- **The TFT update fails right away:** the repository is still private, or `nextion_update_base_url` has a typo.
- **The lights or away page shows nothing, or "Not set up":** the entities are not selected in the Blueprint,
  or the panel has not restarted since they were. Restart it from its device page.
- **The away buttons do nothing:** the **Away until** helper was not created with *Date and time*.
- **Anything else:** the [NSPanel Easy documentation](docs/README.md) covers the rest of the system.
