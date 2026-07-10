# Relay Front Playtest

The battlefield is approximately 2 miles by 2 miles (3.22 km by 3.22 km), for a total area of roughly four square miles.

## Start

For the ready-to-play build, launch `Packaged\Windows\Ultrabots.exe`. To work in the editor, open `Ultrabots.uproject` in Unreal Engine 5.8 and press Play. The game uses the engine's default template map as a clean host and generates the complete prototype arena at runtime.

## Intended first run

1. Press `2` to take control of Conduit.
2. Follow the existing cyan relay corridor toward the red side of the arena.
3. Near the edge of a cyan coverage ring, press `E` to deploy another relay.
4. Repeat to create a safe powered route. Watch the battery and power bars while outside coverage.
5. Use `Tab` to inspect the battlefield from tactical view.
6. Press `1` to switch to Bastion and advance along the powered corridor.
7. Destroy defensive turrets and then the large red command core.

## Situation command

Press `Tab` to enter the command view. Number keys select a roster unit without leaving the map; `Enter` takes direct control.

- Right mouse: go to the pointed location.
- `H`: hold position.
- `J`: sentry around the pointed location.
- `P`: patrol and engage.
- `G`: seek and engage.
- `R`: return to base for powered repair.
- `F5`: prioritize the field net.
- `F6`: prioritize repairs.
- `F7`: prioritize relay construction.

Remote orders require an intact communications subsystem and live net coverage. Unoccupied robots continue executing their assigned programs.

## Role equipment

- Bastion carries the long-range Arc-Lance plasma weapon. It is powerful but draws heavily on the grid or battery.
- Conduit carries six siege missiles and six relays. `E` deploys a relay; `F` recovers a nearby friendly relay. Relay stock is rebuilt when Conduit is serviced at base, based on construction power allocation.
- Wisp has the longest battery endurance and six sensor-cold mines. `E` deploys a mine.

Enemy defenses can target relay nodes. Destroying a relay can deactivate every downstream node, while redundant links provide alternate routes.

The base broadcasts power across roughly 600 meters. Field relays cover approximately 500 meters and can link across approximately 520 meters. Each active relay consumes 0.32 MW of the base's NET allocation, so a long penetration chain may require `F5` net priority while dense redundant grids trade electrical capacity for resilience.

Approximate role speeds at full power are 48 km/h for Bastion, 30 km/h for Conduit, and 72 km/h for Wisp. Their battery capacities are balanced around those traversal speeds and the new kilometer-scale battlefield.

Wisp (`3`) can scout far beyond coverage but cannot sustain a long firefight. Bastion has the strongest weapon and armor but the shortest battery endurance. Conduit is strategically essential and has only six relays, so placement matters.

## Visual language

- Cyan and blue: friendly units and powered infrastructure.
- Yellow or orange robot light: reduced available power.
- Red: hostile defenses, offline infrastructure, or critical failure.
- Ground rings: current generator and relay coverage.
- Industrial metal and powder-coated surfaces: optimized PBR materials imported from the licensed Fab packs recorded in `ASSET_LICENSES.md`.

All chassis, names, arena geometry, HUD, and visual language in this prototype are original project work. The design adapts high-level command-and-power relationships from the 1993 reference without copying its characters, art, maps, interface, fiction, or exact implementation.
