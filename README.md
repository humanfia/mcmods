# Minecraft Bedrock server mods

Five C++20 ports of MIT-licensed Java mods for **Windows x64 Bedrock Dedicated Server 1.26.60.6** with **LeviLamina v26.60.14** and SymbolProvider v1.3.0. Choose one of the two `/ping` providers; they register the same command.

| Port | Java source | Behavior checked on the live server |
| --- | --- | --- |
| [guardian](guardian/) | [ojace8143/guardian](https://github.com/ojace8143/guardian) | With radius 2, a PvP attack was blocked near spawn and allowed away from it. TNT spared glass at the center and destroyed the outside control. |
| [PingCheck](PingCheck/) | [riique/PingCheck](https://github.com/riique/PingCheck) | Self and target `/ping` routing, 18 formatted responses including color transitions, and invalid target rejection. |
| [ping](ping/) | [supsm/ping](https://github.com/supsm/ping) | Player `/ping` routing, nine numeric responses in milliseconds, and a silent console invocation. |
| [Reply](Reply/) | [BaconCat1/Reply](https://github.com/BaconCat1/Reply) | `/r` after `/msg`, `/tell` and `/w`, including two-recipient selectors, reverse replies, and offline and missing peers. |
| [break-fast-mod-mc](break-fast-mod-mc/) | [leandroblandi/break-fast-mod-mc](https://github.com/leandroblandi/break-fast-mod-mc) | Simulated mining and controlled break events: 15 block checks covering tool type, steep pitch, disabled mode and unbreakable blocks. |

## Install a port

1. Stop the server and back up the world. Check the target versions above and the DLL's SHA-256 in the port's `PROVENANCE.json`.
2. Create `mods/<name>/` under the server directory using the `name` in `manifest.json`. Copy the manifest and the DLL from `bin/` side by side into that folder. For example, `mods/guardian/` should contain `manifest.json` and `guardian.dll`.
3. Start the server and check that LeviLamina loads and enables the mod. Test in a separate world before deploying to a production server.

Each folder includes generated source under `src/mod/`, an `xmake.lua` build definition, `mod_ir.json`, the original MIT `LICENSE`, and a provenance record with the pinned Java revision and file digests. Retain the license notices when redistributing. The server, SDK and simulated-player driver are not included.

## Verification and limits

All five DLLs ran under Wine 11.0 on the server versions above with in-process simulated players. The two `/ping` providers ran in separate server processes. Loopback actors have no RakNet peer RTT, so both reported `Latency unavailable`. For numeric checks a separate test driver supplied controlled network status readings to the actors. This verifies routing, player selection and formatting, not a real client's network round trip.

The [verification summary](audit/VERIFICATION_SUMMARY.json) records the live checks and `llvm-readobj` results for each binary, including the PE32+ AMD64 header, exports, resolver and delayed Bedrock imports. `COMPLETE` describes the behaviors audited here. Empty IR warning lists do not establish equivalence for every client, configuration or custom item.

Generator: version 4.0.0, base revision `a1db655f24b5a5f80442d0db798d183045a0a8f6`. Guardian used that revision directly. The other four builds also used the command and runtime corrections identified by the patch digest in their provenance records.
