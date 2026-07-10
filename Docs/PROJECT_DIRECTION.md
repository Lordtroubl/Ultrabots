# Ultrabots Project Direction

This document supersedes the factory-oriented export that initialized the repository.

## Design statement

Build a modern real-time robot command and combat game in which the player alternates between direct control of specialized machines and tactical command of the whole squad. Territorial reach is created by a physical power network. Every advance, retreat, weapon burst, sensor sweep, repair, and autonomous order competes for electrical capacity.

## Adapted mechanics

The project will preserve functional relationships from the 1993 reference while creating original expression.

| Historical functional idea | Ultrabots adaptation |
|---|---|
| Switch direct control among several robots | A command-link system supporting first- or third-person possession of any connected friendly unit |
| Autonomous strategic orders | Data-driven order queue: move, patrol, engage, pursue, shadow, retreat, defend relay, build relay, and recover |
| Three interdependent robot roles | Original chassis families: **Bastion** combat platform, **Conduit** grid engineer, and **Wisp** reconnaissance platform |
| Base-fed relay chain | Graph-based field network with generators, wireless relay radius, cable or beam links, edge capacity, damage, and network partitions |
| Limited battery operation beyond the grid | Onboard storage with charge rate, discharge rate, efficiency, heat, reserve policy, and emergency return behavior |
| Damage makes robots harder to operate | Component damage to locomotion, sensors, weapons, cooling, communications, battery, and power conversion |
| Tactical map and cockpit combat | Seamless tactical overview with command issuing, coverage visualization, alerts, and rapid unit possession |
| Return to base for repair | Field repair with limited supplies plus slower full restoration at an original service structure |
| Destroy the enemy base | Varied mission objectives: disable a command core, sever a grid, rescue stranded units, defend relays, escort an engineer, or extract data |

The chassis names above are working names created for this project and should receive clearance before release.

## Robot visual direction

The original manual is used as a functional silhouette reference, not as a source of production art or traced geometry. The current modular prototypes translate the three recognizable role ideas into newly authored forms:

- **Bastion** is an upright armored biped with a compact cockpit, broad shoulders, forearm hardware, and planted feet.
- **Conduit** is a low six-legged engineering platform with forward weapon pods and a raised segmented relay/launcher tail.
- **Wisp** is a compact birdlike recon walker with a rounded drive housing, minimal upper body, long reverse-jointed legs, and wide feet.

Final production models should preserve this role readability while using original proportions, panel layouts, materials, joints, cockpits, weapons, animation, and surface detail. The modern visual target is rugged field robotics with readable mechanisms and restrained emissive power accents.

## Power as the central strategy

The modern system is deliberately deeper than the original proximity rule:

- Generators contribute output with efficiency curves and upgrade paths.
- Relay nodes create spatial coverage and connect a network graph.
- Links and relays impose transfer capacities.
- Robots request variable power for movement, weapons, sensors, cloaking, cooling, and repairs.
- Priority policies decide which loads survive a shortage.
- Brownouts reduce capability before total shutdown.
- Overloads trip links, damage components, or fragment a grid.
- Batteries bridge outages and enable limited operations outside coverage.
- Damaged or inefficient equipment wastes power and creates heat.
- Enemy action can jam, capture, bypass, or destroy infrastructure.
- The tactical map visualizes coverage, flow, capacity, faults, and predicted battery endurance.

The intended decision is never merely “is this robot powered?” It is “where should scarce power go, how far can this force safely extend, and what happens when the network is attacked?”

## First vertical slice

1. One original recon robot with direct possession and autonomous patrol.
2. One generator, several relays, and visible spatial coverage.
3. Battery charging inside coverage and discharge outside it.
4. Tactical-map selection and instant unit switching.
5. Move, patrol, retreat, and defend-relay orders.
6. A small opposing force able to damage a relay.
7. Brownout, overload, network split, and recovery states.
8. A mission to extend coverage, recover a stranded unit, and return it safely.

## Technical architecture

The primary runtime areas are now:

```text
Source/Ultrabots/
  Core/
  Player/
  Robots/
  Command/
  TacticalMap/
  AI/
  Combat/
  Damage/
  Power/
  Missions/
  Progression/
  SaveSystem/
```

Existing `Items`, `Inventory`, `Resources`, `Logistics`, and `Machines` code is optional scaffolding. Inventory may later support ammunition or repair supplies. The other systems remain outside the active roadmap unless a future design explicitly needs them.

## Explicitly not assumed

- Production Line is not a reference.
- Factory simulation is not the core genre.
- Car production is not part of the design.
- Station-by-station manufacturing is not inherited from the original.
- Conveyors, extraction, recipes, and throughput optimization are not current pillars.
- Original robot names, fiction, characters, art, exact silhouettes or proportions, audio, maps, UI, prose, and code will not be copied.

## Next implementation milestone

Replace the temporary `FName`-grouped test grid with a spatial relay-network model, then connect the existing power-test robot to coverage and onboard battery state. This establishes the reference game's defining relationship before combat breadth is added.
