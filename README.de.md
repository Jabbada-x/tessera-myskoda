# MyŠkoda für Tessera

[English](README.md)

Die Kachel zeigt Akkustand und geschätzte Reichweite deines Škoda auf einem [Tessera-Display](https://github.com/MaxGramser/homeassistant_espscreen). Auf größeren Kacheln kommen Fahrzeug- und Ladedaten hinzu. Das Plugin liest die ausgewählten Home-Assistant-Entitäten.

![Kompakte Kachel im hellen Modus und Ganzseitenansicht im dunklen Modus](store.png)

## Einrichtung

1. Richte die [MySkoda-Integration über HACS](https://github.com/skodaconnect/homeassistant-myskoda) oder die [Škoda-Integration in Home Assistant Core](https://www.home-assistant.io/integrations/skoda/) ein. Prüfe, ob Akkustand und Reichweite Werte liefern.
2. Öffne in Tessera **Plugins → Mit einem Link hinzufügen** und füge `https://github.com/Jabbada-x/tessera-myskoda` ein.
3. Aktiviere MyŠkoda für dein Display. Füge im Layout-Editor die Kachel **Škoda-Fahrzeug** hinzu, gib ihr einen Namen und wähle die Sensoren für Akkustand und Reichweite aus.
4. Wähle bei einer Kachel ab 2×2 die gewünschten Zusatzwerte. Speichere das Layout und baue und installiere die Display-Firmware.

| Kacheloption | Entität in Home Assistant |
| --- | --- |
| Akkustand | Ladezustand der Antriebsbatterie in % |
| Reichweite | Geschätzte Reichweite in km oder mi. Bei einem Plug-in-Hybrid kannst du die elektrische Reichweite wählen. |
| Verriegelung | Binärsensor für die Fahrzeugverriegelung (Geräteklasse **lock**) oder Schlossentität |
| Ladeleistung | Ladeleistung in W oder kW |
| Kilometerstand | Kilometerstand in km oder mi |
| Ladestatus | Sensor für den Ladestatus |
| Restladezeit | Dauer in Minuten, Sekunden oder Stunden |
| Ladelimit | Zielladestand in % |
| Ladeart | AC/DC-Ladeverfahren |
| Ladekabel | Binärsensor für die Ladekabelverbindung |

Auf 1×1 stehen Akkustand und Reichweite im Mittelpunkt. Ab 2×2 füllen ausgewählte Zusatzwerte die verfügbaren Zeilen in der Reihenfolge der Tabelle. Für mehr Details verwende eine höhere Kachel oder eine ganze Seite. Fehlende Werte erscheinen als Strich. Eine gemeldete Null erscheint als Null.

Welche Werte verfügbar sind, hängt vom Fahrzeug und von der Integration ab. Die Abschaltung der alten API war für Ende November 2026 angekündigt. Wenn sich deine Sensoren nicht mehr aktualisieren, kannst du die verfügbaren Werte aus der Core-Integration auswählen. Pro Kachel können die Entitäten eines anderen Fahrzeugs gewählt werden. [MySkoda-FAQ zur Umstellung](https://github.com/skodaconnect/homeassistant-myskoda/blob/main/docs/skoda_ha_integration_faq.md)

Das Plugin benötigt Tessera-Plugin-API 0.25 oder neuer. Die Vorschau nutzt Beispieldaten. Der Test auf physischen Displays steht noch aus.
