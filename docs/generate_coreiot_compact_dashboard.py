"""Create a compact CoreIoT dashboard from the existing v2 JSON.

The grouped cards use ThingsBoard's HTML Value Card schema:
https://thingsboard.io/downloads/temperature_html_value_card.json
The chart uses the existing CoreIoT time-series widget with multiple
data keys and a second Y axis for percent values.
"""

from copy import deepcopy
import json
from pathlib import Path


HERE = Path(__file__).resolve().parent
SOURCE = HERE / "coreiot-esp32s3-soil-ai-dashboard.json"
OUTPUT = HERE / "coreiot-esp32s3-compact-dashboard.json"
DEVICE_ID = "cb2e1670-ca13-11f0-b529-c7574d2602e9"

dashboard = json.loads(SOURCE.read_text(encoding="utf-8"))
config = dashboard["configuration"]
widgets = config["widgets"]
layout = config["states"]["default"]["layouts"]["main"]["widgets"]


def widget_id(title):
    return next(
        ident for ident, widget in widgets.items()
        if widget["config"].get("title") == title
    )


temperature_card = widget_id("Nhiệt độ")
ai_card = widget_id("AI · Trạng thái")
environment_chart = widget_id("Nhiệt độ · 1 giờ")
humidity_chart = widget_id("Độ ẩm không khí · 1 giờ")
soil_chart = widget_id("Độ ẩm đất · 1 giờ")
score_chart = widget_id("AI · Điểm cảnh báo · 1 giờ")
fan_manual = widget_id("Quạt · Thủ công")
pump_manual = widget_id("Máy bơm · Thủ công (30 giây)")
fan_auto = widget_id("Quạt · Tự động theo nhiệt độ")
pump_auto = widget_id("Bơm · Tự động theo độ ẩm đất")
fan_threshold = widget_id("Ngưỡng bật quạt")
pump_threshold = widget_id("Ngưỡng tưới · Độ ẩm đất")

temperature_key = deepcopy(
    widgets[environment_chart]["config"]["datasources"][0]["dataKeys"][0]
)
humidity_key = deepcopy(
    widgets[humidity_chart]["config"]["datasources"][0]["dataKeys"][0]
)
soil_key = deepcopy(widgets[soil_chart]["config"]["datasources"][0]["dataKeys"][0])
score_key = deepcopy(widgets[score_chart]["config"]["datasources"][0]["dataKeys"][0])

kept = {
    temperature_card, ai_card, environment_chart, score_chart,
    fan_manual, pump_manual, fan_auto, pump_auto, fan_threshold, pump_threshold,
}
for ident in list(widgets):
    if ident not in kept:
        del widgets[ident]
        del layout[ident]


def data_key(name, color, units="", decimals=None, index=1):
    key = deepcopy(temperature_key)
    key.update(
        name=name,
        label=name,  # HTML Value Card placeholders match the data-key label.
        color=color,
        units=units,
        decimals=decimals,
        _hash=index / 20,
    )
    key["settings"] = {}
    return key


def placeholder(name, decimals=None):
    suffix = f":{decimals}" if decimals is not None else ""
    return "$" + "{" + name + suffix + "}"


CARD_CSS = """
.iot-summary {height:100%;box-sizing:border-box;padding:8px 16px;
  display:flex;flex-direction:column;justify-content:center;gap:10px;
  font-family:Roboto,Arial,sans-serif;color:#172554}
.iot-metrics {display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:10px}
.iot-metric {min-width:0;border-right:1px solid #e2e8f0;padding-right:8px}
.iot-metric:last-child {border-right:0}
.iot-label {display:block;color:#64748b;font-size:12px;line-height:1.3}
.iot-value {display:block;font-size:23px;font-weight:700;line-height:1.3;
  overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.iot-meta {border-top:1px solid #e2e8f0;padding-top:8px;color:#475569;
  font-size:12px;line-height:1.4}
.iot-ai-grid {display:grid;grid-template-columns:repeat(2,minmax(0,1fr));
  column-gap:12px;row-gap:8px}
.iot-ai-grid .iot-value {font-size:18px}
@media (max-width:700px) {
  .iot-metrics {grid-template-columns:repeat(2,minmax(0,1fr))}
  .iot-value {font-size:18px}
}
"""

