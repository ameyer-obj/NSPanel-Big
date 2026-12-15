// page_tiles.h

#pragma once

#ifdef NSPANEL_EASY_PAGE_TILES

#include <cstdint>
#include <ctime>       // For struct tm
#include <functional>  // For std::function
#include <string>

#include "api_subscriptions.h"  // For SubBinding and SubRuntime

/**
 * @file page_tiles.h
 * @brief Pages opened from the tiles home page (`home_page_tiles`): lights, away and its calendar.
 *
 * The pages are drawn by the panel from API subscriptions (page "tiles"), which also tell it
 * the entities to act on:
 *
 * | Component  | Entity                         | Value                |
 * | ---------- | ------------------------------ | -------------------- |
 * | `lights`   | Lights of the brightness slider | State               |
 * | `lights:b` | The same                        | `brightness`        |
 * | `lights:n` | The same                        | `friendly_name`     |
 * | `color`    | Light of the colour buttons     | State               |
 * | `color:c`  | The same                        | `rgb_color`         |
 * | `color:n`  | The same                        | `friendly_name`     |
 * | `away`     | Away toggle                     | State               |
 * | `until`    | Date and time of the return     | State               |
 * | `vacuum`   | Vacuum started when leaving     | State               |
 */

namespace esphome::nspanel_easy {

/// @brief Number of colour buttons on the lights page.
static constexpr uint8_t TILES_COLOR_COUNT = 8;

/// @brief Number of day cells on the calendar page: 6 weeks.
static constexpr uint8_t TILES_CALENDAR_CELLS = 42;

/// @brief How many months after the current one the calendar can show.
static constexpr uint8_t TILES_CALENDAR_MONTHS_AHEAD = 12;

/// @brief A calendar date. A year of 0 means no date.
struct TilesDate {
  uint16_t year{0};  ///< Year, e.g. 2026; 0 for no date
  uint8_t month{0};  ///< Month, 1 to 12
  uint8_t day{0};    ///< Day of the month, 1 to 31
};

/// @brief Texts the pages need in the language and formats of the panel.
enum class TilesText : uint8_t {
  DATE,   ///< A date with its weekday, e.g. "Sat, Dec 19"
  TIME,   ///< A time of the day, e.g. "2:45 PM"
  MONTH,  ///< A month and its year, e.g. "December 2026"
};

/// @brief Writes a date or time as text; `tm_wday` is set.
using TilesFormatter = std::function<std::string(const struct tm &when, TilesText kind)>;

/**
 * @brief Sets the function writing dates and times in the language and formats of the panel.
 *
 * @param formatter The function.
 */
void tiles_set_formatter(TilesFormatter formatter);

/**
 * @brief Renders a subscription binding of the page "tiles" (see the table in the file description).
 *
 * @param binding The binding being rendered.
 * @param rt Runtime state of the binding.
 * @param state State of the entity, or the value of the binding's attribute.
 * @param visible Whether the state classifies as active.
 */
void tiles_sub_render(const SubBinding &binding, const SubRuntime &rt, const char *state, bool visible);

/**
 * @brief Sets the colour of a colour button of the lights page.
 *
 * @param idx Zero-based button index.
 * @param rgb Colour as 0xRRGGBB.
 */
void tiles_color_set(uint8_t idx, uint32_t rgb);

/**
 * @brief Gets the colour of a colour button of the lights page.
 *
 * @param idx Zero-based button index.
 * @param red Receives the red part, 0 to 255.
 * @param green Receives the green part, 0 to 255.
 * @param blue Receives the blue part, 0 to 255.
 * @return false when there is no such button.
 */
bool tiles_color_get(uint8_t idx, uint8_t &red, uint8_t &green, uint8_t &blue);

/**
 * @brief Sets the colour temperature of the "White" or "Off white" button of the lights page.
 *
 * @param off_white true for "Off white", false for "White".
 * @param kelvin Colour temperature, in Kelvin.
 */
void tiles_white_set(bool off_white, uint16_t kelvin);

/**
 * @brief Gets the colour temperature of the "White" or "Off white" button of the lights page.
 *
 * @param off_white true for "Off white", false for "White".
 * @return Colour temperature, in Kelvin.
 */
uint16_t tiles_white_get(bool off_white);

/**
 * @brief Tells which page shows the details of an entity, when it is not the entity's regular page.
 *
 * With the tiles home page in use, the lights of the lights page (and the light of its colour
 * buttons) are shown on the lights page, wherever their details are opened from: a tile or a
 * hardware button being held, or a button page.
 *
 * @param entity Entity whose details are to be shown.
 * @return Page to open, or UINT8_MAX for the entity's regular page.
 */
uint8_t tiles_details_target(const std::string &entity);

/**
 * @brief Tells which page a click on a tile of the tiles home page opens.
 *
 * A tile showing the away toggle opens the away page, touched or held.
 *
 * @param component Home custom button of the tile, e.g. "button01".
 * @return Page to open, or UINT8_MAX when the click is not for these pages.
 */
uint8_t tiles_click_target(const std::string &component);

/**
 * @brief Draws the lights, away or calendar page that was just opened.
 *
 * @param page_id Page opened.
 * @param from_page_id Page shown before.
 * @param today Today's date; a year of 0 while the clock is not set.
 */
void tiles_page_opened(uint8_t page_id, uint8_t from_page_id, TilesDate today);

/// @brief Entity of the brightness slider of the lights page; empty when none is set.
const char *tiles_lights_entity();

/// @brief Entity of the colour buttons of the lights page; empty when none is set.
const char *tiles_color_entity();

/// @brief Entity of the away toggle; empty when none is set.
const char *tiles_away_entity();

/// @brief Entity holding the date and time of the return; empty when none is set.
const char *tiles_until_entity();

/// @brief Entity of the vacuum of the away page; empty when none is set.
const char *tiles_vacuum_entity();

/// @brief Whether the vacuum is to be started when leaving: a vacuum is set and its switch is on.
bool tiles_vacuum_enabled();

/// @brief Turns the vacuum switch of the away page on or off, and draws it.
void tiles_vacuum_toggle();

/**
 * @brief Shows the previous or next month on the calendar page.
 *
 * @param direction -1 for the previous month, 1 for the next one.
 * @param today Today's date.
 */
void tiles_calendar_step(int8_t direction, TilesDate today);

/**
 * @brief Selects the day of a cell of the calendar page; only days after today can be selected.
 *
 * @param cell Cell touched, 0 to TILES_CALENDAR_CELLS - 1, by rows from the top left.
 * @param today Today's date.
 */
void tiles_calendar_select(uint8_t cell, TilesDate today);

/**
 * @brief Gets the day selected on the calendar page.
 *
 * @param date Receives the date.
 * @return false when no day is selected.
 */
bool tiles_calendar_selected(TilesDate &date);

}  // namespace esphome::nspanel_easy

#endif  // NSPANEL_EASY_PAGE_TILES
