sh <(curl -L https://nixos.org/nix/install) --no-daemon
. ~/.nix-profile/etc/profile.d/nix.sh

mkdir -p ~/.config/nix

cat > ~/.config/nix/nix.conf <<'EOF'
experimental-features = nix-command flakes
EOF


nix eval --impure --raw --expr '
let
  pkgs = (builtins.getFlake "nixpkgs").legacyPackages.x86_64-linux;
in
pkgs.pkgsCross.mingwW64.stdenv.cc.cc.version
'

nix eval --impure --raw --expr '
let
  pkgs = (builtins.getFlake "nixpkgs").legacyPackages.x86_64-linux;
in
pkgs.pkgsCross.mingw-msvcrt-x86_64.stdenv.cc.cc.version
'

NIXPKGS_ALLOW_UNSUPPORTED_SYSTEM=1 nix build --impure --expr '
let
  pkgs = (builtins.getFlake "nixpkgs").legacyPackages.x86_64-linux;
  cross = pkgs.pkgsCross.mingw-msvcrt-x86_64;

  gcc = cross.stdenv.cc.cc.override {
    threadsCross = null;
  };

in
cross.stdenv.cc.override {
  cc = gcc;
  extraPackages = [];
}
' --out-link ./gcc16


nix profile add ./gcc16
x86_64-w64-mingw32-g++ --version
x86_64-w64-mingw32-g++ -v 2>&1 | grep threads
