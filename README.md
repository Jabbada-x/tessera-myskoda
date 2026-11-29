<a href="https://www.buymeacoffee.com/Jabbada" target="_blank"><img src="https://cdn.buymeacoffee.com/buttons/v2/default-yellow.png" alt="Buy Me a Coffee" style="height: 60px !important;width: 217px !important;" ></a>

# MyŠkoda for Tessera

[Deutsch](README.de.md)

See your Škoda's battery level and estimated range on a [Tessera](https://github.com/MaxGramser/homeassistant_espscreen) display. Larger tiles add vehicle and charging details as space allows. The plugin reads the selected Home Assistant entities.

![Compact and full-page tile in the light and dark themes](store.png)

## Set up

1. Set up either the [MySkoda custom integration](https://github.com/skodaconnect/homeassistant-myskoda) or the [Škoda integration in Home Assistant Core](https://www.home-assistant.io/integrations/skoda/). Check that the vehicle's battery and range sensors have values.
2. In Tessera, open **Plugins → Add with a link** and paste `https://github.com/Jabbada-x/tessera-myskoda`.
3. Enable MyŠkoda for the display. In the layout editor, add the **Škoda vehicle** tile, name it for your vehicle and select its battery-level and range sensors.
4. For a tile of at least 2×2, select the optional entities you want to see. Save the layout and build and install the screen firmware.

## Entity selection

| Option | Select in Home Assistant |
| --- | --- |
| Battery level | Traction battery state of charge in % |
| Range | Estimated range in km or mi. For a plug-in hybrid, choose electric range if you only want the battery's range. |
| Vehicle lock | Vehicle lock binary sensor (device class **lock**) or a lock entity |
| Charging power | Charging power sensor in W or kW |
| Odometer | Mileage sensor in km or mi |
| Charging state | Charging-state sensor |
| Remaining charge time | Duration sensor in minutes, seconds or hours |
| Charge limit | Target state of charge in % |
| Charge type | AC/DC charge-type sensor |
| Charging cable | Charging-cable connection binary sensor |

In a 1×1 tile, battery and range use the available space. From 2×2, selected details fill the available rows in the order above. For more details use a taller tile or the full page. Unavailable readings display a dash. A reported zero is displayed as zero.

Available entities depend on the vehicle and integration. The old custom integration's API was scheduled to shut down in late November 2026. If your sensors have stopped updating, use the Core integration for the values it provides. Each tile can select entities for a different vehicle. [MySkoda migration FAQ](https://github.com/skodaconnect/homeassistant-myskoda/blob/main/docs/skoda_ha_integration_faq.md)

## Compatibility

Requires Tessera plugin API 0.25 or later. Preview fixtures use synthetic data. Physical display testing is pending.

## License

MIT. MyŠkoda for Tessera is a community plugin.
