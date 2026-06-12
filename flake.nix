{
  description = "Development shell for the togglesplit Hyprland plugin";

  # Use the user's nixpkgs flake registry entry. On NixOS, point this registry
  # at the same nixpkgs revision as your system for matching Hyprland headers.
  inputs.nixpkgs.url = "flake:nixpkgs";

  outputs = { nixpkgs, ... }:
    let
      systems = [ "x86_64-linux" "aarch64-linux" ];
      forAllSystems = nixpkgs.lib.genAttrs systems;
    in {
      devShells = forAllSystems (system:
        let pkgs = nixpkgs.legacyPackages.${system};
        in {
          default = pkgs.mkShell {
            packages = with pkgs; [
              cmake
              gcc
              gnumake
              pkg-config

              aquamarine
              hyprcursor
              hyprgraphics
              hyprland
              hyprlang
              hyprutils
              libdrm
              libglvnd
              libinput
              mesa
              pango
              pixman
              systemd
              wayland
              libxkbcommon
              xcbutilerrors
              xcbutilwm
            ];
          };
        });
    };
}