ENV_HTML = f"""
<div class="iot-summary">
  <div class="iot-metrics">
    <div class="iot-metric"><span class="iot-label">Nhiệt độ</span>
      <strong class="iot-value">{placeholder("temperature", 1)} °C</strong></div>
    <div class="iot-metric"><span class="iot-label">Độ ẩm không khí</span>
      <strong class="iot-value">{placeholder("humidity", 1)} %</strong></div>
    <div class="iot-metric"><span class="iot-label">Độ ẩm đất</span>
      <strong class="iot-value">{placeholder("soil_moisture", 1)} %</strong></div>
  </div>
  <div class="iot-meta">Cảm biến đất hợp lệ: {placeholder("soil_sensor_valid")}
    &nbsp;·&nbsp; Đã hiệu chuẩn: {placeholder("soil_calibrated")}</div>
</div>
"""

AI_HTML = f"""
<div class="iot-summary">
  <div class="iot-ai-grid">
    <div><span class="iot-label">Trạng thái</span>
      <strong class="iot-value">{placeholder("ai_status")}</strong></div>
    <div><span class="iot-label">Nhu cầu tưới</span>
      <strong class="iot-value">{placeholder("ai_irrigation_status")}</strong></div>
    <div><span class="iot-label">Nhiệt độ dự báo sau 5 phút</span>
      <strong class="iot-value">{placeholder("ai_temperature_forecast", 1)} °C</strong></div>
    <div><span class="iot-label">Độ ẩm dự báo sau 5 phút</span>
      <strong class="iot-value">{placeholder("ai_humidity_forecast", 1)} %</strong></div>
  </div>
  <div class="iot-meta">Điểm cảnh báo: {placeholder("ai_score", 2)}
    &nbsp;·&nbsp; Giá trị thử nghiệm, không phải xác suất.</div>
</div>
"""


def make_html_card(ident, title, keys, html):
    widget = widgets[ident]
    widget["typeFullFqn"] = "system.cards.html_value_card"
    widget["type"] = "latest"
    card = widget["config"]
    datasource = deepcopy(card["datasources"][0])
    datasource["dataKeys"] = [
        data_key(name, color, units, decimals, index)
        for index, (name, color, units, decimals) in enumerate(keys, 1)
    ]
    card["datasources"] = [datasource]
    card.pop("configMode", None)
    card["settings"] = {"cardHtml": html, "cardCss": CARD_CSS}
    card["title"] = title
    card["showTitle"] = True
    card["backgroundColor"] = "#ffffff"
    card["color"] = "#172554"
    card["padding"] = "0px"
    card["useDashboardTimewindow"] = True
    card["displayTimewindow"] = False
    card["showLegend"] = False
    card["enableFullscreen"] = False
    card["units"] = ""
    card["decimals"] = None


make_html_card(
    temperature_card, "Môi trường",
    [
        ("temperature", "#ef4444", "°C", 1),
        ("humidity", "#0ea5e9", "%", 1),
        ("soil_moisture", "#16a34a", "%", 1),
        ("soil_sensor_valid", "#475569", "", None),
        ("soil_calibrated", "#475569", "", None),
    ],
    ENV_HTML,
)
make_html_card(
    ai_card, "AI và dự báo",
    [
        ("ai_status", "#7c3aed", "", None),
        ("ai_irrigation_status", "#0891b2", "", None),
        ("ai_temperature_forecast", "#f97316", "°C", 1),
        ("ai_humidity_forecast", "#0ea5e9", "%", 1),
        ("ai_score", "#7c3aed", "", 2),
    ],
    AI_HTML,
)


def series(template, name, label, color, units, axis, hash_value):
    key = deepcopy(template)
    key.update(name=name, label=label, color=color, units=units, _hash=hash_value)
    key["settings"] = dict(key.get("settings") or {}, yAxisId=axis)
    return key


environment = widgets[environment_chart]["config"]
environment["title"] = "Môi trường · 1 giờ"
environment["units"] = ""
environment["decimals"] = None
environment["datasources"][0]["dataKeys"] = [
    series(temperature_key, "temperature", "Nhiệt độ", "#ef4444", "°C", "default", 0.11),
    series(humidity_key, "humidity", "Độ ẩm không khí", "#0ea5e9", "%", "axis1", 0.22),
    series(soil_key, "soil_moisture", "Độ ẩm đất", "#16a34a", "%", "axis1", 0.33),
]
axis = environment["settings"]["yAxes"]["default"]
axis.update(units="°C", decimals=1, label="Nhiệt độ (°C)")
percent_axis = deepcopy(axis)
percent_axis.update(
    id="axis1", order=1, position="right", units="%", decimals=0,
    label="Độ ẩm (%)",
)
environment["settings"]["yAxes"]["axis1"] = percent_axis

