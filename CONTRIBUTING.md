# Contributing to Ultrabots

Thanks for helping improve Ultrabots. This project is an Unreal Engine 5.8 prototype for a real-time robot command and combat game built around battlefield power infrastructure.

## Good first contributions

- Playtest reports using `Docs/PLAYTEST.md`.
- Bug reports with clear reproduction steps.
- Documentation fixes and project-direction clarifications.
- Focused C++ fixes that improve existing systems.
- Small Blueprint-facing tuning hooks that support the current prototype.

Please open an issue before starting large features, major refactors, new robot roles, new third-party assets, or anything that changes the core design direction.

## Before you start

- Read `README.md` and `Docs/PROJECT_DIRECTION.md`.
- Use Unreal Engine 5.8.
- Keep the game original. Do not submit copied art, maps, prose, UI, audio, code, exact silhouettes, or protected expression from reference games.
- Do not commit generated Unreal folders such as `Binaries`, `DerivedDataCache`, `Intermediate`, `Saved`, `Packaged`, `.vs`, or local solution files.
- Include provenance for any new third-party asset, and do not add assets whose license allows game use only through a personal account or cannot be redistributed in this repository.

## Local setup

1. Clone the repository.
2. Open `Ultrabots.uproject` in Unreal Engine 5.8.
3. Let Unreal generate local project files if needed.
4. Build the `UltrabotsEditor` target.
5. Press Play and run the prototype smoke test in `Docs/PLAYTEST.md`.

## Development guidelines

- Keep changes small and focused.
- Prefer existing Unreal naming and module patterns.
- Put reusable gameplay rules in C++ and tuning/content in Blueprint classes or Data Assets.
- Update docs when player-facing behavior, controls, setup, or asset provenance changes.
- Avoid broad formatting churn in generated or engine-managed files.
- Treat binary asset changes carefully. Explain why each `.uasset`, `.umap`, texture, model, or audio file changed.

## Pull request checklist

Before opening a pull request:

- The project opens in Unreal Engine 5.8.
- The relevant target builds.
- Play mode starts without new startup errors.
- The changed behavior has been smoke-tested.
- New controls, setup steps, asset sources, or design changes are documented.
- The pull request explains what changed, why it changed, and how it was tested.

## Licensing note

This repository does not yet include a project-wide open-source license. Until a `LICENSE` file is added, substantial outside code or asset contributions should be discussed with the maintainer before submission. By contributing, you confirm that you have the right to submit the material and that it does not violate third-party licenses.
