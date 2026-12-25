# Map Switcher (Geode 6.1.0 / GD 2.2091)

## Build with GitHub (no installs)
1. Create a GitHub repository and upload everything in this folder, including the hidden `.github` folder.
2. Open the Actions tab, run "Build Geode Mod" and wait for it to finish.
3. Download the "Build Output" artifact and unzip it to get the `.geode` file.

## Build on your PC
Install the Geode CLI and SDK (https://docs.geode-sdk.org), then run `geode build` in this folder.

## Install
Put the `.geode` file in the `geode/mods` folder of Geometry Dash and restart the game.

## Before sharing
Change `developer` and `id` in mod.json.

## Test checklist
- Switch forward and back on an official level, a saved level and an editor level.
- Check that the arrows don't overlap other pause menu buttons.
- Quit after switching and confirm the menus behave normally.
