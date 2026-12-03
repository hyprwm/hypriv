{
  lib,
  stdenv,
  cmake,
  pkg-config,
  cairo,
  exiv2,
  gtest,
  hyprtoolkit,
  hyprutils,
  libdrm,
  libxkbcommon,
  pixman,
  version ? "git",
}:
stdenv.mkDerivation {
  pname = "hypriv";
  inherit version;

  src = ../.;

  nativeBuildInputs = [
    cmake
    pkg-config
  ];

  buildInputs = [
    cairo
    exiv2
    gtest
    hyprtoolkit
    hyprutils
    libdrm
    libxkbcommon
    pixman
  ];

  strictDeps = true;

  meta = {
    homepage = "https://github.com/hyprwm/hypriv";
    description = "An image viewer for Wayland compositors";
    license = lib.licenses.bsd3;
    platforms = lib.platforms.linux;
    mainProgram = "hypriv";
  };
}
