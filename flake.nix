{
  description = "ESP8266 PlatformIO Environment with Python Modbus Simulator";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    flake-utils.url = "github:numtide/flake-utils";
  };

  outputs = {
    self,
    nixpkgs,
    flake-utils,
  }:
    flake-utils.lib.eachDefaultSystem (
      system: let
        pkgs = nixpkgs.legacyPackages.${system};

        pythonEnv = pkgs.python3.withPackages (ps: [
          ps.pymodbus
        ]);
      in {
        devShells.default = pkgs.mkShell {
          buildInputs = [
            pkgs.platformio
            pkgs.esptool

            pythonEnv
            pkgs.mbpoll
          ];

          shellHook = ''
            echo "ESP8266 PlatformIO & Modbus Dev Environment Ready!"
            echo "---------------------------------------------------"
            echo "Build ESP:       pio run"
            echo "Upload ESP:      pio run -t upload"
            echo "Monitor ESP:     pio device monitor"
            echo "---------------------------------------------------"
            echo "Python env includes 'pymodbus'."
            echo "Testing tool 'mbpoll' is also available."
          '';
        };
      }
    );
}
