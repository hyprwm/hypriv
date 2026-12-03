{
  lib,
  stdenv,
  cmake,
  pkg-config,
  hyprtoolkit,
  hyprutils,
  libxkbcommon,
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
    hyprtoolkit
    hyprutils
    libxkbcommon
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
