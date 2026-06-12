# togglesplit

Hyprland plugin experiment for smart alternating split direction.

Current milestone: hooks Hyprland's layout target creation and preselects the next dwindle split direction. Normal-shaped focused tiles alternate between left/right and up/down splits; very wide/tall tiles force the saner split axis.

## NixOS dev shell

```sh
nix develop
make
```

Hyprland plugins should be built against headers matching the running Hyprland ABI. If your flake registry points at a different nixpkgs than your system, override it with your system nixpkgs path:

```sh
SYSTEM_NIXPKGS=$(nix registry list | awk '/^system flake:nixpkgs / { sub("path:", "", $3); print $3 }')
nix develop --override-input nixpkgs "path:$SYSTEM_NIXPKGS"
make
```

## Build without nix develop

```sh
make
```

or:

```sh
cmake -B build
cmake --build build
```

## Test load

```sh
hyprctl plugin load "$(pwd)/togglesplit.so"
hyprctl plugin unload "$(pwd)/togglesplit.so"
```

On this NixOS machine, rebuild/reload and test with Ghostty via `SUPER+ENTER`:

```sh
./scripts/test-reload
```

## Configuration

```ini
plugin:togglesplit {
    enabled = true
    wide_ratio = 1.35
    tall_ratio = 1.35
    min_width = 0
    min_height = 0
}
```

Behavior:

- focused tile wider than `wide_ratio`: preselect left/right split
- focused tile taller than `tall_ratio`: preselect up/down split
- otherwise: alternate between left/right and up/down
- `min_width` / `min_height` are optional safeguards; `0` disables them

## hyprpm

```sh
hyprpm add .
hyprpm enable togglesplit
hyprpm reload
```
