# Release checklist

1. Confirm the intended owner, repository URL, license and version in app-builder.json, LICENSE, package/DEBIAN/control and settings.c. Update these before publishing under another account.
2. Run `sh release.sh` and `(cd build && sha256sum -c SHA256SUMS)`. Inspect the two home screen and four settings PNGs. Do not add raw framebuffer dumps or videos of other applications.
3. Push the source tree to the intended GitHub repository. Create release `v1.2.0` with the top section of CHANGELOG.md and attach the Debian package, USB ZIP and SHA256SUMS. The GitHub workflow builds artifacts only.
4. Use the [official AppBuilder CLI](https://github.com/CardputerZero/AppBuilder) from this project root. This project uses its own package build to include the APPLaunch drop-in and library. Submit the resulting package directly.

```sh
git clone https://github.com/CardputerZero/AppBuilder.git ../AppBuilder
../AppBuilder/czdev login
../AppBuilder/czdev publish --deb build/cp0-snow_1.2.0_arm64.deb
```

The last command uploads a package and opens a public submission. Check that the repository URL is live first. The store verifies ownership and uniqueness. Review the proposed SN0W share code (zero), the launcher integration, and removal permissions with the maintainers. A local policy check does not guarantee acceptance.
