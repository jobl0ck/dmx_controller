{ pkgs ? import <nixpkgs> {} }:

pkgs.mkShell {
  buildInputs = with pkgs; [
    cmake
    gcc-arm-embedded
    libusb1
    openocd
    picotool
    libx11
    libxrandr
    libxinerama
    libxcursor
    libxi
    libGL
    libGLX
    libclang.lib
    glibc
    glibc.dev
  ];

  shellHook = ''
    export PICO_SDK_PATH="$PWD/lib/pico-sdk"
    export PKG_CONFIG_PATH=${pkgs.libudev-zero}/lib/pkgconfig/
    export LIBCLANG_PATH=${pkgs.libclang.lib}/lib
    export CPATH=${pkgs.glibc.dev}/include
    export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:${pkgs.libGLX}/lib
    '';
}