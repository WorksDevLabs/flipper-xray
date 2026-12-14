# Third-party license review

X-Ray's original WorksDevLabs code and documentation are offered under the root MIT license. Third-party material remains subject to its own terms.

## Inventory and review status

| Component | Relationship | Status |
| --- | --- | --- |
| Flipper Zero / Momentum firmware SDK, including Furi, GUI, storage and ST25R3916 interfaces | External build/runtime interfaces referenced by src/xray2.c | Exact SDK revision, upstream license texts and linked binary obligations require verification before the next release |
| C standard library, Python and Node.js standard libraries | External toolchain/runtime or host test dependencies | Not relicensed by this project; verify redistribution obligations if bundled |
| Browser Web Serial and standard web APIs | External runtime interfaces | No external JavaScript imports or remote scripts identified in the reviewed viewer source |
| GitHub Actions | External CI tooling | Not part of the application distribution |

The source inventory and visible imports were reviewed; no standalone package dependency manifest was found. This is not a complete provenance or binary license audit. Ownership of images, historical contributions and any copied snippets must be confirmed by the maintainer. Existing release archives and binaries have not been modified or certified by this review.

Before a new release, verify the pinned SDK and toolchain licenses, any linked or bundled components, asset provenance, and required notices. Include the MIT license and applicable third-party notices in the new distribution. Do not replace historical release assets. Record unresolved obligations as blockers.
