# togglesplit

Hyprland plugin experiment for smart alternating split direction.

Initial milestone: a minimal loadable plugin that verifies the Hyprland plugin API version and shows load/unload notifications.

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

## hyprpm

```sh
hyprpm add .
hyprpm enable togglesplit
hyprpm reload
```
