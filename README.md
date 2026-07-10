# Ultrabots

Ultrabots is an Unreal Engine 5.8 C++ project for a real-time robot command and combat game built around battlefield power infrastructure. It uses modular C++ systems with Blueprint support.

The historical reference has been identified as **Ultrabots** (NovaLogic/Electronic Arts, 1993; **Xenobots** in Europe). The reference game combined direct first-person robot control with tactical command of multiple autonomous units. Advancing across the battlefield depended on extending and protecting a relay power grid; robots outside coverage survived temporarily on batteries.

This is not a factory or production-line game. Conveyors, recipes, extraction, and machine-processing classes created during the initial mistaken brief are retained only as dormant experimental scaffolding. They are not current design pillars or roadmap commitments.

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

## Open the project

Open `Ultrabots.uproject` with Unreal Engine 5.8. Core tuning and content belong in Blueprint classes and Data Assets; reusable gameplay rules belong in C++.