scores = widgets[score_chart]["config"]
scores["title"] = "Điểm cảnh báo AI · 1 giờ"
scores["units"] = ""
scores["decimals"] = 2
scores["datasources"][0]["dataKeys"] = [
    series(score_key, "ai_score", "Tổng", "#7c3aed", "", "default", 0.44),
    series(score_key, "ai_heat_score", "Nguy cơ nóng", "#dc2626", "", "default", 0.55),
    series(score_key, "ai_irrigation_score", "Cần tưới", "#0284c7", "", "default", 0.66),
]
scores["settings"]["yAxes"]["default"].update(
    units="", decimals=2, label="Điểm 0–1", min=0, max=1,
)
for chart in (environment, scores):
    chart["settings"]["dataZoom"] = False
    chart["settings"]["legendConfig"].update(
        showAvg=False, showLatest=True,
    )


positions = [
    (temperature_card, 0, 0, 12, 8),
    (ai_card, 0, 12, 12, 8),
    (environment_chart, 8, 0, 12, 11),
    (score_chart, 8, 12, 12, 11),
    (fan_manual, 19, 0, 6, 8),
    (pump_manual, 19, 6, 6, 8),
    (fan_auto, 19, 12, 6, 8),
    (pump_auto, 19, 18, 6, 8),
    (fan_threshold, 27, 0, 12, 5),
    (pump_threshold, 27, 12, 12, 5),
]
for mobile_order, (ident, row, col, width, height) in enumerate(positions, 1):
    widget = widgets[ident]
    widget.update(row=row, col=col, sizeX=width, sizeY=height)
    layout[ident].update(
        row=row, col=col, sizeX=width, sizeY=height,
        mobileOrder=mobile_order, mobileHeight=height,
    )

dashboard["title"] = "ESP32S3 | Tổng quan gọn v3"
dashboard["name"] = dashboard["title"]
config["description"] = (
    "Môi trường, dự báo AI, điều khiển quạt và bơm trên thiết bị ESP32S3. "
    "Bơm tự động chỉ dùng độ ẩm đất sau khi hiệu chuẩn tại web ESP32-S3."
)

aliases = list(config["entityAliases"].values())
assert len(aliases) == 1
assert aliases[0]["filter"]["singleEntity"]["id"] == DEVICE_ID
assert len(widgets) == len(layout) == len(positions) == 10
assert set(widgets) == set(layout)
assert all(ident == widget["id"] for ident, widget in widgets.items())
for index, (_, row_a, col_a, width_a, height_a) in enumerate(positions):
    for _, row_b, col_b, width_b, height_b in positions[index + 1:]:
        assert not (
            row_a < row_b + height_b and row_b < row_a + height_a
            and col_a < col_b + width_b and col_b < col_a + width_a
        ), "Dashboard widgets overlap"
assert [
    key["name"] for key in environment["datasources"][0]["dataKeys"]
] == ["temperature", "humidity", "soil_moisture"]
assert set(environment["settings"]["yAxes"]) == {"default", "axis1"}
assert all(
    widgets[ident]["config"]["settings"]["onButtonIcon"]["showIcon"]
    and widgets[ident]["config"]["settings"]["offButtonIcon"]["showIcon"]
    for ident in (fan_manual, pump_manual, fan_auto, pump_auto)
)
for ident in (temperature_card, ai_card):
    card = widgets[ident]["config"]
    keys = card["datasources"][0]["dataKeys"]
    html = card["settings"]["cardHtml"]
    assert all(
        placeholder(key["label"], key["decimals"]) in html
        for key in keys
    ), "HTML card placeholder/data key mismatch"
    assert html.count("$" + "{") == len(keys)

OUTPUT.write_text(json.dumps(dashboard, ensure_ascii=False, indent=2) + "\n",
                  encoding="utf-8")
print(f"Created {OUTPUT.name}: {len(widgets)} widgets, device {DEVICE_ID}")
