# Ultrabots

Ultrabots is an Unreal Engine 5.8 C++ project for a real-time robot command and combat game built around battlefield power infrastructure. It uses modular C++ systems with Blueprint support.

The historical reference has been identified as **Ultrabots** (NovaLogic/Electronic Arts, 1993; **Xenobots** in Europe). The reference game combined direct first-person robot control with tactical command of multiple autonomous units. Advancing across the battlefield depended on extending and protecting a relay power grid; robots outside coverage survived temporarily on batteries.

This is not a factory or production-line game. Conveyors, recipes, extraction, and machine-processing classes created during the initial mistaken brief are retained only as dormant experimental scaffolding. They are not current design pillars or roadmap commitments.

## Project status

This repository is a playable prototype. Public contributions are welcome for playtest feedback, bug reports, documentation improvements, focused C++ fixes, and small Blueprint-facing gameplay improvements.

Large design changes, substantial new assets, copied reference material, or third-party content should start with an issue before work begins. The active direction is documented in [Project Direction](Docs/PROJECT_DIRECTION.md).

## Current pillars

- Unreal Engine 5 with modular C++ and Blueprint-facing systems.
- Multiple specialized robots as the player's central units.
- Direct unit control plus a tactical command layer and autonomous orders.
- Spatial power generation, relay distribution, demand, capacity, batteries, efficiency, outages, brownouts, overloads, and upgrades.
- Combat and maneuver decisions shaped by power coverage and infrastructure vulnerability.
- Original names, fiction, silhouettes, visual design, audio, maps, and exact implementation rather than copied protected expression.

See [Original Game Mechanics](Docs/ORIGINAL_GAME_MECHANICS.md) and [Project Direction](Docs/PROJECT_DIRECTION.md) for the canonical design brief.

## Playable prototype

Open the project and press **Play**. The prototype arena is generated automatically.

Mission: extend the cyan relay network across the arena and destroy the red enemy command core. Three original robot roles are available:

- **1 — Bastion:** durable assault platform with heavy firepower and a short battery reserve.
- **2 — Conduit:** grid engineer carrying six deployable relays.
- **3 — Wisp:** fast reconnaissance platform with a long battery reserve and light weaponry.

Controls:

- `WASD`: move
- Mouse: aim camera
- Left mouse: fire
- `1`, `2`, `3`: instantly switch robots
- `Q`: cycle operational robots
- `Tab`: toggle tactical command view
- `E`: deploy a relay while controlling Conduit
- Mouse wheel: tactical-camera zoom

Powered coverage is drawn as cyan rings. Outside coverage, a robot switches to its onboard battery; performance falls as the battery approaches empty. Enemy turrets defend the command core. Destroying the core wins the mission; losing all three robots ends it.

## Contributing

Start with [CONTRIBUTING](CONTRIBUTING.md). It covers local setup, project scope, pull request expectations, validation steps, and asset provenance rules.

Useful entry points:

- [Playtest guide](Docs/PLAYTEST.md) for hands-on feedback.
- [Original Game Mechanics](Docs/ORIGINAL_GAME_MECHANICS.md) for historical functional context.
- [Project Direction](Docs/PROJECT_DIRECTION.md) for the active design brief.
- [Third-party asset provenance](Docs/ASSET_LICENSES.md) for included asset licenses.

Generated Unreal folders such as `Binaries`, `DerivedDataCache`, `Intermediate`, `Saved`, and `Packaged` should stay out of commits.

## License

No project-wide open-source license has been selected yet. Until a `LICENSE` file is added, treat the original code, content, and documentation in this repository as all rights reserved. Third-party assets retain their own license terms; see [Third-party asset provenance](Docs/ASSET_LICENSES.md).

## Open the project

Open `Ultrabots.uproject` with Unreal Engine 5.8. Core tuning and content belong in Blueprint classes and Data Assets; reusable gameplay rules belong in C++.
