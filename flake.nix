{
	description = "A basic flake with a shell";
	inputs = {
		nixpkgs = {
			url = "github:NixOS/nixpkgs/nixos-25.05";
		};
		systems = {
			url = "github:nix-systems/default";
		};
		flake-utils = {
			url = "github:numtide/flake-utils";
			inputs.systems.follows = "systems";
		};
	};

	outputs = {
		nixpkgs,
		flake-utils,
		...
	}:
		flake-utils.lib.eachDefaultSystem (
			system: let
				pkgs =
					import nixpkgs {
						inherit system;
					};
			in {
				devShells.default =
					pkgs.mkShell {
						packages = with pkgs; [
							(python313.withPackages (_: [
										python313Packages.pybind11
										python313Packages.uv
										python313Packages.pytest
                                        python313Packages.auditwheel
                                        python313Packages.build
									]))
							libqalculate
							curl
						];
						NIX_LD_LIBRARY_PATH =
							pkgs.lib.makeLibraryPath (with pkgs; [
									curl
								]);
						shellHook = ''
							#shell config here
							export LIBQALC_PATH=${pkgs.libqalculate}/lib/libqalculate.so
						'';
					};
			}
		);
}
