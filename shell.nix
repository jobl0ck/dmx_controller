{ pkgs ? import <nixpkgs> {} }:

pkgs.mkShell {
  buildInputs = with pkgs; [
    cmake
    gcc-arm-embedded
    libusb1
    openocd
    picotool
  ];

  shellHook = ''
    export PICO_SDK_PATH="$PWD/lib/pico-sdk"
    export PKG_CONFIG_PATH=${pkgs.libudev}
    '';
}