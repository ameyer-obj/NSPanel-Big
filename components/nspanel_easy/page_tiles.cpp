// page_tiles.cpp

#ifdef NSPANEL_EASY_PAGE_TILES

#include "page_tiles.h"

#include <cinttypes>
#include <cmath>   // For lroundf
#include <cstdio>  // For sscanf
#include <cstring>

#include "esphome/components/nextion/nextion.h"
#include "esphome/core/helpers.h"  // For parse_number
#include "esphome/core/log.h"

#include "nextion_components.h"  // For nextion_display
#include "page_home.h"           // For parse_home_button_index
#include "pages.h"               // For current_page_id and get_page_id

namespace esphome::nspanel_easy {

static const char *const TAG = "nspanel.page.tiles";

static constexpr size_t TILES_NAME_LEN = 41;           ///< Buffer size of a name shown on the lights page
static constexpr uint16_t TILES_COLOR_BLACK = 0;       ///< Page background
static constexpr uint16_t TILES_COLOR_WHITE = 65535;   ///< Main text
static constexpr uint16_t TILES_COLOR_GREY = 52857;    ///< Secondary text, and the icon of what is off
static constexpr uint16_t TILES_COLOR_DIM = 23275;     ///< Days that cannot be selected
static constexpr uint16_t TILES_COLOR_BLUE = 15679;    ///< Selection, and the icon of a switch that is on
static constexpr uint16_t TILES_COLOR_ORANGE = 64486;  ///< Today on the calendar
static constexpr uint16_t TILES_COLOR_YELLOW = 65193;  ///< The icon of lights that are on

// =============================================================================
// State, as the subscriptions reported it
// =============================================================================

static char tiles_lights_id[SUB_ENTITY_LEN] = {};    ///< Lights of the brightness slider
static char tiles_lights_name[TILES_NAME_LEN] = {};  ///< Their name
static bool tiles_lights_on = false;                 ///< Whether they are on
static uint8_t tiles_lights_pct = 0;                 ///< Their brightness, 0 to 100

static char tiles_color_id[SUB_ENTITY_LEN] = {};    ///< Light of the colour buttons
static char tiles_color_name[TILES_NAME_LEN] = {};  ///< Its name
static bool tiles_color_on = false;                 ///< Whether it is on
static bool tiles_color_known = false;              ///< Whether it reports a colour
static uint16_t tiles_color_now = 0;                ///< The colour it reports

/// @brief Colours of the colour buttons, as 0xRRGGBB, until the Blueprint sends its own.
static uint32_t tiles_colors[TILES_COLOR_COUNT] = {0xFF0000, 0xFF7800, 0xFFDC00, 0x00FF00,
                                                   0x00FFFF, 0x0000FF, 0xA000FF, 0xFF0096};

static uint16_t tiles_white_kelvin = 4500;      ///< Colour temperature of the "White" button
static uint16_t tiles_off_white_kelvin = 2700;  ///< Colour temperature of the "Off white" button

static char tiles_away_id[SUB_ENTITY_LEN] = {};      ///< Away toggle
static bool tiles_away_on = false;                   ///< Whether away is on
static char tiles_until_id[SUB_ENTITY_LEN] = {};     ///< Date and time of the return
static char tiles_until_state[SUB_STATE_LEN] = {};   ///< Its state, "YYYY-MM-DD HH:MM:SS"
static char tiles_vacuum_id[SUB_ENTITY_LEN] = {};    ///< Vacuum started when leaving
static char tiles_vacuum_state[SUB_STATE_LEN] = {};  ///< Its state
static bool tiles_vacuum_wanted = true;              ///< Vacuum switch of the away page

static TilesDate tiles_cal_today;                       ///< Today, as last told
static TilesDate tiles_cal_view;                        ///< Month shown (the day is not used)
static TilesDate tiles_cal_picked;                      ///< Day selected
static uint8_t tiles_cal_days[TILES_CALENDAR_CELLS];    ///< Day drawn in each cell; 0 for none, UINT8_MAX for unknown
static uint8_t tiles_cal_styles[TILES_CALENDAR_CELLS];  ///< TilesCellStyle drawn in each cell

static TilesFormatter tiles_formatter;  ///< Writes dates and times in the language and formats of the panel

/// @brief How a day of the calendar is drawn.
enum TilesCellStyle : uint8_t {
  TILES_CELL_NORMAL,  ///< A day that can be selected
  TILES_CELL_PAST,    ///< A day before today
  TILES_CELL_TODAY,   ///< Today
  TILES_CELL_PICKED,  ///< The day selected
};

// =============================================================================
// Helpers
// =============================================================================

/**
 * @brief Copies a text into a buffer, always terminated.
 *
 * @param out Destination buffer.
 * @param size Size of the destination buffer.
 * @param text Text to copy.
 */
static void tiles_copy(char *out, size_t size, const char *text) {
  strncpy(out, text, size - 1);
  out[size - 1] = '\0';
}

/**
 * @brief Copies a name into a buffer, without the characters a Nextion text cannot hold.
 *
 * @param out Destination buffer.
 * @param size Size of the destination buffer.
 * @param text Name, as Home Assistant sent it.
 */
static void tiles_copy_name(char *out, size_t size, const char *text) {
  size_t used = 0;
  for (const char *c = text; *c != '\0' && used + 1 < size; ++c) {
    if (*c != '"' && *c != '\\') {
      out[used++] = *c;
    }  // if (character allowed)
  }  // for (c)
  out[used] = '\0';
}

/// @brief Whether a state is one Home Assistant gives to an entity without a value.
static bool tiles_no_value(const char *state) {
  return state[0] == '\0' || strcmp(state, "unknown") == 0 || strcmp(state, "unavailable") == 0 ||
         strcmp(state, "None") == 0;
}

/// @brief Converts a colour from 0xRRGGBB to RGB565.
static uint16_t tiles_rgb565(uint32_t rgb) {
  return static_cast<uint16_t>((((rgb >> 16) & 0xFF) >> 3) << 11 | (((rgb >> 8) & 0xFF) >> 2) << 5 |
                               ((rgb & 0xFF) >> 3));
}

/// @brief Whether a page is the one shown, with the display ready to be written.
static bool tiles_showing(const char *page) {
  return nextion_display != nullptr && current_page_id == get_page_id(page);
}

/// @brief Number of days of a month.
static uint8_t tiles_days_in_month(uint16_t year, uint8_t month) {
  static constexpr uint8_t DAYS[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
  return (month == 2 && leap) ? 29 : DAYS[month - 1];
}

/// @brief Day of the week of a date, 0 for Sunday (Sakamoto's method).
static uint8_t tiles_weekday(uint16_t year, uint8_t month, uint8_t day) {
  static constexpr uint8_t OFFSETS[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  const int y = (month < 3) ? year - 1 : year;
  return static_cast<uint8_t>((y + y / 4 - y / 100 + y / 400 + OFFSETS[month - 1] + day) % 7);
}

/// @brief Months from year 0 of the month of a date, to compare and step months.
static int32_t tiles_month_number(const TilesDate &date) { return date.year * 12 + (date.month - 1); }

/// @brief A date as a number growing with time, to compare dates.
static uint32_t tiles_date_number(const TilesDate &date) {
  return static_cast<uint32_t>(date.year) * 10000U + date.month * 100U + date.day;
}

/**
 * @brief Writes a date or time with the formatter of the panel.
 *
 * @param date The date.
 * @param hour Hour of the day.
 * @param minute Minute of the hour.
 * @param kind What to write.
 * @return The text; empty without a formatter.
 */
static std::string tiles_format(const TilesDate &date, uint8_t hour, uint8_t minute, TilesText kind) {
  if (!tiles_formatter || date.year == 0) {
    return "";
  }
  struct tm when = {};
  when.tm_year = date.year - 1900;
  when.tm_mon = date.month - 1;
  when.tm_mday = date.day > 0 ? date.day : 1;
  when.tm_hour = hour;
  when.tm_min = minute;
  when.tm_wday = tiles_weekday(date.year, date.month, static_cast<uint8_t>(when.tm_mday));
  return tiles_formatter(when, kind);
}

// =============================================================================
// Lights page
// =============================================================================

/// @brief Draws the brightness part of the lights page.
static void tiles_lights_paint() {
  if (!tiles_showing("lights")) {
    return;
  }
  const uint8_t pct = tiles_lights_on ? tiles_lights_pct : 0;
  nextion_display->set_component_text("grp_name", tiles_lights_name);
  nextion_display->send_command_printf("slider.val=%" PRIu8, pct);
  nextion_display->send_command_printf("grp_value.txt=\"%" PRIu8 "%%\"", pct);
  nextion_display->send_command_printf("power.pco=%" PRIu16, tiles_lights_on ? TILES_COLOR_YELLOW : TILES_COLOR_GREY);
}

/// @brief Draws the colour part of the lights page, but the colour buttons.
static void tiles_color_paint() {
  if (!tiles_showing("lights")) {
    return;
  }
  nextion_display->set_component_text("col_name", tiles_color_name);
  nextion_display->send_command_printf("col_now.bco=%" PRIu16,
                                       (tiles_color_on && tiles_color_known) ? tiles_color_now : TILES_COLOR_BLACK);
}

/// @brief Draws the colour buttons of the lights page.
static void tiles_swatches_paint() {
  if (!tiles_showing("lights")) {
    return;
  }
  for (uint8_t idx = 0; idx < TILES_COLOR_COUNT; ++idx) {
    nextion_display->send_command_printf("sw%u.bco=%" PRIu16, idx + 1U, tiles_rgb565(tiles_colors[idx]));
  }  // for each colour button
}

// =============================================================================
// Away page
// =============================================================================

/// @brief Draws the state of away on the away page.
static void tiles_away_paint() {
  if (!tiles_showing("away")) {
    return;
  }
  const char *label = "Not away";
  std::string date;
  std::string time;
  if (tiles_away_id[0] == '\0') {
    label = "Not set up";
  } else if (tiles_away_on) {
    label = "Away";
    unsigned year = 0;
    unsigned month = 0;
    unsigned day = 0;
    unsigned hour = 0;
    unsigned minute = 0;
    if (sscanf(tiles_until_state, "%u-%u-%u %u:%u", &year, &month, &day, &hour, &minute) == 5 && year > 0 &&
        year <= 9999 && month >= 1 && month <= 12 && day >= 1 && day <= 31 && hour <= 23 && minute <= 59) {
      TilesDate until;
      until.year = static_cast<uint16_t>(year);
      until.month = static_cast<uint8_t>(month);
      until.day = static_cast<uint8_t>(day);
      label = "Away until";
      date = tiles_format(until, static_cast<uint8_t>(hour), static_cast<uint8_t>(minute), TilesText::DATE);
      time = tiles_format(until, static_cast<uint8_t>(hour), static_cast<uint8_t>(minute), TilesText::TIME);
    }  // if (return date and time known)
  }  // if (away)
  nextion_display->set_component_text("st_lbl", label);
  nextion_display->set_component_text("st_date", date.c_str());
  nextion_display->set_component_text("st_time", time.c_str());
  nextion_display->send_command_printf("vis back_bt,%d", (tiles_away_id[0] != '\0' && tiles_away_on) ? 1 : 0);
}

/// @brief Draws the vacuum part of the away page.
static void tiles_vacuum_paint() {
  if (!tiles_showing("away")) {
    return;
  }
  if (tiles_vacuum_id[0] == '\0') {
    // No vacuum: its tile is hidden, background last so it clears the whole tile
    for (const char *component : {"vac_hot", "vac_sw", "vac_state", "vac_title", "vac_icon", "vac_bg"}) {
      nextion_display->send_command_printf("vis %s,0", component);
    }  // for each component of the tile
    return;
  }
  // The state as Home Assistant names it, with a capital letter
  char label[SUB_STATE_LEN];
  tiles_copy_name(label, sizeof(label), tiles_no_value(tiles_vacuum_state) ? "" : tiles_vacuum_state);
  for (char *c = label; *c != '\0'; ++c) {
    if (*c == '_') {
      *c = ' ';
    }  // if (underscore)
  }  // for (c)
  if (label[0] >= 'a' && label[0] <= 'z') {
    label[0] = static_cast<char>(label[0] - 'a' + 'A');
  }  // if (lower case first letter)
  nextion_display->set_component_text("vac_state", label);
  nextion_display->set_component_text("vac_sw",
                                      tiles_vacuum_wanted ? Icons::MDI_TOGGLE_SWITCH : Icons::MDI_TOGGLE_SWITCH_OFF);
  nextion_display->send_command_printf("vac_sw.pco=%" PRIu16,
                                       tiles_vacuum_wanted ? TILES_COLOR_BLUE : TILES_COLOR_GREY);
}

// =============================================================================
// Calendar page
// =============================================================================

/// @brief Draws the calendar page: only what changed since it was last drawn.
static void tiles_calendar_paint() {
  if (!tiles_showing("away_date") || tiles_cal_view.year == 0) {
    return;
  }
  nextion_display->set_component_text("month", tiles_format(tiles_cal_view, 0, 0, TilesText::MONTH).c_str());
  nextion_display->set_component_text("sel_date", tiles_format(tiles_cal_picked, 0, 0, TilesText::DATE).c_str());
  const int32_t view_month = tiles_month_number(tiles_cal_view);
  const int32_t this_month = tiles_month_number(tiles_cal_today);
  nextion_display->send_command_printf("prev.pco=%" PRIu16,
                                       view_month > this_month ? TILES_COLOR_BLUE : TILES_COLOR_DIM);
  nextion_display->send_command_printf(
      "next.pco=%" PRIu16, view_month < this_month + TILES_CALENDAR_MONTHS_AHEAD ? TILES_COLOR_BLUE : TILES_COLOR_DIM);

  const uint8_t first = tiles_weekday(tiles_cal_view.year, tiles_cal_view.month, 1);
  const uint8_t days = tiles_days_in_month(tiles_cal_view.year, tiles_cal_view.month);
  const uint32_t today = tiles_date_number(tiles_cal_today);
  const uint32_t picked = tiles_date_number(tiles_cal_picked);
  for (uint8_t cell = 0; cell < TILES_CALENDAR_CELLS; ++cell) {
    uint8_t day = 0;
    uint8_t style = TILES_CELL_NORMAL;
    if (cell >= first && cell < first + days) {
      day = static_cast<uint8_t>(cell - first + 1);
      TilesDate date = tiles_cal_view;
      date.day = day;
      const uint32_t number = tiles_date_number(date);
      if (number == picked) {
        style = TILES_CELL_PICKED;
      } else if (number == today) {
        style = TILES_CELL_TODAY;
      } else if (number < today) {
        style = TILES_CELL_PAST;
      }  // if (style of the day)
    }  // if (cell holds a day)
    const unsigned name = cell + 1U;
    if (tiles_cal_days[cell] != day) {
      if (day == 0) {
        nextion_display->send_command_printf("d%02u.txt=\"\"", name);
      } else {
        nextion_display->send_command_printf("d%02u.txt=\"%" PRIu8 "\"", name, day);
      }  // if (day)
    }  // if (day changed)
    if (tiles_cal_styles[cell] != style) {
      uint16_t color = TILES_COLOR_WHITE;
      if (style == TILES_CELL_PAST) {
        color = TILES_COLOR_DIM;
      } else if (style == TILES_CELL_TODAY) {
        color = TILES_COLOR_ORANGE;
      }  // if (style)
      // The background is only written when a cell becomes or stops being the selected one
      if (style == TILES_CELL_PICKED || tiles_cal_styles[cell] == TILES_CELL_PICKED) {
        nextion_display->send_command_printf("d%02u.bco=%" PRIu16, name,
                                             style == TILES_CELL_PICKED ? TILES_COLOR_BLUE : TILES_COLOR_BLACK);
      }  // if (selection changed)
      nextion_display->send_command_printf("d%02u.pco=%" PRIu16, name, color);
    }  // if (style changed)
    tiles_cal_days[cell] = day;
    tiles_cal_styles[cell] = style;
  }  // for each cell
}

void tiles_calendar_step(int8_t direction, TilesDate today) {
  if (today.year == 0 || tiles_cal_view.year == 0) {
    return;
  }
  tiles_cal_today = today;
  const int32_t this_month = tiles_month_number(today);
  int32_t month = tiles_month_number(tiles_cal_view) + (direction > 0 ? 1 : -1);
  if (month < this_month) {
    month = this_month;
  } else if (month > this_month + TILES_CALENDAR_MONTHS_AHEAD) {
    month = this_month + TILES_CALENDAR_MONTHS_AHEAD;
  }  // if (month out of range)
  tiles_cal_view.year = static_cast<uint16_t>(month / 12);
  tiles_cal_view.month = static_cast<uint8_t>(month % 12 + 1);
  tiles_calendar_paint();
}

void tiles_calendar_select(uint8_t cell, TilesDate today) {
  if (today.year == 0 || tiles_cal_view.year == 0 || cell >= TILES_CALENDAR_CELLS) {
    return;
  }
  tiles_cal_today = today;
  const uint8_t first = tiles_weekday(tiles_cal_view.year, tiles_cal_view.month, 1);
  if (cell < first || cell >= first + tiles_days_in_month(tiles_cal_view.year, tiles_cal_view.month)) {
    return;  // Not a day of the month
  }
  TilesDate date = tiles_cal_view;
  date.day = static_cast<uint8_t>(cell - first + 1);
  if (tiles_date_number(date) <= tiles_date_number(today)) {
    return;  // Today and the days before it cannot be selected
  }
  tiles_cal_picked = date;
  tiles_calendar_paint();
}

bool tiles_calendar_selected(TilesDate &date) {
  if (tiles_cal_picked.year == 0) {
    return false;
  }
  date = tiles_cal_picked;
  return true;
}

// =============================================================================
// Public functions
// =============================================================================

void tiles_set_formatter(TilesFormatter formatter) { tiles_formatter = std::move(formatter); }

void tiles_sub_render(const SubBinding &binding, const SubRuntime &rt, const char *state, bool visible) {
  const char *component = binding.component;
  if (strcmp(component, "lights") == 0) {
    tiles_copy(tiles_lights_id, sizeof(tiles_lights_id), binding.entity);
    tiles_lights_on = strcmp(state, "on") == 0;
    tiles_lights_paint();
  } else if (strcmp(component, "lights:b") == 0) {
    // No brightness while the lights are off
    const auto brightness = parse_number<float>(state);
    const bool valid = brightness.has_value() && *brightness >= 0.0f && *brightness <= 255.0f;
    tiles_lights_pct = valid ? static_cast<uint8_t>(lroundf(*brightness * 100.0f / 255.0f)) : 0;
    tiles_lights_paint();
  } else if (strcmp(component, "lights:n") == 0) {
    tiles_copy_name(tiles_lights_name, sizeof(tiles_lights_name), tiles_no_value(state) ? "" : state);
    tiles_lights_paint();
  } else if (strcmp(component, "color") == 0) {
    tiles_copy(tiles_color_id, sizeof(tiles_color_id), binding.entity);
    tiles_color_on = strcmp(state, "on") == 0;
    tiles_color_paint();
  } else if (strcmp(component, "color:c") == 0) {
    // As Home Assistant sends it: "[255, 180, 107]" or "(255, 180, 107)"
    unsigned red = 0;
    unsigned green = 0;
    unsigned blue = 0;
    tiles_color_known =
        sscanf(state, "%*[[(] %u , %u , %u", &red, &green, &blue) == 3 && red <= 255 && green <= 255 && blue <= 255;
    if (tiles_color_known) {
      tiles_color_now = tiles_rgb565((red << 16) | (green << 8) | blue);
    }  // if (tiles_color_known)
    tiles_color_paint();
  } else if (strcmp(component, "color:n") == 0) {
    tiles_copy_name(tiles_color_name, sizeof(tiles_color_name), tiles_no_value(state) ? "" : state);
    tiles_color_paint();
  } else if (strcmp(component, "away") == 0) {
    tiles_copy(tiles_away_id, sizeof(tiles_away_id), binding.entity);
    tiles_away_on = strcmp(state, "on") == 0;
    tiles_away_paint();
  } else if (strcmp(component, "until") == 0) {
    tiles_copy(tiles_until_id, sizeof(tiles_until_id), binding.entity);
    tiles_copy(tiles_until_state, sizeof(tiles_until_state), state);
    tiles_away_paint();
  } else if (strcmp(component, "vacuum") == 0) {
    tiles_copy(tiles_vacuum_id, sizeof(tiles_vacuum_id), binding.entity);
    tiles_copy(tiles_vacuum_state, sizeof(tiles_vacuum_state), state);
    tiles_vacuum_paint();
  } else {
    ESP_LOGW(TAG, "'%s' is not a subscribable tiles component", component);
  }  // if (component)
}

void tiles_color_set(uint8_t idx, uint32_t rgb) {
  if (idx >= TILES_COLOR_COUNT) {
    return;
  }
  tiles_colors[idx] = rgb & 0xFFFFFF;
  if (tiles_showing("lights")) {
    nextion_display->send_command_printf("sw%u.bco=%" PRIu16, idx + 1U, tiles_rgb565(tiles_colors[idx]));
  }  // if (lights page shown)
}

bool tiles_color_get(uint8_t idx, uint8_t &red, uint8_t &green, uint8_t &blue) {
  if (idx >= TILES_COLOR_COUNT) {
    return false;
  }
  red = static_cast<uint8_t>(tiles_colors[idx] >> 16);
  green = static_cast<uint8_t>(tiles_colors[idx] >> 8);
  blue = static_cast<uint8_t>(tiles_colors[idx]);
  return true;
}

void tiles_white_set(bool off_white, uint16_t kelvin) {
  if (off_white) {
    tiles_off_white_kelvin = kelvin;
  } else {
    tiles_white_kelvin = kelvin;
  }  // if (off_white)
}

uint16_t tiles_white_get(bool off_white) { return off_white ? tiles_off_white_kelvin : tiles_white_kelvin; }

uint8_t tiles_details_target(const std::string &entity) {
  if (home_page_id != get_page_id("home_tiles") || entity.empty()) {
    return UINT8_MAX;
  }
  return (entity == tiles_lights_id || entity == tiles_color_id) ? get_page_id("lights") : UINT8_MAX;
}

uint8_t tiles_click_target(const std::string &component) {
  if (current_page_id != get_page_id("home_tiles") || parse_home_button_index(component.c_str()) == UINT8_MAX) {
    return UINT8_MAX;
  }
  // The entity shown on the tile is the one of the home custom button's own binding
  const char *entity = "";
  for (uint16_t idx = 0; idx < sub_count; ++idx) {
    const SubBinding &binding = sub_bindings[idx];
    if (binding.attribute[0] == '\0' && strcmp(binding.page, "home") == 0 && component == binding.component) {
      entity = binding.entity;
      break;
    }  // if (binding of the tile)
  }  // for each binding
  if (entity[0] == '\0') {
    return UINT8_MAX;
  }
  if (strcmp(entity, tiles_away_id) == 0) {
    return get_page_id("away");
  }
  return UINT8_MAX;
}

void tiles_page_opened(uint8_t page_id, uint8_t from_page_id, TilesDate today) {
  if (page_id == get_page_id("lights")) {
    tiles_lights_paint();
    tiles_color_paint();
    tiles_swatches_paint();
  } else if (page_id == get_page_id("away")) {
    // The vacuum runs unless it is turned off, each time the page is opened from home
    if (from_page_id != get_page_id("away_date") && from_page_id != get_page_id("away")) {
      tiles_vacuum_wanted = true;
    }  // if (opened from another page)
    tiles_vacuum_paint();
    tiles_away_paint();
  } else if (page_id == get_page_id("away_date")) {
    tiles_cal_today = today;
    tiles_cal_view = today;
    tiles_cal_picked = TilesDate{};
    if (today.year > 0) {
      // Tomorrow is selected to start with
      tiles_cal_picked = today;
      if (today.day < tiles_days_in_month(today.year, today.month)) {
        ++tiles_cal_picked.day;
      } else {
        tiles_cal_picked.day = 1;
        if (today.month < 12) {
          ++tiles_cal_picked.month;
        } else {
          tiles_cal_picked.month = 1;
          ++tiles_cal_picked.year;
        }  // if (not December)
      }  // if (not the last day of the month)
      tiles_cal_view = tiles_cal_picked;
    }  // if (clock set)
    // The page was just loaded: its cells are empty, white on black
    memset(tiles_cal_days, 0, sizeof(tiles_cal_days));
    memset(tiles_cal_styles, TILES_CELL_NORMAL, sizeof(tiles_cal_styles));
    tiles_calendar_paint();
  }  // if (page_id)
}

const char *tiles_lights_entity() { return tiles_lights_id; }

const char *tiles_color_entity() { return tiles_color_id; }

const char *tiles_away_entity() { return tiles_away_id; }

const char *tiles_until_entity() { return tiles_until_id; }

const char *tiles_vacuum_entity() { return tiles_vacuum_id; }

bool tiles_vacuum_enabled() { return tiles_vacuum_wanted && tiles_vacuum_id[0] != '\0'; }

void tiles_vacuum_toggle() {
  tiles_vacuum_wanted = !tiles_vacuum_wanted;
  tiles_vacuum_paint();
}

}  // namespace esphome::nspanel_easy

#endif  // NSPANEL_EASY_PAGE_TILES
