#include "myskoda.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>

namespace esphome::myskoda {
using tessera::Font;
using tessera::Tone;
namespace ui = tessera::ui;

namespace {

enum class Field { BATTERY, RANGE, LOCK, POWER, ODOMETER, CHARGING, REMAINING, LIMIT, CHARGE_TYPE, CABLE };

constexpr std::array keys{"battery", "range", "lock", "power", "odometer", "charging",
                          "remaining", "limit", "charge_type", "cable"};
constexpr size_t primary_count = 2;

struct Status {
  const char *key = "missing";
  Tone tone = Tone::NORMAL;
};

Status lock_status(std::string_view state) {
  // Home Assistant's lock binary-sensor device class uses on for unlocked.
  if (state == "locked" || state == "off") return {"locked", Tone::GOOD};
  if (state == "unlocked" || state == "on") return {"unlocked", Tone::BUSY};
  if (state == "locking") return {"locking"};
  if (state == "unlocking") return {"unlocking"};
  if (state == "jammed") return {"jammed", Tone::ALERT};
  return {};
}

Status charging_status(std::string_view state) {
  if (state == "charging") return {"charging_now", Tone::GOOD};
  if (state == "connect_cable") return {"connect_cable"};
  if (state == "ready" || state == "ready_for_charging") return {"ready"};
  if (state == "conserving") return {"conserving"};
  if (state == "charging_interrupted" || state == "interrupted") return {"interrupted", Tone::ALERT};
  if (state == "discharging") return {"discharging"};
  if (state == "waiting" || state == "waiting_for_charging") return {"waiting"};
  if (state == "not_charging" || state == "off") return {"not_charging"};
  if (state == "complete" || state == "completed") return {"complete", Tone::GOOD};
  return {};
}

double number(const char *state, double maximum) {
  char *end = nullptr;
  const double value = std::strtod(state, &end);
  return end != state && *end == '\0' && value >= 0 && value <= maximum ? value : -1;
}

void show(lv_obj_t *object, bool visible) {
  if (visible) lv_obj_clear_flag(object, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
}

Font fit(const char *text, int width, int height, Font preferred) {
  for (Font font : {preferred, Font::TITLE, Font::BODY_LARGE, Font::BODY}) {
    if (ui::line_height(font) <= height && ui::text_width(text, font) <= width && ui::covers(text, font))
      return font;
  }
  return Font::BODY;
}

void place(lv_obj_t *label, int x, int y, int width, Font font) {
  ui::set_font(label, font);
  lv_obj_set_width(label, width);
  lv_obj_set_pos(label, x, y);
}

struct Reading {
  const char *key{};
  lv_obj_t *caption{};
  lv_obj_t *value{};
  tessera::Text text;
  Tone tone = Tone::NORMAL;
};

class VehicleTile : public tessera::Tile {
 public:
  explicit VehicleTile(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &context) override {
    width_ = context.width;
    height_ = context.height;
    expanded_ = context.full || (context.columns >= 2 && context.rows >= 2);
    side_by_side_ = width_ >= ui::px(146);
    const bool configured = *(context.options["battery"] | "") || *(context.options["range"] | "");
    if (!configured) {
      prompt_ = ui::label(context.parent, Font::BODY, theme::MUTED);
      lv_obj_set_style_text_align(prompt_, LV_TEXT_ALIGN_CENTER, 0);
      place(prompt_, 0, std::max(0, (height_ - ui::line_height(Font::BODY)) / 2), width_, Font::BODY);
      ui::set_text(prompt_, plugin_->text("select"));
      return;
    }

    if (expanded_ && context.name && *context.name) {
      title_ = ui::label(context.parent, Font::TITLE, theme::INK);
      ui::set_text(title_, context.name);
    }

    for (size_t index = 0; index < readings_.size(); ++index) {
      if (index >= primary_count && (!expanded_ || !*(context.options[keys[index]] | ""))) continue;
      auto &reading = readings_[index];
      reading.key = keys[index];
      reading.value = ui::label(context.parent, Font::BODY, theme::INK);
      if (expanded_) {
        reading.caption = ui::label(context.parent, Font::BODY, theme::MUTED);
        ui::set_text(reading.caption, plugin_->text(reading.key));
      }
      reading.text = plugin_->text("missing");
    }

    track_ = ui::block(context.parent, theme::TRACK);
    lv_obj_set_style_pad_all(track_, 0, 0);
    fill_ = ui::block(track_, theme::ACCENT);
    paint();
  }

  void on_state(JsonObjectConst data) override {
    if (prompt_) return;
    const auto entities = data["entities"];
    battery_ = number(entities["battery"]["state"] | "", 100);
    for (size_t index = 0; index < readings_.size(); ++index) {
      auto &reading = readings_[index];
      if (!reading.value) continue;
      const auto entity = entities[reading.key];
      const char *raw = entity["state"] | "";
      const std::string_view state = raw;
      const std::string_view unit = entity["attributes"]["unit_of_measurement"] | "";
      Status status;
      std::string value;
      switch (static_cast<Field>(index)) {
        case Field::BATTERY: value = measurement(battery_, "%", 0); break;
        case Field::RANGE:
        case Field::ODOMETER:
          value = measurement(number(raw, 99999999), unit == "mi" ? " mi" : " km", 0);
          break;
        case Field::LOCK: status = lock_status(state); break;
        case Field::POWER: {
          const double power = number(raw, 1000000);
          value = measurement(unit == "W" && power >= 0 ? power / 1000 : power, " kW", 1);
          break;
        }
        case Field::CHARGING: status = charging_status(state); break;
        case Field::REMAINING: value = duration(raw, unit); break;
        case Field::LIMIT: value = measurement(number(raw, 100), "%", 0); break;
        case Field::CHARGE_TYPE:
          if (state == "ac" || state == "AC") status = {"ac"};
          if (state == "dc" || state == "DC") status = {"dc"};
          break;
        case Field::CABLE:
          if (state == "on") status = {"connected"};
          if (state == "off") status = {"disconnected"};
          break;
      }
      reading.text = value.empty() ? plugin_->text(status.key) : value.c_str();
      reading.tone = status.tone;
    }
    paint();
  }

  void on_theme() override {
    if (prompt_) ui::set_color(prompt_, theme::MUTED);
    else paint();
  }

 private:
  std::string measurement(double value, const char *unit, int decimals) const {
    if (value < 0) return {};
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%.*f%s", decimals, value, unit);
    if (plugin_->text("decimal")[0] == ',') {
      for (char &character : buffer) {
        if (character == '.') {
          character = ',';
          break;
        }
        if (character == '\0') break;
      }
    }
    return buffer;
  }

  static std::string duration(const char *state, std::string_view unit) {
    double minutes = number(state, 1000000);
    if (minutes < 0) return {};
    if (unit == "s") minutes /= 60;
    if (unit == "h") minutes *= 60;
    const int total = static_cast<int>(std::ceil(minutes));
    char buffer[32];
    if (total >= 60) std::snprintf(buffer, sizeof(buffer), "%d h %02d min", total / 60, total % 60);
    else std::snprintf(buffer, sizeof(buffer), "%d min", total);
    return buffer;
  }

  void draw(Reading &reading, int x, int y, int width, Font font, bool caption) const {
    if (reading.caption) {
      show(reading.caption, caption);
      if (caption) {
        place(reading.caption, x, y, width, Font::BODY);
        ui::set_color(reading.caption, theme::MUTED);
        y += ui::line_height(Font::BODY);
      }
    }
    place(reading.value, x, y, width, font);
    ui::set_text(reading.value, reading.text.c_str());
    ui::set_tone(reading.value, reading.tone, theme::INK);
  }

  void paint() {
    const int body = ui::line_height(Font::BODY);
    const int gap = std::max(1, ui::px(expanded_ ? 7 : 3));
    const int bar = std::max(2, ui::px(expanded_ ? 8 : 4));
    const int columns = side_by_side_ ? 2 : 1;
    const int cell = (width_ - (columns - 1) * gap) / columns;
    const bool captions = expanded_ && height_ >= 4 * body + 2 * gap + bar;
    const bool heading = title_ && captions && height_ >= 8 * body + 3 * gap + bar;
    const int header = heading ? ui::line_height(Font::TITLE) + gap : 0;
    const int primary_rows = side_by_side_ ? 1 : 2;
    const int available = height_ - header - primary_rows * (captions ? body : 0) -
                          primary_rows * gap - bar;
    const int value_space = std::max(body, std::min(height_ / (expanded_ ? 4 : primary_rows),
                                                   available / primary_rows));
    auto &battery = readings_[0];
    auto &range = readings_[1];
    const Font battery_font = fit(battery.text.c_str(), cell, value_space, Font::VALUE);
    const Font range_font = fit(range.text.c_str(), cell, value_space, expanded_ || side_by_side_ ? Font::VALUE : Font::TITLE);
    const int battery_height = ui::line_height(battery_font);
    const int range_height = ui::line_height(range_font);
    const int primary_height = (side_by_side_ ? std::max(battery_height, range_height) : battery_height + range_height + gap)
                              + (captions ? primary_rows * body : 0);
    const int remaining = height_ - header - primary_height - gap - bar;
    const int detail_gap = std::max(1, ui::px(6));
    const int detail_columns = side_by_side_ ? std::clamp((width_ + gap) / ui::px(115), 2, 3) : 1;
    const int detail_width = (width_ - (detail_columns - 1) * gap) / detail_columns;
    const int detail_height = body + ui::line_height(Font::TITLE);
    const int detail_rows = std::max(0, remaining / (detail_height + detail_gap));
    const int count = std::count_if(readings_.begin() + primary_count, readings_.end(),
                                    [](const Reading &reading) { return reading.value != nullptr; });
    const int visible_rows = std::min(detail_rows, (count + detail_columns - 1) / detail_columns);
    const int unused = remaining - visible_rows * (detail_height + detail_gap);
    const int inset = std::max(0, unused / 2);
    if (title_) {
      show(title_, heading);
      if (heading) {
        place(title_, 0, inset, width_, Font::TITLE);
        ui::set_color(title_, theme::INK);
      }
    }
    const int top = inset + header;
    draw(battery, 0, top, cell, battery_font, captions);
    draw(range, side_by_side_ ? cell + gap : 0,
         side_by_side_ ? top : top + battery_height + (captions ? body : 0) + gap, cell, range_font, captions);

    const int bar_top = top + primary_height + gap;
    show(track_, bar_top + bar <= height_);
    lv_obj_set_pos(track_, 0, bar_top);
    lv_obj_set_size(track_, width_, bar);
    const int active = battery_ > 0 ? std::max(1, static_cast<int>(std::lround(width_ * battery_ / 100))) : 0;
    show(fill_, active > 0);
    if (active > 0) lv_obj_set_size(fill_, active, bar);
    ui::set_fill(track_, Tone::NORMAL, theme::TRACK);
    ui::set_fill(fill_, battery_ <= 15 ? Tone::ALERT : battery_ <= 25 ? Tone::BUSY : Tone::GOOD, theme::ACCENT);

    int detail = 0;
    for (size_t index = primary_count; index < readings_.size(); ++index) {
      auto &reading = readings_[index];
      if (!reading.value) continue;
      const int row = detail / detail_columns;
      const bool visible = row < visible_rows;
      show(reading.value, visible);
      show(reading.caption, visible);
      if (visible) {
        const int x = (detail % detail_columns) * (detail_width + gap);
        const int y = bar_top + bar + detail_gap + row * (detail_height + detail_gap);
        draw(reading, x, y, detail_width,
             fit(reading.text.c_str(), detail_width, detail_height - body, Font::TITLE), true);
      }
      ++detail;
    }
  }

  const tessera::Plugin *plugin_;
  std::array<Reading, keys.size()> readings_{};
  lv_obj_t *prompt_{}, *title_{}, *track_{}, *fill_{};
  int width_{}, height_{};
  double battery_ = -1;
  bool expanded_{}, side_by_side_{};
};

}  // namespace

void Myskoda::setup() {
  add_tile("vehicle", [this]() { return new VehicleTile(this); });
}

}  // namespace esphome::myskoda
